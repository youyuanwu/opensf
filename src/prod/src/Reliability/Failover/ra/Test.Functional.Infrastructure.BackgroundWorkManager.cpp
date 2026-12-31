// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include <cstdint>
#include "Test.Utility.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace Common;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

namespace
{
    std::wstring const ActivityId1(L"id1");
    std::wstring const ActivityId2(L"id2");
    std::wstring const ActivityId3(L"id3");
}

class ThreadpoolStubEx : public ThreadpoolStub
{
    DENY_COPY(ThreadpoolStubEx);

public:
    ThreadpoolStubEx(ReconfigurationAgent & ra) : ThreadpoolStub(ra, false) {}

    virtual void ExecuteOnThreadpool(ThreadpoolCallback callback)
    {
        ThreadpoolStub::ExecuteOnThreadpool(callback);
        enqueueTimeStamps_.push_back(Stopwatch::Now());
    }
        
    static void WorkFunction(std::wstring const& activityId, ReconfigurationAgent& ra, BackgroundWorkManager& bgm)
    {
        ThreadpoolStubEx & tp = dynamic_cast<ThreadpoolStubEx&>(ra.Threadpool);
        std::this_thread::sleep_for(std::chrono::milliseconds(millisecondsToTakeToProcess_));
        tp.activityIds_.push_back(activityId);
        tp.workFunctionExecutionTimestamps_.push_back(Stopwatch::Now());

        bgm.OnWorkComplete();
    }

    void ProcessLastContext(ReconfigurationAgent & ra, int millisecondsToTakeToProcess = 0)
    {
        (void)ra;
        TestLog::WriteInfo(wformatString("ProcessLastContext {0}", millisecondsToTakeToProcess).c_str());
        expect(!ThreadpoolCallbacks.IsEmpty) << "Expected a context to complete" << fatal;
        millisecondsToTakeToProcess_ = millisecondsToTakeToProcess;
        ThreadpoolCallbacks.ExecuteLastAndPop(ra);
    }

    void Verify(int expectedEnqueues, int expectedExecution)
    {
        TestLog::WriteInfo(wformatString("Verify. ExpectedEnqueues {0}. ActualEnqueues {1}. ExpectedExecution {2}. ActualExecution {3}", expectedEnqueues, enqueueTimeStamps_.size(), expectedExecution, workFunctionExecutionTimestamps_.size()).c_str());

        expect(expectedEnqueues == static_cast<int>(enqueueTimeStamps_.size())) << "Expected enqueues mismatch" << fatal;
        expect(expectedExecution == static_cast<int>(workFunctionExecutionTimestamps_.size())) << "Expected exec mismatch" << fatal;
    }

    bool TryVerify(int expectedEnqueues, int expectedExecution)
    {
        if (expectedEnqueues != static_cast<int>(enqueueTimeStamps_.size()))
        {
            return false;        
        }

        if(expectedExecution != static_cast<int>(workFunctionExecutionTimestamps_.size()))
        {
            return false;
        }

        return true;
    }

public:
    static int millisecondsToTakeToProcess_;

    std::vector<StopwatchTime> workFunctionExecutionTimestamps_;
    std::vector<StopwatchTime> enqueueTimeStamps_;
    std::vector<std::wstring> activityIds_;
};

int ThreadpoolStubEx::millisecondsToTakeToProcess_;

class TestBackgroundWorkManager
{
protected:
    TestBackgroundWorkManager() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestBackgroundWorkManager() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    UnitTestContextUPtr utContext_;
    std::unique_ptr<BackgroundWorkManager> bgm_;
    ThreadpoolStubEx* tp_;
        
    void SetMinIntervalBetweenExecutionToInstantaneous()
    {
        GetConfigEntry().Test_SetValue(InstantaneousTimeSpan);
    }

    void VerifyTimeLessThan(StopwatchTime first, StopwatchTime second, TimeSpan expected)
    {
        VerifyTime(first, second, expected, true);
    }

    void VerifyTimeGreaterThan(StopwatchTime first, StopwatchTime second, TimeSpan expected)
    {
        VerifyTime(first, second, expected, false);
    }

    void VerifyTime(StopwatchTime first, StopwatchTime second, TimeSpan expected, bool isLessThan)
    {
        VerifyTime(first - second, expected, isLessThan);
    }

