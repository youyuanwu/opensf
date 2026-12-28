#include "KmUser.h"
#ifndef KM_LIBRARY
#include "KmUnitTestCases.h"
#endif
#include <ktl.h>
#include <ktrace.h>
#include <strsafe.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
        HRESULT hr = S_OK;
        PKU_TEST_ID         testId;

        memset(testIdArray, 0, testIdArraySize);

        testIdArray->NumberOfTests = ARRAY_SIZE(gs_KuTestCases);

        for (unsigned int i = 0; i < ARRAY_SIZE(gs_KuTestCases); ++i) {
            testId = &testIdArray->TestIdArray[i];
            testId->Id = i;
            hr = StringCchCopyW(testId->Name, KU_TEST_NAME_LENGTH, gs_KuTestCases[i].TestCaseName);
            if(FAILED(hr))
            {
                break;
            }
            hr = StringCchCopyW(testId->Categories, KU_MAX_PATH, gs_KuTestCases[i].Categories);
            if(FAILED(hr))
            {
                break;
            }
            hr = StringCchCopyW(testId->Help, KU_MAX_PATH, gs_KuTestCases[i].Help);
            if(FAILED(hr))
            {
                break;
            }
        }

        if(FAILED(hr))
        {
            return WIN32_FROM_HRESULT(hr);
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

