/*++

Copyright (c) Microsoft Corporation

Module Name:

    KHashTableTests.cpp

Abstract:

    This file contains test case implementations.

--*/

#include <cinttypes>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ktl.h>
#include <ktrace.h>
#include "KHashTableTests.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

KAllocator* gp_Allocator = 0;


std::uint32_t MyHashFunction(const std::uint32_t& Val)
{
    return ~Val;
}

NTSTATUS
Test1()
{
    KHashTable<std::uint32_t, KWString> Tbl(121, MyHashFunction, *gp_Allocator);

    NTSTATUS Result;

    std::uint32_t Key = 32;
    Result =  Tbl.Put(Key, KWString(KtlSystem::GlobalNonPagedAllocator(), L"ABC"));

    Key = 55;
    Result =  Tbl.Put(Key, KWString(KtlSystem::GlobalNonPagedAllocator(),L"DEF"));

    std::uint32_t Count = Tbl.Count();

    if (Count != 2)
    {
        return STATUS_UNSUCCESSFUL;
    }

    KWString Str(KtlSystem::GlobalNonPagedAllocator());

    Result = Tbl.Get(Key, Str);

    if (!ktl::status::succeeded(Result))
    {
        return STATUS_UNSUCCESSFUL;
    }

    KWString Cmp(KtlSystem::GlobalNonPagedAllocator(),L"DEF");

    if (Str != Cmp)
    {
        return STATUS_UNSUCCESSFUL;
    }

    // Iterate

    Tbl.Reset();


    #pragma warning(disable:4127)   // C4127: conditional expression is constant
    while (1)
    {
        std::uint32_t K;
        KWString D(KtlSystem::GlobalNonPagedAllocator());

        Result = Tbl.Next(K, D);
        if (Result == STATUS_NO_MORE_ENTRIES)
        {
            break;
        }

        //KTestPrintf("Key=%u String=%S\n", K, PWSTR(D));
    }


    Tbl.Remove(Key);

    Result = Tbl.Get(Key, Str);

    if (Result != STATUS_NOT_FOUND)
    {
        return STATUS_UNSUCCESSFUL;
    }

    Tbl.Clear();

    if (Tbl.Count() != 0)
    {
        return STATUS_UNSUCCESSFUL;
    }


    return STATUS_SUCCESS;
}

// More extensive
//
// Table to store 10,000 GUIDs and their string equivalents
//
//
NTSTATUS
Test2()
{
    const std::uint32_t TEST_LIMIT = 5077;

    KHashTable<GUID, KWString> Table(TEST_LIMIT, K_DefaultHashFunction, *gp_Allocator);
    KArray<GUID> List(*gp_Allocator);

    for (std::uint32_t i = 0; i < TEST_LIMIT; i++)
    {
        KGuid g;
        g.CreateNew();

        KWString GuidStr(*gp_Allocator, g);
        Table.Put(g, GuidStr);
        List.Append(g);
    }

    for (std::uint32_t i = 0; i < TEST_LIMIT; i++)
    {
        GUID g = List[i];

        KWString Str(*gp_Allocator);
        Table.Get(g, Str);

        KWString Test(*gp_Allocator, g);
        if (Test != Str)
        {
            return STATUS_UNSUCCESSFUL;
        }
    }

    return STATUS_SUCCESS;
}

inline std::uint32_t SpecialHash(const KWString& Src)
{
    return KChecksum::Crc32(PWSTR(Src), Src.Length()/4, 0);
}