    void VerifyTime(TimeSpan elapsed, TimeSpan expected, bool isLessThan)
    {
        auto delta = static_cast<std::int64_t>(elapsed.TotalPositiveMilliseconds()) - static_cast<std::int64_t>(expected.TotalPositiveMilliseconds());

        std::wstring text = wformatString("Elapsed {0}. Expected {1}. Delta {2}", elapsed, expected, delta);
        TestLog::WriteInfo(Common::wformatString("{0}", text));

        // If isLessThan is true we expect the delta to be < 0 i.e. the elapsed time should have been less than expected
        // If isLessThan is false we expect the delta to be > 0
        // If these conditions do not hold then assert that the delta is within a confidence interval
        // This can happen because the measurements are based on time and context switches etc can cause the measurements to get skewed
        // Especially if there is load on the system
        if ((delta > 0 && isLessThan) ||
            (delta < 0 && !isLessThan))
        {
            // We should be within a confidence interval
            double compareTo = 4.0 * expected.TotalPositiveMilliseconds() / 5.0;
                
            // make positive
            if (delta < 0)
            {
                delta = delta * -1;
            }

            std::wstring text2 = wformatString("abs(delta) {0}. Comparing to {1}. isLessThan {2}", delta, compareTo, isLessThan);
            TestLog::WriteInfo(Common::wformatString("{0}", text2));
            expect(delta < compareTo) << fatal;
        }
    }

    TimeSpanConfigEntry & GetConfigEntry()
    {
        return utContext_->Config.MinimumIntervalBetweenReconfigurationMessageRetryEntry;
    }

    TimeSpan InstantaneousTimeSpan;
};

bool TestBackgroundWorkManager::TestSetup()
{
	InstantaneousTimeSpan = TimeSpan::FromMilliseconds(500);

	utContext_ = UnitTestContext::Create(UnitTestContext::Option::StubJobQueueManager);

    tp_ = new ThreadpoolStubEx(utContext_->RA);
    std::unique_ptr<IThreadpool> tpPtr(tp_);

    utContext_->UpdateThreadpool(std::move(tpPtr));

    GetConfigEntry().Test_SetValue(TimeSpan::Zero);

    bgm_ = std::make_unique<BackgroundWorkManager>(L"name", ThreadpoolStubEx::WorkFunction, GetConfigEntry(), utContext_->RA);

	return true;
}

bool TestBackgroundWorkManager::TestCleanup()
{
	bgm_->Close();
	bgm_.reset();
	return utContext_->Cleanup();
}

namespace Functional
{

namespace TestBackgroundWorkManagerSuite
{
struct Cases : TestBackgroundWorkManager
{
    void FirstRequestCausesEnqueueFunctionToBeCalledImmediately();
    void RequestAndProcessExecutesWorkFunction();
    void MultipleEnqueuesWithoutExecutionCauseOnlyOneContextToBeEnqueued();
    void RequestProcessAndThenRequestAfterMinIntervalCausesSecondRequestToBeEnqueuedImmediately();
    void RequestProcessAndThenRequestBeforeMinIntervalCausesSecondRequestToBeEnqueuedAfterADelay();
    void RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedImmediatelyAfterWorkIsDoneIfProcessingTookLongerThanMinRetryInterval();
    void RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedAfterWaitIfProcessingTookLessThanMinRetryInterval();
    void RequestRequestProcessProcessShouldCauseTwoExecutions();
    void MultipleCloseSucceeds();
    void RequestingAfterCloseIsNoOp();
    void ClosingWhileTimerIsArmedDoesNotCauseCb();
};

void Cases::FirstRequestCausesEnqueueFunctionToBeCalledImmediately()
{
    GetConfigEntry().Test_SetValue(TimeSpan::MaxValue);
    StopwatchTime start = Stopwatch::Now();
    bgm_->Request(L"id1");

    tp_->Verify(1, 0);
    VerifyTimeLessThan(tp_->enqueueTimeStamps_[0], start, InstantaneousTimeSpan);        
}

void Cases::RequestAndProcessExecutesWorkFunction()
{
    bgm_->Request(ActivityId1);

    tp_->ProcessLastContext(utContext_->RA);

    // work function should have been executed
    tp_->Verify(1, 1);

    Verify::VectorStrict(tp_->activityIds_, ActivityId1);
}
    
void Cases::MultipleEnqueuesWithoutExecutionCauseOnlyOneContextToBeEnqueued()
{
    // simulate 100 threads requesting execution without anyone actually executing
    const int enqueueCount = 100;
    Common::atomic_long callCount;

    StopwatchTime start = Stopwatch::Now();
    bgm_->Request(ActivityId1);

    for(int i = 0; i < 100; i++)
    {
        Common::Threadpool::Post([this, &callCount]
        {
            bgm_->Request(ActivityId2);
            ++callCount;
        });
    }

    BusyWaitUntil([&callCount, &enqueueCount] { return callCount.load() == enqueueCount; });

    // only one item should have been enqueued
    tp_->Verify(1, 0);
        
    // the enqueue should have been instantaneous with respect to the very first enqueue
    VerifyTimeLessThan(tp_->enqueueTimeStamps_[0], start, InstantaneousTimeSpan);

    // execute
    tp_->ProcessLastContext(utContext_->RA);

    Verify::VectorStrict(tp_->activityIds_, ActivityId1);
}

void Cases::RequestProcessAndThenRequestAfterMinIntervalCausesSecondRequestToBeEnqueuedImmediately()
{
    bgm_->Request(ActivityId1);

    tp_->Verify(1, 0);

    // execute the request
    tp_->ProcessLastContext(utContext_->RA);

    // nothing more should have been enqueued and the work function should have been called once
    tp_->Verify(1, 1);

    TestLog::WriteInfo(L"Setting min interval");

    // Set the min interval to a small value
    SetMinIntervalBetweenExecutionToInstantaneous();

    TestLog::WriteInfo(wformatString("Sleep {0}", Stopwatch::Now()).c_str());

    // Wait for more than that interval before resuming
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(InstantaneousTimeSpan.TotalPositiveMilliseconds() * 2)));

