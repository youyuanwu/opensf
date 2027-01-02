// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include <stddef.h>
#include "Common/AssertWF.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes;

namespace Common
{
    class TestScopedHeap
    {
    protected:
        ErrorCode InitializeDescription();
        std::wstring GenerateName(size_t index);
        std::wstring GenerateValue(size_t index);
    };

    namespace TestScopedHeapSuite
    {
    struct Cases : TestScopedHeap
    {
        void CheckLifetime();
    };

    void Cases::CheckLifetime()
    {
        ErrorCode error = InitializeDescription();
        boost::ut::expect(error.IsSuccess()) << "Should not run out of memory during test case";
    }

    static const boost::ut::suite<"TestScopedHeapSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestScopedHeapSuite/CheckLifetime"_test = [] { Cases().CheckLifetime(); };
        "TestScopedHeapSuite/BorrowedItemSurvivesHeapGrowth"_test = []
        {
            struct alignas(64) Item { std::uint64_t value; };
            ScopedHeap heap;
            heap.AddItem<std::byte>();
            Item * item = heap.AddItem<Item>();
            boost::ut::expect(item != nullptr && reinterpret_cast<std::uintptr_t>(item) % alignof(Item) == 0) << boost::ut::fatal;
            boost::ut::expect(item->value == 0);
            item->value = 42;
            heap.AddArray<std::byte>(16000);
            boost::ut::expect(item->value == 42);
        };
        "TestScopedHeapSuite/AlignedArraysSurviveHeapGrowth"_test = []
        {
            ScopedHeap heap;
            heap.AddArray<std::byte>(1);
            std::span<std::uint64_t> values = heap.AddArray<std::uint64_t>(2);
            boost::ut::expect(reinterpret_cast<std::uintptr_t>(values.data()) % alignof(std::uint64_t) == 0) << boost::ut::fatal;
            boost::ut::expect(values[0] == 0 && values[1] == 0);
            values[1] = 42;
            heap.AddArray<std::byte>(16000);
            boost::ut::expect(values[1] == 42);

            auto empty = heap.AddArray<std::uint64_t>(0);
            boost::ut::expect(empty.empty() && empty.data() != nullptr);
        };
        "TestScopedHeapSuite/RejectsOverflowBeforeAllocation"_test = []
        {
            ScopedHeap heap;
            boost::ut::expect(boost::ut::throws<std::bad_array_new_length>([&] {
                heap.AddArray<std::uint64_t>(std::numeric_limits<std::size_t>::max() / sizeof(std::uint64_t) + 1);
            }));
        };
        "TestScopedHeapSuite/PreservesEmbeddedNullsAndOptionalStrings"_test = []
        {
            ScopedHeap heap;
            boost::ut::expect(heap.AddString(L"", true) == nullptr);
            auto empty = heap.AddString(L"");
            boost::ut::expect(empty != nullptr && *empty == L'\0');
            auto text = heap.AddString(std::wstring(L"a\0b", 3));
            boost::ut::expect(text != nullptr && text[0] == L'a' && text[1] == L'\0'
                && text[2] == L'b' && text[3] == L'\0');
        };
    };
    }

    ErrorCode TestScopedHeap::InitializeDescription()
    {
        ScopedHeap heap;

        std::wstring appName(L"app");
        std::wstring appTypeName(
            L"Application type name that is a bit longer than the application name, which was especially short. \
              It was, in fact, shorter than the threshhold where std::wstring allocates.  The idea is to verify \
              both strings that allocate and strings that don't can be transferred into the heap without messing \
              up the heap. \
              \
              Also, appTypeVersion (below) verifies that empty strings work as well.");
        std::wstring appTypeVersion(L"");
        size_t count = 1000U;

        auto description = heap.AddItem<FABRIC_APPLICATION_DESCRIPTION>();
        auto parameterList = heap.AddItem<FABRIC_APPLICATION_PARAMETER_LIST>();
        auto parameters = heap.AddArray<FABRIC_APPLICATION_PARAMETER>(count);

        if (!description || !parameterList || parameters.empty())
        {
            return ErrorCode(ErrorCodeValue::OutOfMemory);
        }

        description->ApplicationName = heap.AddString(appName);
        description->ApplicationTypeName = heap.AddString(appTypeName);
        description->ApplicationTypeVersion = heap.AddString(appTypeVersion);
        description->ApplicationParameters = parameterList;

        if ((description->ApplicationName == nullptr) ||
            (description->ApplicationTypeName == nullptr) ||
            (description->ApplicationTypeVersion == nullptr))
        {
            return ErrorCode(ErrorCodeValue::OutOfMemory);
        }

        parameterList->Count = static_cast<decltype(parameterList->Count)>(parameters.size());
        parameterList->Items = parameters.data();

        // Add 1000 strings of increasing length
        for (size_t i=0; i<count; i++)
        {
            parameters[i].Name = heap.AddString(GenerateName(i));
            parameters[i].Value = heap.AddString(GenerateValue(i));

            if ((parameters[i].Name == nullptr) ||
                (parameters[i].Value == nullptr))
            {
                return ErrorCode(ErrorCodeValue::OutOfMemory);
            }
        }

        ASSERT_IFNOT(description->Reserved == nullptr, "Reserved must be zero-initialized");
        ASSERT_IFNOT(description->ApplicationName == appName, "mismatch: appName");
        ASSERT_IFNOT(description->ApplicationTypeName == appTypeName, "mismatch: appTypeName");
        ASSERT_IFNOT(description->ApplicationTypeVersion == appTypeVersion, "mismatch: appTypeVersion");

        ASSERT_IFNOT(description->ApplicationParameters->Count == count, "mismatch: count");
        for (size_t i=0; i<count; i++)
        {
            ASSERT_IFNOT(
                description->ApplicationParameters->Items[i].Name == GenerateName(i),
                "mismatch: name {0}",
                i);
            ASSERT_IFNOT(
                description->ApplicationParameters->Items[i].Value == GenerateValue(i),
                "mismatch: value {0}",
                i);
        }

        return ErrorCode::Success();
    }

    std::wstring TestScopedHeap::GenerateName(size_t index)
    {
        std::wstring x = std::wstring(index, L'n');
        return std::wstring(index, L'n');
    }

    std::wstring TestScopedHeap::GenerateValue(size_t index)
    {
        return std::wstring(index, L'v');
    }
}
