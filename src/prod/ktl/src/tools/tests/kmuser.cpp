#include "KmUser.h"
#ifndef KM_LIBRARY
#include "KmUnitTestCases.h"
#endif
#include <ktl.h>
#include <ktrace.h>
#include <winerror.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

template<size_t N>
static DWORD CopyTestField(WCHAR (&field)[N], PCWSTR value)
{
    if (!value) return ERROR_INVALID_PARAMETER;
    size_t i = 0;
    while (i + 1 < N && value[i])
    {
        field[i] = value[i];
        ++i;
    }
    field[i] = L'\0';
    return value[i] ? ERROR_INSUFFICIENT_BUFFER : ERROR_SUCCESS;
}

extern "C" {

    DWORD
    QueryNumberOfTests(ULONG& numberOfTests)
    {
        numberOfTests = ARRAY_SIZE(gs_KuTestCases);
        return ERROR_SUCCESS;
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
            if (error == ERROR_SUCCESS) error = CopyTestField(id.Categories, test.Categories);
            if (error == ERROR_SUCCESS) error = CopyTestField(id.Help, test.Help);
            if (error != ERROR_SUCCESS) return error;
        }
        return ERROR_SUCCESS;
    }

    NTSTATUS
    RunTest(PKU_TEST_ID testId, PVOID testParameters, ULONG& testParametersSize, int argc, WCHAR *args[])
    {
        UNREFERENCED_PARAMETER(testParameters);
        UNREFERENCED_PARAMETER(testParametersSize);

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