NTSTATUS
Test3()
{
    const std::uint32_t TEST_LIMIT = 32767;

    KHashTable<KWString, GUID> Table(TEST_LIMIT, SpecialHash, *gp_Allocator);
    KArray<GUID> List(*gp_Allocator);

    for (std::uint32_t i = 0; i < TEST_LIMIT; i++)
    {
        KGuid g;
        g.CreateNew();

        KWString GuidStr(*gp_Allocator, g);
        Table.Put(GuidStr, g);
        List.Append(g);
    }

    expect(Table.Count() == TEST_LIMIT) << fatal;

    for (std::uint32_t i = 0; i < TEST_LIMIT; i++)
    {
        GUID g = List[i];

        KWString KeyStr(*gp_Allocator, g);
        GUID TestGuid;

        Table.Get(KeyStr, TestGuid);

        if (g != TestGuid)
        {
            return STATUS_UNSUCCESSFUL;
        }
    }

    for (std::uint32_t i = 0; i < TEST_LIMIT; i++)
    {
        GUID g = List[i];

        KWString KeyStr(*gp_Allocator, g);

        NTSTATUS Result = Table.Remove(KeyStr);

        if (Result == STATUS_NOT_FOUND)
        {
            KTestPrintf("Could not find key %S at %u\n", PWSTR(KeyStr), i);
        }
    }

    std::uint32_t Count = Table.Count();
    KTestPrintf("Final count = %u\n", Count);

    if (Count)
    {
        return STATUS_UNSUCCESSFUL;
    }


    return STATUS_SUCCESS;
}

NTSTATUS
Test4()
{
    auto p = _new(KTL_TAG_TEST, *gp_Allocator) KHashTable<std::uint32_t, std::uint32_t>(121, K_DefaultHashFunction, *gp_Allocator);
    KFinally([&](){ _delete(p); });

    KHashTable<std::uint32_t, std::uint32_t*> Test2(121, K_DefaultHashFunction, *gp_Allocator);

    std::uint32_t k = 2, v = 33;
    p->Put(k, v);

    Test2.Put(k, &v);

    return STATUS_SUCCESS;
}

struct MyStruct
{
    std::uint32_t Garbage;
    std::uint32_t Key;
    std::uint32_t Value;
    KListEntry Link;

    MyStruct(std::uint32_t k, std::uint32_t v)
    {
        Garbage = 7;
        Key = k;
        Value = v;
    }
};

NTSTATUS
Test10()
{
    NTSTATUS Result;

    KNodeHashTable<std::uint32_t, MyStruct> Tbl(
        121,
        K_DefaultHashFunction,
        FIELD_OFFSET(MyStruct, Key),
        FIELD_OFFSET(MyStruct, Link),
        *gp_Allocator
        );

    MyStruct s1(101, 201);
    MyStruct s2(102, 202);

    Tbl.Put(&s1);
    Tbl.Put(&s2);


    MyStruct* Target = nullptr;

    std::uint32_t Key = 101;
    Tbl.Get(Key , Target);

    if (Target->Key != Key || Target->Value != 201)
    {
        Tbl.Clear();
        return STATUS_UNSUCCESSFUL;
    }


    Key = 102;
    Tbl.Get(Key, Target);

    if (Target->Key != Key || Target->Value != 202)
    {
        Tbl.Clear();
        return STATUS_UNSUCCESSFUL;
    }

    s1.Value = 999;
    Tbl.Put(&s1);

    Target = nullptr;

    Tbl.Get(Key, Target);

    if (Target->Key != Key || Target->Value != 202)
    {
        Tbl.Clear();
        return STATUS_UNSUCCESSFUL;
    }

    Key = 101;
    Tbl.Get(Key, Target);
    if (Target->Key != 101 || Target->Value != 999)
    {
        Tbl.Clear();
        return STATUS_UNSUCCESSFUL;
    }

    Tbl.Remove(Target);
    Target = nullptr;

    Result = Tbl.Get(Key, Target);

    if (Result != STATUS_NOT_FOUND)
    {
        Tbl.Clear();
        return STATUS_UNSUCCESSFUL;
    }

    Tbl.Clear();
    return STATUS_SUCCESS;
}

template<class Key>
void ResizeTest(auto makeKey)
{
    KHashTable<Key, std::uint32_t> table(1, K_DefaultHashFunction, *gp_Allocator);
    expect(ktl::status::succeeded(table.Status())) << fatal;
    KArray<Key> keys(*gp_Allocator);
    for (std::uint32_t i = 0; i < 10000; ++i)
    {
        expect(ktl::status::succeeded(keys.Append(makeKey(i)))) << fatal;
        expect(table.Put(keys[i], i, false) == STATUS_SUCCESS) << fatal;
    }
    std::uint32_t* first = nullptr;
    expect(table.GetPtr(keys[0], first) == STATUS_SUCCESS) << fatal;
    for (std::uint32_t buckets : {20000u, 50000u, 1u})
    {
        expect(ktl::status::succeeded(table.Resize(buckets))) << fatal;
        expect(table.Count() == keys.Count() && table.Size() >= buckets) << fatal;
        std::uint32_t* after = nullptr;
        expect(table.GetPtr(keys[0], after) == STATUS_SUCCESS && after == first) << fatal;
        Key key;
        std::uint32_t index, seen = 0;
        while (table.Next(key, index) == STATUS_SUCCESS)
        {
            expect(index < keys.Count() && keys[index] == key) << fatal;
            ++seen;
        }
        expect(seen == keys.Count()) << fatal;
    }
}

