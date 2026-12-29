#include "KAsyncQueueTests.h"

// KmUnitUser expects the console executable to provide its test table.
const KU_TEST_ENTRY gs_KuTestCases[] =
{
    {L"KTimerTest", KTimerTest, L"BVT", L"KTL basic and adaptive timers"}
};
const ULONG gs_KuTestCasesSize = ARRAYSIZE(gs_KuTestCases);

int main()
{
    return KTimerTest(0, nullptr) == STATUS_SUCCESS ? 0 : 1;
}
