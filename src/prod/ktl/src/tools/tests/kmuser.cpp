#include "KmUser.h"
#ifndef KM_LIBRARY
#include "KmUnitTestCases.h"
#endif
#include <ktl.h>
#include <ktrace.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

import opensf.win32.errors;

template<size_t N>
static DWORD CopyTestField(WCHAR (&field)[N], PCWSTR value)
{
    if (!value) return opensf::win32::InvalidParameter;
    size_t i = 0;
    while (i + 1 < N && value[i])
    {
        field[i] = value[i];
        ++i;
    }
    field[i] = L'\0';
    return value[i] ? opensf::win32::InsufficientBuffer : opensf::win32::Success;
}

extern "C" {

    DWORD
    QueryNumberOfTests(ULONG& numberOfTests)
    {
        numberOfTests = ARRAY_SIZE(gs_KuTestCases);
        return opensf::win32::Success;
    }

    DWORD
    QueryTests(PKU_TEST_ID_ARRAY testIdArray, ULONG& testIdArraySize)
    {
        memset(testIdArray, 0, testIdArraySize);

        testIdArray->NumberOfTests = ARRAY_SIZE(gs_KuTestCases);

        for (unsigned int i = 0; i < ARRAY_SIZE(gs_KuTestCases); ++i) {
            auto & id = testIdArray->TestIdArray[i];
            auto const & test = gs_KuTestCases[i];
            id.Id = i;
            auto error = CopyTestField(id.Name, test.TestCaseName);
            if (error == opensf::win32::Success) error = CopyTestField(id.Categories, test.Categories);
            if (error == opensf::win32::Success) error = CopyTestField(id.Help, test.Help);
            if (error != opensf::win32::Success) return error;
        }
        return opensf::win32::Success;
    }

    NTSTATUS
    RunTest(PKU_TEST_ID testId, PVOID testParameters, ULONG& testParametersSize, int argc, WCHAR *args[])
    {
        static_cast<void>(testParameters);
        static_cast<void>(testParametersSize);

        PCKU_TEST_ENTRY     testEntry;
        testEntry = &gs_KuTestCases[testId->Id];
        return testEntry->TestRoutine(argc, args);
    }

}

void KTestPrintf(const char *Fmt, ...)
{
    va_list args;
    va_start(args, Fmt);

    vprintf(Fmt, args);
    va_end(args);
}