void
NodeResizeTest()
{
    KAllocator&                 allocator = KtlSystem::GlobalNonPagedAllocator();

    struct TestStruct
    {
        std::uint32_t ItemNumber;
        GUID            Key;
        KListEntry      HTList;
    };

    KNodeHashTable<GUID, TestStruct> ht1(
        1,
        K_DefaultHashFunction,
        FIELD_OFFSET(TestStruct, Key),
        FIELD_OFFSET(TestStruct, HTList),
        allocator);

    NTSTATUS                    status = ht1.Status();

    //* Prove basic Resize() behavior
    expect(ktl::status::succeeded(status)) << fatal;
    expect(ht1.Size() == 1) << fatal;
    expect(ht1.Count() == 0) << fatal;

    status = ht1.Resize(2);
    expect(ktl::status::succeeded(status)) << fatal;
    expect(ht1.Size() == 2) << fatal;
    expect(ht1.Count() == 0) << fatal;

    status = ht1.Resize(1);
    expect(ktl::status::succeeded(status)) << fatal;
    expect(ht1.Size() == 1) << fatal;
    expect(ht1.Count() == 0) << fatal;

    expect(ht1.Saturation() == 0) << fatal;

    std::uint32_t targetSize = 1024;
    {
        for (std::uint32_t ix = 0; ix < targetSize; ix++)
        {
            KGuid           key;
            TestStruct*     prevValue = nullptr;

            key.CreateNew();

            KUniquePtr<TestStruct> item(_new(KTL_TAG_TEST, allocator) TestStruct());
            expect(item != nullptr) << fatal;

            item->ItemNumber = ix;
            item->Key = key;

            status = ht1.Put(item.release(), false, &prevValue);
            expect(ktl::status::succeeded(status)) << fatal;
            expect(prevValue == nullptr) << fatal;
        }
    }

    KFinally
    (
        [&]() -> void
        {
            ht1.Reset();
            TestStruct*     currItem = nullptr;

            while ((status = ht1.Next(currItem)) != STATUS_NO_MORE_ENTRIES)
            {
                KInvariant(ktl::status::succeeded(status));
                KInvariant(ktl::status::succeeded(ht1.Remove(currItem)));
                _delete(currItem);
            }
        }
    );

    expect(ht1.Size() == 1) << fatal;
    expect(ht1.Count() == targetSize) << fatal;
    std::uint32_t saturation = ht1.Saturation();
    expect(saturation == (targetSize * 100)) << fatal;

    for (std::uint32_t newSize = ht1.Size() * 2; newSize < (targetSize * 20); newSize += (newSize >> 1))
    {
        status = ht1.Resize(newSize);
        expect(ktl::status::succeeded(status)) << fatal;
        expect(ht1.Size() == newSize) << fatal;
        expect(ht1.Count() == targetSize) << fatal;

        saturation = ht1.Saturation();
        expect(saturation == (targetSize * 100) / newSize) << fatal;

        KTestPrintf("ResizeTest: Size: %u; Sat: %u%%  -- ", ht1.Size(), saturation);

        TestStruct*     currItem;
        while (ht1.Next(currItem) == STATUS_SUCCESS)
        {
            expect(ht1.ContainsKey(currItem->Key)) << fatal;
        }
    }

    KNodeHashTable<GUID, TestStruct> ht2(
        1,
        K_DefaultHashFunction,
        FIELD_OFFSET(TestStruct, Key),
        FIELD_OFFSET(TestStruct, HTList),
        allocator);

    {
        for (std::uint32_t ix = 0; ix < targetSize; ix++)
        {
            KGuid           key;
            TestStruct*     prevValue = nullptr;

            key.CreateNew();

            KUniquePtr<TestStruct> item(_new(KTL_TAG_TEST, allocator) TestStruct());
            expect(item != nullptr) << fatal;

            item->ItemNumber = ix;
            item->Key = key;

            status = ht2.Put(item.release(), false, &prevValue);
            expect(ktl::status::succeeded(status)) << fatal;
            expect(prevValue == nullptr) << fatal;
        }
    }

    expect(ht2.Size() == 1) << fatal;
    expect(ht2.Count() == targetSize) << fatal;
    saturation = ht2.Saturation();
    expect(saturation == (targetSize * 100)) << fatal;

    KFinally
    (
        [&]() -> void
        {
            ht2.Reset();
            TestStruct*     currItem = nullptr;

            while ((status = ht2.Next(currItem)) != STATUS_NO_MORE_ENTRIES)
            {
                KInvariant(ktl::status::succeeded(status));
                KInvariant(ktl::status::succeeded(ht2.Remove(currItem)));
                _delete(currItem);
            }
        }
    );

    for (std::uint32_t newSize = ht2.Size() * 2; newSize < (targetSize * 20); newSize += (newSize >> 1))
    {
        status = ht2.Resize(newSize);
        expect(ktl::status::succeeded(status)) << fatal;
        expect(ht2.Size() == newSize) << fatal;
        expect(ht2.Count() == targetSize) << fatal;

        saturation = ht2.Saturation();
        expect(saturation == (targetSize * 100) / newSize) << fatal;

        KTestPrintf("ResizeTest: Size: %u; Sat: %u%%  -- ", ht2.Size(), saturation);

        TestStruct* item = nullptr;
        while (ht2.Next(item) == STATUS_SUCCESS)
        {
            expect(ht2.ContainsKey(item->Key)) << fatal;
        }
    }
}

