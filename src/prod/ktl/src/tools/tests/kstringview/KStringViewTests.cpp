/*++

Copyright (c) Microsoft Corporation

Module Name:

    KStringViewTests.cpp

Abstract:

    This file contains test case implementations.

    To add a new unit test case:
    1. Declare your test case routine in KStringViewTests.h.
    2. Add an entry to the gs_KuTestCases table in KStringViewTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

--*/
#pragma once
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <ktl.h>
#include <ktrace.h>
#include "KStringViewTests.h"
#include <CommandLineParser.h>


KAllocator* g_Allocator = nullptr;

extern volatile LONGLONG gs_AllocsRemaining;

// {77D752E7-213D-406F-848C-A73B3E0A33D2}
static const GUID TestGUID =
{ 0x77d752e7, 0x213d, 0x406f, { 0x84, 0x8c, 0xa7, 0x3b, 0x3e, 0xa, 0x33, 0xd2 } };



// Generate Ansi version of unit tests
#define K$AnsiStringTarget
#include "KStringViewTests.proto.cpp"

// Generate WCHAR version of unit tests
#undef K$AnsiStringTarget
#include "KStringViewTests.proto.cpp"



NTSTATUS
TestSequence()
{
    CompareEdgeTests();
    CompareEdgeTestsA();

    struct Test { const char* name; NTSTATUS (*run)(); };
    constexpr Test cases[] = {
        {"DynReplace", DynReplace},
        {"DynReplaceA", DynReplaceA},
        {"StripWhitespace", StripWhitespace},
        {"StripWhitespaceA", StripWhitespaceA},
        {"PrependTests", PrependTests},
        {"PrependTestsA", PrependTestsA},
        {"KWStringInterop", KWStringInterop},
        {"UnencodeEscapeTest", UnencodeEscapeTest},
        {"UnencodeEscapeTestA", UnencodeEscapeTestA},
        {"ConstructorsTest", ConstructorsTest},
        {"ConstructorsTestA", ConstructorsTestA},
        {"SearchTests", SearchTests},
        {"SearchTestsA", SearchTestsA},
        {"InsertRemoveConcat", InsertRemoveConcat},
        {"InsertRemoveConcatA", InsertRemoveConcatA},
        {"FindAndMatchTest", FindAndMatchTest},
        {"FindAndMatchTestA", FindAndMatchTestA},
        {"GuidConvert", GuidConvert},
        {"GuidConvertA", GuidConvertA},
        {"LeftRightSub", LeftRightSub},
        {"LeftRightSubA", LeftRightSubA},
        {"Conversions", Conversions},
        {"ConversionsA", ConversionsA},
        {"Conversions2", Conversions2},
        {"Conversions2A", Conversions2A},
        {"KLocalStringTests", KLocalStringTests},
        {"KLocalStringTestsA", KLocalStringTestsA},
        {"KDynStringTests", KDynStringTests},
        {"KDynStringTestsA", KDynStringTestsA},
        {"KStringTests", KStringTests},
        {"KStringTestsA", KStringTestsA},
        {"KBufferStringTests", KBufferStringTests},
        {"KBufferStringTestsA", KBufferStringTestsA},
        {"DateConversions", DateConversions},
        {"DateConversionsA", DateConversionsA},
        {"AnsiConversion", AnsiConversion},
        {"SearchAndReplace", SearchAndReplace},
        {"SearchAndReplaceA", SearchAndReplaceA},
        {"UnicodeStringTest", UnicodeStringTest},
        {"MeasureThisTests", MeasureThisTests},
        {"MeasureThisTestsA", MeasureThisTestsA},
    };
    for (auto test : cases)
    {
        auto status = test.run();
        if (!ktl::status::succeeded(status))
        {
            KTestPrintf("%s failed: %x\n", test.name, status);
            return status;
        }
    }
    return STATUS_SUCCESS;
}


NTSTATUS
KStringViewTest(
    int argc, WCHAR* args[]
    )
{
    static_cast<void>(argc);
    static_cast<void>(args);

    NTSTATUS status = KtlTraceRegister();
    if (! ktl::status::succeeded(status))
    {
        KTestPrintf("Failed to KtlTraceRegister\n");
        return(status);
    }

    KTestPrintf("KStringViewTest: STARTED\n");

    NTSTATUS Result;
    Result = KtlSystem::Initialize();
    if (!ktl::status::succeeded(Result))
    {
        KTestPrintf("KtlSystem::Initializer() failure\n");
        return Result;
    }
    KFinally([&](){ KtlSystem::Shutdown(); });
    g_Allocator = &KtlSystem::GlobalNonPagedAllocator();

    ULONGLONG StartingAllocs = KAllocatorSupport::gs_AllocsRemaining;

    if (ktl::status::succeeded(Result))
    {
       Result = TestSequence();
    }

    ULONGLONG Leaks = KAllocatorSupport::gs_AllocsRemaining - StartingAllocs;
    if (Leaks)
    {
        KTestPrintf("Leaks = %u\n", Leaks);
        Result = STATUS_UNSUCCESSFUL;
    }
    else
    {
        KTestPrintf("No leaks.\n");
    }

    if (ktl::status::succeeded(Result))
    {
        KTestPrintf("Completed. Success.\n");
    }
    else
    {
        KTestPrintf("Completed. Failure.\n");
    }

    KTestPrintf("KStringViewTest: COMPLETED\n");

    KtlTraceUnregister();
    
    return Result;
}



#if CONSOLE_TEST
int main()
{
    return ktl::status::succeeded(KStringViewTest(0, nullptr)) ? 0 : 1;
}
#endif


