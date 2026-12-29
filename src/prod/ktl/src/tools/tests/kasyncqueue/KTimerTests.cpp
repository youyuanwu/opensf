/*++

Copyright (c) Microsoft Corporation

Module Name:

    KTimerTests.cpp

Abstract:

    This file contains test case implementations.

    To add a new unit test case:
    1. Declare your test case routine in KAsyncQueueTests.h.
    2. Add an entry to the gs_KuTestCases table in KAsyncQueueTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

--*/
#include <chrono>
#include <thread>
#include <ktl.h>
#include "KAsyncQueueTests.h"

static std::uint64_t ElapsedMilliseconds(std::chrono::steady_clock::time_point start)
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now() - start).count();
}

// Get the allowed timer delay overhead based on the timer delay.
// This overhead accounts for allowable expected delays due to CPU contention during test execution.
static ULONGLONG AllowedTimerOverhead(ULONGLONG timerDelay)
{
        return (timerDelay / 2);
}

//** Basic KTimer Test
class TestTimer : public KTimer
{
    K_FORCE_SHARED(TestTimer);

public:
    static NTSTATUS
    Create(TestTimer::SPtr& Result, KAllocator& Allocator, ULONG Tag);

    BOOLEAN TestOnStartWasCalled;
    BOOLEAN TestOnCancelWasCalled;
    BOOLEAN TestUnsafeOnTimerFiringWasCalled;

private:
    VOID
    OnStart();

    VOID
    OnCancel();

    VOID
    OnReuse();

    VOID
    UnsafeOnTimerFiring();
};

NTSTATUS
TestTimer::Create(TestTimer::SPtr& Result, KAllocator& Allocator, ULONG Tag)
{
    Result = _new(Tag, Allocator) TestTimer();
    if (Result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result.Reset();
    }
    return status;
}

TestTimer::TestTimer()
{
    TestOnStartWasCalled = false;
    TestOnCancelWasCalled = false;
    TestUnsafeOnTimerFiringWasCalled = false;
}

TestTimer::~TestTimer()
{
}

VOID
TestTimer::OnReuse()
{
    KTimer::OnReuse();
    TestOnStartWasCalled = false;
    TestOnCancelWasCalled = false;
    TestUnsafeOnTimerFiringWasCalled = false;
}

VOID
TestTimer::OnStart()
{
    TestOnStartWasCalled = true;
    ScheduleTimer();
}

VOID
TestTimer::OnCancel()
{
    TestOnCancelWasCalled = true;
    CancelTimerAndComplete(STATUS_CANCELLED);
}

VOID
TestTimer::UnsafeOnTimerFiring()
{
    TestUnsafeOnTimerFiringWasCalled = true;
    Complete(STATUS_SUCCESS);
}