VOID
Scenario_KUriView_Test()
{
    NTSTATUS Result;

    // Inputs
    KUriView uriA1(L"fabric:/a");
    KUriView uriA2(L"fabric:/a");
    KUriView uriB(L"fabric:/b");

    // Setup
    KHashTable<KUriView, KUriView> hashTable(17, K_DefaultHashFunction, *gp_Allocator);

    Result = hashTable.Put(uriA1, uriA1, false);
    expect(ktl::status::succeeded(Result)) << fatal;

    bool isSuccess = hashTable.ContainsKey(uriA1);
    expect(isSuccess == true) << fatal;

    isSuccess = hashTable.ContainsKey(uriA2);
    expect(isSuccess == true) << fatal;

    Result = hashTable.Put(uriA1, uriB, true);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUriView uriResult;
    Result = hashTable.Get(uriA1, uriResult);
    expect(ktl::status::succeeded(Result)) << fatal;
    expect(uriB == uriResult) << fatal;
}

std::uint8_t EqualityComparer(KUri::SPtr const & itemOne, KUri::SPtr const & itemTwo)
{
    return *itemOne == *itemTwo;
}

std::uint8_t EqualityComparer(KUri::CSPtr const & itemOne, KUri::CSPtr const & itemTwo)
{
    return *itemOne == *itemTwo;
}

VOID
Scenario_KUriSPtr_Test()
{
    NTSTATUS Result;

    // Inputs
    KUriView uriA1View(L"fabric:/a");
    KUriView uriA2View(L"fabric:/a");
    KUriView uriBView(L"fabric:/b");

    KUri::SPtr uriA1 = nullptr;
    Result = KUri::Create(uriA1View, *gp_Allocator, uriA1);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUri::SPtr uriA2 = nullptr;
    Result = KUri::Create(uriA1View, *gp_Allocator, uriA2);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUri::SPtr uriB = nullptr;
    Result = KUri::Create(uriBView, *gp_Allocator, uriB);
    expect(ktl::status::succeeded(Result)) << fatal;

    // Setup
    KHashTable<KUri::SPtr, KUri::SPtr> hashTable(*gp_Allocator);
    hashTable.Initialize(8, K_DefaultHashFunction, EqualityComparer);
    expect(ktl::status::succeeded(hashTable.Status())) << fatal;

    // Test
    Result = hashTable.Put(uriA1, uriA1, false);
    expect(ktl::status::succeeded(Result)) << fatal;

    bool isSuccess = hashTable.ContainsKey(uriA1);
    expect(isSuccess == true) << fatal;

    isSuccess = hashTable.ContainsKey(uriA2);
    expect(isSuccess == true) << fatal;

    Result = hashTable.Put(uriA1, uriB, true);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUri::SPtr uriResult;
    Result = hashTable.Get(uriA1, uriResult);
    expect(ktl::status::succeeded(Result)) << fatal;
    expect(*uriB == *uriResult) << fatal;
}