    TestLog::WriteInfo(wformatString("Request {0}", Stopwatch::Now()).c_str());

    // request again
    StopwatchTime start = Stopwatch::Now();
    bgm_->Request(ActivityId2);
        
    // enqueue function should have been called once more
    tp_->Verify(2, 1);
    VerifyTimeLessThan(tp_->enqueueTimeStamps_[1], start, InstantaneousTimeSpan);

    // process
    tp_->ProcessLastContext(utContext_->RA);

    Verify::VectorStrict(tp_->activityIds_, ActivityId1, ActivityId2);
}

void Cases::RequestProcessAndThenRequestBeforeMinIntervalCausesSecondRequestToBeEnqueuedAfterADelay()
{
    bgm_->Request(ActivityId1);

    tp_->Verify(1, 0);

    // execute the request
    tp_->ProcessLastContext(utContext_->RA);

    // nothing more should have been enqueued and the work function should have been called once
    tp_->Verify(1, 1);

    // Set the min interval to a small value
    SetMinIntervalBetweenExecutionToInstantaneous();

    // request again
    StopwatchTime start = Stopwatch::Now();
    bgm_->Request(ActivityId2);
        
    // enqueue function should have been called once more
    // but it should take time
    tp_->Verify(1, 1);

    BusyWaitUntil([this] { return tp_->TryVerify(2, 1); });

    // the delta should be greater than min interval
    VerifyTimeGreaterThan(tp_->enqueueTimeStamps_[1], start, InstantaneousTimeSpan);
}

void Cases::RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedImmediatelyAfterWorkIsDoneIfProcessingTookLongerThanMinRetryInterval()
{
    bgm_->Request(ActivityId1);

    tp_->Verify(1, 0);

    // set the min retry interval
    SetMinIntervalBetweenExecutionToInstantaneous();

    // request again
    bgm_->Request(ActivityId2);

    // request again - we want to make sure that activity id2 is what is passed in
    bgm_->Request(ActivityId3);

    // no change should have occurred - bgm should track that one request is pending and one is currently executing
    tp_->Verify(1, 0);

    // execute the request (in effect simulating a scenario where request execution took longer than the min retry interval)
    tp_->ProcessLastContext(utContext_->RA, static_cast<int>(InstantaneousTimeSpan.TotalMilliseconds() * 2));

    // there was already a request waiting - it should be enqueued immediately
    tp_->Verify(2, 1);
        
    // proces
    tp_->ProcessLastContext(utContext_->RA);

    Verify::VectorStrict(tp_->activityIds_, ActivityId1, ActivityId2);
}

void Cases::RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedAfterWaitIfProcessingTookLessThanMinRetryInterval()
{
    bgm_->Request(ActivityId1);

    tp_->Verify(1, 0);

    // set the min retry interval
    SetMinIntervalBetweenExecutionToInstantaneous();

    StopwatchTime start = Stopwatch::Now();

    // request again
    bgm_->Request(ActivityId2);

    // no change should have occurred - bgm should track that one request is pending and one is currently executing
    tp_->Verify(1, 0);

    // execute the request immediately
    tp_->ProcessLastContext(utContext_->RA);

    // the last request was made very recently
    // the bgm should wait until the timeout
    tp_->Verify(1, 1);

    BusyWaitUntil([this] { return tp_->TryVerify(2, 1);});
    VerifyTimeGreaterThan(tp_->enqueueTimeStamps_[1], start, InstantaneousTimeSpan);
}    
    