NTSTATUS
BasicKTimerTest()
{
    NTSTATUS                                    status;
    KAllocator&                                 allocator = KtlSystem::GlobalNonPagedAllocator();
    KSynchronizer                               completion;
    auto                                        completionCallback = completion.AsyncCompletionCallback();
    ULONGLONG const                             timerDelay = 200;
    ULONGLONG const                             timerResolution = 20;

    {
        KTimer::SPtr                                testKTimer;
        status = KTimer::Create(testKTimer, allocator, KTL_TAG_TEST);
        if (!ktl::status::succeeded(status))
        {
            KTestPrintf("BasicKTimerTest: KTimer::Create Failed: %i\n", __LINE__);
            return status;
        }

        //* Prove basic delay functionality
        auto start = std::chrono::steady_clock::now();
        testKTimer->StartTimer(timerDelay, nullptr, completionCallback);
        completion.WaitForCompletion();
        auto elapsed = ElapsedMilliseconds(start);
        status = testKTimer->Status();
        if (!ktl::status::succeeded(status))
        {
            KTestPrintf("BasicKTimerTest: Timer Failed: %i\n", __LINE__);
            return status;
        }

        if (elapsed < (timerDelay - timerResolution))
        {
            KTestPrintf("BasicKTimerTest: Timer completed too quickly (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (elapsed > (timerDelay + timerResolution + AllowedTimerOverhead(timerDelay)))
        {
            KTestPrintf("BasicKTimerTest: Timer completed too late (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        //* Prove cancel behavior
        testKTimer->Reuse();
        testKTimer->StartTimer(timerDelay, nullptr, completionCallback);
        std::this_thread::sleep_for(std::chrono::milliseconds(timerDelay / 2));
        status = testKTimer->Status();
        if (status != STATUS_PENDING)
        {
            KTestPrintf("BasicKTimerTest: Unexpected Status() - 0x%08X: %i\n", status, __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        testKTimer->Cancel();
        completion.WaitForCompletion();
        status = testKTimer->Status();
        if (status != STATUS_CANCELLED)
        {
            KTestPrintf("BasicKTimerTest: Unexpected Status() - 0x%08X: %i\n", status, __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        //* Prove reset behavior
        testKTimer->Reuse();
        start = std::chrono::steady_clock::now();
        testKTimer->StartTimer(timerDelay, nullptr, completionCallback);

        const ULONG resetCount = 2;
        for (ULONG r = 0; r < resetCount; r++)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(timerDelay / 2));

            status = testKTimer->Status();
            if (status != STATUS_PENDING)
            {
                KTestPrintf("BasicKTimerTest: Unexpected Status() - 0x%08X: %i\n", status, __LINE__);
                return STATUS_UNSUCCESSFUL;
            }

            if (testKTimer->ResetTimer(timerDelay) != true)
            {
                KTestPrintf("BasicKTimerTest: Timer failed to reset: %i\n", __LINE__);
                return STATUS_UNSUCCESSFUL;
            }
        }

        completion.WaitForCompletion();
        elapsed = ElapsedMilliseconds(start);
        status = testKTimer->Status();
        if (!ktl::status::succeeded(status))
        {
            KTestPrintf("BasicKTimerTest: Unexpected Status() - 0x%08X: %i\n", status, __LINE__);
            return status;
        }

        const ULONGLONG expectedDelay = (timerDelay / 2) * resetCount + timerDelay;
        if (elapsed < expectedDelay)
        {
            KTestPrintf("BasicKTimerTest: Timer was not properly reset and completed too quickly (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        //* Reset after the timer fires should not succeed
        if (testKTimer->ResetTimer(timerDelay) != false)
        {
            KTestPrintf("BasicKTimerTest: Timer reset succeeded when it was supposed to fail (timer has completed): %i\n", __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        //* Prove reset with cancel behavior
        for (int j = 0; j < 2; j++)
        {
            testKTimer->Reuse();
            start = std::chrono::steady_clock::now();
            testKTimer->StartTimer(timerDelay, nullptr, completionCallback);

            std::this_thread::sleep_for(std::chrono::milliseconds(timerDelay / 2));

            if (j == 0)
            {
                testKTimer->ResetTimer(timerDelay);
                testKTimer->Cancel();
            }
            else
            {
                testKTimer->Cancel();
                testKTimer->ResetTimer(timerDelay);
            }

            completion.WaitForCompletion();
            elapsed = ElapsedMilliseconds(start);
            status = testKTimer->Status();
            if (status != STATUS_CANCELLED)
            {
                KTestPrintf("BasicKTimerTest: Unexpected Status() - 0x%08X: %i\n", status, __LINE__);
                return STATUS_UNSUCCESSFUL;
            }

            if (elapsed > timerDelay)
            {
                KTestPrintf("BasicKTimerTest: Timer cancelled too late (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
                return STATUS_UNSUCCESSFUL;
            }
        }
    }

    //** Test basic derivation behavior
    {
        TestTimer::SPtr                         testTimer;

        status = TestTimer::Create(testTimer, allocator, KTL_TAG_TEST);
        if (!ktl::status::succeeded(status))
        {
            KTestPrintf("BasicKTimerTest: TestTimer::Create Failed: %i\n", __LINE__);
            return status;
        }

        //* Prove basic delay functionality
        auto start = std::chrono::steady_clock::now();
        testTimer->StartTimer(timerDelay, nullptr, completionCallback);
        completion.WaitForCompletion();
        auto elapsed = ElapsedMilliseconds(start);
        status = testTimer->Status();
        if (!ktl::status::succeeded(status))
        {
            KTestPrintf("BasicKTimerTest: TestTimer Failed: %i\n", __LINE__);
            return status;
        }

        if (elapsed < (timerDelay - timerResolution))
        {
            KTestPrintf("BasicKTimerTest: TestTimer completed too quickly (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (elapsed > (timerDelay + timerResolution + AllowedTimerOverhead(timerDelay)))
        {
            KTestPrintf("BasicKTimerTest: TestTimer completed too late (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (!testTimer->TestOnStartWasCalled)
        {
            KTestPrintf("BasicKTimerTest: TestTimer::TestOnStartWasCalled not set: %i\n", __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (!testTimer->TestUnsafeOnTimerFiringWasCalled)
        {
            KTestPrintf("BasicKTimerTest: TestTimer::TestUnsafeOnTimerFiringWasCalled not set: %i\n", __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (testTimer->TestOnCancelWasCalled)
        {
            KTestPrintf("BasicKTimerTest: TestTimer::TestOnCancelWasCalled was set - in error: %i\n", __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        //* Prove cancel behavior
        testTimer->Reuse();
        testTimer->StartTimer(timerDelay, nullptr, completionCallback);
        std::this_thread::sleep_for(std::chrono::milliseconds(timerDelay / 2));
        status = testTimer->Status();
        if (status != STATUS_PENDING)
        {
            KTestPrintf("BasicKTimerTest: Unexpected TestTimer Status() - 0x%08X: %i\n", status, __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        testTimer->Cancel();
        completion.WaitForCompletion();
        status = testTimer->Status();
        if (status != STATUS_CANCELLED)
        {
            KTestPrintf("BasicKTimerTest: Unexpected TestTimer Status() - 0x%08X: %i\n", status, __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (!testTimer->TestOnStartWasCalled)
        {
            KTestPrintf("BasicKTimerTest: TestTimer::TestOnStartWasCalled not set: %i\n", __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (testTimer->TestUnsafeOnTimerFiringWasCalled)
        {
            KTestPrintf("BasicKTimerTest: TestTimer::TestUnsafeOnTimerFiringWasCalled was set - in error: %i\n", __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (!testTimer->TestOnCancelWasCalled)
        {
            KTestPrintf("BasicKTimerTest: TestTimer::TestOnCancelWasCalled was not set: %i\n", __LINE__);
            return STATUS_UNSUCCESSFUL;
        }
    }

    return STATUS_SUCCESS;
}

NTSTATUS
AdaptiveTimerTest()
{
    NTSTATUS status;
    KAllocator& allocator = KtlSystem::GlobalNonPagedAllocator();
    KAdaptiveTimerRoot::SPtr rootTimer;
    KAdaptiveTimerRoot::TimerInstance::SPtr testKTimer;
    KSynchronizer completion;
    auto completionCallback = completion.AsyncCompletionCallback();
    ULONGLONG                                   timerDelay;
    ULONGLONG const                             timerResolution = 20;
    int i;

    KAdaptiveTimerRoot::Parameters timerParams;
    LPCWSTR newParams[] =
    {
        L"MaximumTimeout", L"1000",
        L"InitialTimeInterval", L"200"
    };

    //
    //  Initialize and modify some of the initial parameters before creating an
    //  AdaptiveTimer.
    //

    timerParams.InitializeParameters();
    timerParams.ModifyParameters( ARRAYSIZE(newParams ), newParams );

    status = KAdaptiveTimerRoot::Create(
        rootTimer,
        timerParams,
        allocator,
        KTL_TAG_TEST
        );

    if (!ktl::status::succeeded(status ))
    {
        KTestPrintf("AdaptiveTimerTest: Allocate root timer failed. Status = 0x%08X: %i\n", status, __LINE__);
        return(status);
    }

    if (rootTimer->GetCurrentTimeInterval() != 200)
    {
        KTestPrintf("AdaptiveTimerTest: Initialization failed. %d: %i\n", rootTimer->GetCurrentTimeInterval(), __LINE__);
        return(STATUS_UNSUCCESSFUL);
    }

    status = rootTimer->AllocateTimerInstance( testKTimer );

    if (!ktl::status::succeeded(status ))
    {
        KTestPrintf("AdaptiveTimerTest: Allocate instanse timer failed. Status = 0x%08X: %i\n", status, __LINE__);
        return(status);
    }

    timerDelay = rootTimer->GetCurrentTimeInterval() * 4;
    auto start = std::chrono::steady_clock::now();
    testKTimer->StartTimer(nullptr, completionCallback);
    completion.WaitForCompletion();
    auto elapsed = ElapsedMilliseconds(start);
    status = testKTimer->Status();
    testKTimer->StopTimer();
    testKTimer->Reuse();

    if (!ktl::status::succeeded(status))
    {
        KTestPrintf("AdaptiveTimerTest:  Timer Failed: %i\n", __LINE__);
        return status;
    }

    if (elapsed < (timerDelay - timerResolution))
    {
        KTestPrintf("AdaptiveTimerTest:  Timer completed too quickly (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
        return STATUS_UNSUCCESSFUL;
    }

    if (elapsed > (timerDelay + timerResolution + AllowedTimerOverhead(timerDelay)))
    {
        KTestPrintf("AdaptiveTimerTest:  Timer completed too late (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
        return STATUS_UNSUCCESSFUL;
    }

    //
    // Use very short time intervals.
    //

    for (i = 0; i < 16; i++)
    {
        testKTimer->StartTimer(nullptr, completionCallback);
        status = testKTimer->Status();
        if (status != STATUS_PENDING)
        {
            KTestPrintf("AdaptiveTimerTest:  Unexpected Status() - 0x%08X: %i\n", status, __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        testKTimer->StopTimer();
        completion.WaitForCompletion();
        status = testKTimer->Status();
        if (status != STATUS_CANCELLED)
        {
            KTestPrintf("AdaptiveTimerTest:  Unexpected Status() - 0x%08X: %i\n", status, __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        testKTimer->Reuse();
    }

    if (rootTimer->GetCurrentTimeInterval() > 35)
    {
        KTestPrintf("AdaptiveTimerTest: AdpativeTime short cycle failed. %d: %i\n", rootTimer->GetCurrentTimeInterval(), __LINE__);
         return(STATUS_UNSUCCESSFUL);
    }

    timerDelay = rootTimer->GetCurrentTimeInterval() * 4;
    start = std::chrono::steady_clock::now();
    testKTimer->StartTimer(nullptr, completionCallback);
    completion.WaitForCompletion();
    elapsed = ElapsedMilliseconds(start);
    status = testKTimer->Status();
    testKTimer->StopTimer();
    testKTimer->Reuse();

    if (!ktl::status::succeeded(status))
    {
        KTestPrintf("AdaptiveTimerTest:  Timer Failed: %i\n", __LINE__);
        return status;
    }

    if (elapsed < (timerDelay - timerResolution))
    {
        KTestPrintf("AdaptiveTimerTest:  Timer completed too quickly (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
        return STATUS_UNSUCCESSFUL;
    }

    if (elapsed > (timerDelay + timerResolution + AllowedTimerOverhead(timerDelay)))
    {
        KTestPrintf("AdaptiveTimerTest:  Timer completed too late (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
        return STATUS_UNSUCCESSFUL;
    }

    //
    // Verify backoff reaches the cap and stays there on the next retry.
    //

    timerDelay = rootTimer->GetCurrentTimeInterval() * 4;
    ULONGLONG const maximumTimeout = 1000;
    int cappedRetries = 0;
    for (i = 0; i < 16; i++)
    {
        start = std::chrono::steady_clock::now();
        testKTimer->StartTimer(nullptr, completionCallback);
        completion.WaitForCompletion();
        elapsed = ElapsedMilliseconds(start);
        status = testKTimer->Status();
        testKTimer->Reuse();

        // No StopTimer.

        if (!ktl::status::succeeded(status))
        {
            KTestPrintf("AdaptiveTimerTest:  Timer Failed: %i\n", __LINE__);
            return status;
        }

        if (elapsed < (timerDelay - timerResolution))
        {
            KTestPrintf("AdaptiveTimerTest:  Timer completed too quickly (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (elapsed > (timerDelay + timerResolution + AllowedTimerOverhead(timerDelay)))
        {
            KTestPrintf("AdaptiveTimerTest:  Timer completed too late (%llu): %i\n", static_cast<unsigned long long>(elapsed), __LINE__);
            return STATUS_UNSUCCESSFUL;
        }

        if (timerDelay == maximumTimeout && ++cappedRetries == 2)
        {
            return STATUS_SUCCESS;
        }

        timerDelay *= 2;
        if (timerDelay > maximumTimeout)
        {
            timerDelay = maximumTimeout;
        }
    }

    KTestPrintf("AdaptiveTimerTest: Retry delay did not reach the cap twice: %i\n", __LINE__);
    return STATUS_UNSUCCESSFUL;
}

NTSTATUS
KTimerTest(int argc, WCHAR* args[])
{
    static_cast<void>(argc);
    static_cast<void>(args);

    NTSTATUS status = KtlSystem::Initialize();
    if (!ktl::status::succeeded(status))
    {
        KTestPrintf("KtlSystem::Initialize failed: 0x%08X\n", status);
        return status;
    }

    KTestPrintf("Starting BasicKTimerTest\n");
    status = BasicKTimerTest();
    if (status == STATUS_SUCCESS)
    {
        KTestPrintf("Starting AdaptiveTimerTest\n");
        status = AdaptiveTimerTest();
    }
    KtlSystem::Shutdown();
    return status;
}