VOID
Scenario_KUriCSPtr_Test()
{
    NTSTATUS Result;

    // Inputs
    KUriView uriA1View(L"fabric:/a");
    KUriView uriA2View(L"fabric:/a");
    KUriView uriBView(L"fabric:/b");

    KUri::CSPtr uriA1 = nullptr;
    KUri::CSPtr uriA2 = nullptr;
    KUri::CSPtr uriB = nullptr;

    Result = KUri::Create(uriA1View, *gp_Allocator, uriA1);
    expect(ktl::status::succeeded(Result)) << fatal;

    Result = KUri::Create(uriA1View, *gp_Allocator, uriA2);
    expect(ktl::status::succeeded(Result)) << fatal;

    Result = KUri::Create(uriBView, *gp_Allocator, uriB);
    expect(ktl::status::succeeded(Result)) << fatal;

    // Setup
    KHashTable<KUri::CSPtr, KUri::CSPtr> hashTable(17, K_DefaultHashFunction, EqualityComparer, *gp_Allocator);
    expect(ktl::status::succeeded(hashTable.Status())) << fatal;

    // Test
    Result = hashTable.Put(uriA1, uriA1, false);
    expect(ktl::status::succeeded(Result)) << fatal;

    bool isSuccess = hashTable.ContainsKey(uriA1);
    expect(isSuccess == true) << fatal;

    isSuccess = hashTable.ContainsKey(uriA2);
    expect(isSuccess == true) << fatal;

    Result = hashTable.Put(uriA1, uriB, true);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUri::CSPtr uriResult;
    Result = hashTable.Get(uriA1, uriResult);
    expect(ktl::status::succeeded(Result)) << fatal;
    expect(*uriB == *uriResult) << fatal;
}

VOID
Scenario_KUriCSPtr_MovedHashTable_Test()
{
    NTSTATUS Result;

    // Inputs
    KUriView uriA1View(L"fabric:/a");
    KUriView uriA2View(L"fabric:/a");
    KUriView uriBView(L"fabric:/b");

    KUri::CSPtr uriA1 = nullptr;
    Result = KUri::Create(uriA1View, *gp_Allocator, uriA1);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUri::CSPtr uriA2 = nullptr;
    Result = KUri::Create(uriA1View, *gp_Allocator, uriA2);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUri::CSPtr uriB = nullptr;
    Result = KUri::Create(uriBView, *gp_Allocator, uriB);
    expect(ktl::status::succeeded(Result)) << fatal;

    // Setup
    KHashTable<KUri::CSPtr, KUri::CSPtr> tmpHashTable(17, K_DefaultHashFunction, EqualityComparer, *gp_Allocator);
    expect(ktl::status::succeeded(tmpHashTable.Status())) << fatal;

    KHashTable<KUri::CSPtr, KUri::CSPtr> hashTable(std::move(tmpHashTable));
    expect(ktl::status::succeeded(hashTable.Status())) << fatal;

    // Test
    Result = hashTable.Put(uriA1, uriA1, false);
    expect(ktl::status::succeeded(Result)) << fatal;

    bool isSuccess = hashTable.ContainsKey(uriA1);
    expect(isSuccess == true) << fatal;

    isSuccess = hashTable.ContainsKey(uriA2);
    expect(isSuccess == true) << fatal;

    Result = hashTable.Put(uriA1, uriB, true);
    expect(ktl::status::succeeded(Result)) << fatal;

    KUri::CSPtr uriResult;
    Result = hashTable.Get(uriA1, uriResult);
    expect(ktl::status::succeeded(Result)) << fatal;
    expect(*uriB == *uriResult) << fatal;
}