void Cases::RequestRequestProcessProcessShouldCauseTwoExecutions()
{
    bgm_->Request(ActivityId1);
        
    bgm_->Request(ActivityId2);

    bgm_->Request(ActivityId3);

    tp_->ProcessLastContext(utContext_->RA);

    tp_->Verify(2, 1);
        
    tp_->ProcessLastContext(utContext_->RA);

    // at this point we should have executed the second unit of work
    // verify that nothing more was enqueued for execution 
    tp_->Verify(2, 2);

    Verify::VectorStrict(tp_->activityIds_, ActivityId1, ActivityId2);
}

void Cases::MultipleCloseSucceeds()
{
    bgm_->Close();

    bgm_->Close();
}

void Cases::RequestingAfterCloseIsNoOp()
{
    bgm_->Close();

    bgm_->Request(ActivityId1);

    tp_->Verify(0, 0);
}

void Cases::ClosingWhileTimerIsArmedDoesNotCauseCb()
{
    bgm_->Request(ActivityId1);

    tp_->Verify(1, 0);

    // set the min retry interval
    SetMinIntervalBetweenExecutionToInstantaneous();

    // request again
    bgm_->Request(ActivityId2);

    bgm_->Close();

    // no change should have occurred - bgm should track that one request is pending and one is currently executing
    tp_->Verify(1, 0);

    // execute the request immediately
    tp_->ProcessLastContext(utContext_->RA);

    // the last request was made very recently
    // the bgm should wait until the timeout
    tp_->Verify(1, 1);

    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(InstantaneousTimeSpan.TotalMilliseconds() * 3)));

    tp_->Verify(1, 1);
}

static const boost::ut::suite<"Functional/TestBackgroundWorkManagerSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Functional/TestBackgroundWorkManagerSuite/FirstRequestCausesEnqueueFunctionToBeCalledImmediately"_test = [] { Cases().FirstRequestCausesEnqueueFunctionToBeCalledImmediately(); };
    "Functional/TestBackgroundWorkManagerSuite/RequestAndProcessExecutesWorkFunction"_test = [] { Cases().RequestAndProcessExecutesWorkFunction(); };
    "Functional/TestBackgroundWorkManagerSuite/MultipleEnqueuesWithoutExecutionCauseOnlyOneContextToBeEnqueued"_test = [] { Cases().MultipleEnqueuesWithoutExecutionCauseOnlyOneContextToBeEnqueued(); };
    "Functional/TestBackgroundWorkManagerSuite/RequestProcessAndThenRequestAfterMinIntervalCausesSecondRequestToBeEnqueuedImmediately"_test = [] { Cases().RequestProcessAndThenRequestAfterMinIntervalCausesSecondRequestToBeEnqueuedImmediately(); };
    "Functional/TestBackgroundWorkManagerSuite/RequestProcessAndThenRequestBeforeMinIntervalCausesSecondRequestToBeEnqueuedAfterADelay"_test = [] { Cases().RequestProcessAndThenRequestBeforeMinIntervalCausesSecondRequestToBeEnqueuedAfterADelay(); };
    "Functional/TestBackgroundWorkManagerSuite/RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedImmediatelyAfterWorkIsDoneIfProcessingTookLongerThanMinRetryInterval"_test = [] { Cases().RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedImmediatelyAfterWorkIsDoneIfProcessingTookLongerThanMinRetryInterval(); };
    "Functional/TestBackgroundWorkManagerSuite/RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedAfterWaitIfProcessingTookLessThanMinRetryInterval"_test = [] { Cases().RequestRequestAndThenProcessShouldCauseSecondRequestToBeEnqueuedAfterWaitIfProcessingTookLessThanMinRetryInterval(); };
    "Functional/TestBackgroundWorkManagerSuite/RequestRequestProcessProcessShouldCauseTwoExecutions"_test = [] { Cases().RequestRequestProcessProcessShouldCauseTwoExecutions(); };
    "Functional/TestBackgroundWorkManagerSuite/MultipleCloseSucceeds"_test = [] { Cases().MultipleCloseSucceeds(); };
    "Functional/TestBackgroundWorkManagerSuite/RequestingAfterCloseIsNoOp"_test = [] { Cases().RequestingAfterCloseIsNoOp(); };
    "Functional/TestBackgroundWorkManagerSuite/ClosingWhileTimerIsArmedDoesNotCauseCb"_test = [] { Cases().ClosingWhileTimerIsArmedDoesNotCauseCb(); };
};
}

}