void
MoveTest()
{
    KHashTable<std::uint32_t, KWString> Tbl(5, MyHashFunction, *gp_Allocator);

    NTSTATUS Result;

    std::uint32_t Key = 32;

    Result =  Tbl.Put(Key, KWString(KtlSystem::GlobalNonPagedAllocator(), L"ABC"));
    expect(Result == ktl::status::success) << fatal;

    Key = 55;
    Result =  Tbl.Put(Key, KWString(KtlSystem::GlobalNonPagedAllocator(),L"DEF"));
    expect(Result == ktl::status::success) << fatal;

    Key = 1;
    Result =  Tbl.Put(Key, KWString(KtlSystem::GlobalNonPagedAllocator(),L"GH"));
    expect(Result == ktl::status::success) << fatal;

    std::uint32_t getKey;
    KWString getValue(KtlSystem::GlobalNonPagedAllocator(), L"temp");
    Tbl.Reset();

    Result = Tbl.Next(getKey, getValue);
    expect(Result == ktl::status::success) << fatal;

    // Part 1 : Move constructor test
    KHashTable<std::uint32_t, KWString> MovedTbl(std::move(Tbl));

    // Verify old table content
    // Old table must be empty
    expect(Tbl.Count() == 0) << fatal;
    // Any existing Old table enumerators must return no_more_entries
    Result = Tbl.Next(getKey, getValue);
    expect(Result == STATUS_NO_MORE_ENTRIES) << fatal;

    // Verify new table content
    expect(MovedTbl.Count() == 3) << fatal;
    // Any existing new table enumerators must return the next item if available
    Result = MovedTbl.Next(getKey, getValue);
    expect(Result == ktl::status::success) << fatal;

    // Part 2 : Move assignment operator test
    Key = 999;
    KHashTable<std::uint32_t, KWString> Tbl2(7, MyHashFunction, *gp_Allocator);
    Result =  Tbl2.Put(Key, KWString(KtlSystem::GlobalNonPagedAllocator(), L"XYZ"));

    MovedTbl = std::move(Tbl2);

    // Verify old table content

    // Old table must be empty
    expect(Tbl2.Count() == 0) << fatal;

    // Verify new table content
    expect(MovedTbl.Count() == 1) << fatal;
}

void
Hash_LongLong_Zero()
{
    std::uint64_t inputULongLong = 0;
    std::int64_t inputLongLong = 0;
    expect(K_DefaultHashFunction(inputULongLong) == K_DefaultHashFunction(inputLongLong)) << fatal;
}

void
Hash_LongLong_Positive()
{
    std::uint64_t inputULongLong = 1024;
    std::int64_t inputLongLong = 1024;
    expect(K_DefaultHashFunction(inputULongLong) == K_DefaultHashFunction(inputLongLong)) << fatal;
}

void
Hash_LongLong_Negative()
{
    std::int64_t inputLongLong = -1024;
    std::uint64_t inputULongLong = ~inputLongLong;

    expect(K_DefaultHashFunction(inputULongLong) == K_DefaultHashFunction(inputLongLong)) << fatal;
}

void
Hash_KStringView_Deterministic()
{
    LPCWSTR stateProviderName = L"fabric:/stateprovides/stateprovider";

    KStringView stringView1(stateProviderName);
    KStringView stringView2(stateProviderName);

    std::uint32_t hashOne = K_DefaultHashFunction(stringView1);
    std::uint32_t hashTwo = K_DefaultHashFunction(stringView2);

    expect(hashOne == hashTwo) << fatal;
}

void
Hash_KStringSmartPointer_Deterministic()
{
    NTSTATUS status;
    LPCWSTR stateProviderName = L"fabric:/stateprovides/stateprovider";

    KStringView stringView(stateProviderName);
    KString::SPtr stringSPtr = nullptr;
    status = KString::Create(stringSPtr, *gp_Allocator, stateProviderName);
    expect(status == STATUS_SUCCESS) << fatal;

    KString::SPtr stringSPtrTmp = nullptr;
    status = KString::Create(stringSPtrTmp, *gp_Allocator, stateProviderName);
    expect(status == STATUS_SUCCESS) << fatal;

    KString::CSPtr stringCSPtr = (KString::CSPtr&)stringSPtrTmp;

    std::uint32_t hashOne = K_DefaultHashFunction(stringView);
    std::uint32_t hashTwo = K_DefaultHashFunction(stringSPtr);
    std::uint32_t hashThree = K_DefaultHashFunction(stringCSPtr);

    expect(hashOne == hashTwo) << fatal;
    expect(hashOne == hashThree) << fatal;
}

void
Hash_KUriView_Deterministic()
{
    LPCWSTR stateProviderName = L"fabric:/stateprovides/stateprovider";

    KUriView uriView1(stateProviderName);
    KUriView uriView2(stateProviderName);

    std::uint32_t hashOne = K_DefaultHashFunction(uriView1);
    std::uint32_t hashTwo = K_DefaultHashFunction(uriView2);

    expect(hashOne == hashTwo) << fatal;
}

void
Hash_KUriSmartPointer_Deterministic()
{
    NTSTATUS status;
    LPCWSTR stateProviderName = L"fabric:/stateprovides/stateprovider";

    const KUriView constUriView(stateProviderName);

    KUri::SPtr uriSPtr = nullptr;
    status = KUri::Create(KUriView(stateProviderName), *gp_Allocator, uriSPtr);
    expect(status == STATUS_SUCCESS) << fatal;

    KUri::SPtr uriSPtrTmp = nullptr;
    status = KUri::Create(KUriView(stateProviderName), *gp_Allocator, uriSPtrTmp);
    expect(status == STATUS_SUCCESS) << fatal;

    KUri::CSPtr uriCSPtr = (KUri::CSPtr&)uriSPtrTmp;

    std::uint32_t hashOne = K_DefaultHashFunction(constUriView);
    std::uint32_t hashTwo = K_DefaultHashFunction(uriSPtr);
    std::uint32_t hashThree = K_DefaultHashFunction(uriCSPtr);

    expect(hashOne == hashTwo) << fatal;
    expect(hashOne == hashThree) << fatal;
}

namespace
{
    const boost::ut::suite<"KHashTable"> tests = []
    {
        using boost::ut::operator""_test;
        gp_Allocator = &KtlSystem::GlobalNonPagedAllocator();
        "KHashTable/PutGetRemove"_test = [] { expect(ktl::status::succeeded(Test1())); };
        "KHashTable/GuidKeys"_test = [] { expect(ktl::status::succeeded(Test2())); };
        "KHashTable/StringKeys"_test = [] { expect(ktl::status::succeeded(Test3())); };
        "KHashTable/NodeOperations"_test = [] { expect(ktl::status::succeeded(Test10())); };
        "KHashTable/ResizeGuid"_test = [] { ResizeTest<GUID>([](std::uint32_t) { KGuid id; id.CreateNew(); return id; }); };
        "KHashTable/ResizeInteger"_test = [] { ResizeTest<std::uint64_t>([](std::uint32_t i) { return static_cast<std::uint64_t>(i); }); };
        "KHashTable/NodeResize"_test = [] { NodeResizeTest(); };
        "KHashTable/Move"_test = [] { MoveTest(); };
        "KHashTable/UriView"_test = [] { Scenario_KUriView_Test(); };
        "KHashTable/UriPointer"_test = [] { Scenario_KUriSPtr_Test(); };
        "KHashTable/ConstUriPointer"_test = [] { Scenario_KUriCSPtr_Test(); };
        "KHashTable/MoveConstUriPointer"_test = [] { Scenario_KUriCSPtr_MovedHashTable_Test(); };
        "KHashTable/Hash_LongLong_Zero"_test = [] { Hash_LongLong_Zero(); };
        "KHashTable/Hash_LongLong_Positive"_test = [] { Hash_LongLong_Positive(); };
        "KHashTable/Hash_LongLong_Negative"_test = [] { Hash_LongLong_Negative(); };
        "KHashTable/Hash_KStringView_Deterministic"_test = [] { Hash_KStringView_Deterministic(); };
        "KHashTable/Hash_KUriView_Deterministic"_test = [] { Hash_KUriView_Deterministic(); };
        "KHashTable/Hash_KStringSmartPointer_Deterministic"_test = [] { Hash_KStringSmartPointer_Deterministic(); };
        "KHashTable/Hash_KUriSmartPointer_Deterministic"_test = [] { Hash_KUriSmartPointer_Deterministic(); };
    };
}
