// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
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

class TestBackgroundWorkManagerWithRetry
{
protected:
    TestBackgroundWorkManagerWithRetry() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestBackgroundWorkManagerWithRetry() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    std::unique_ptr<BackgroundWorkManagerWithRetry> bgmr_;
    UnitTestContextUPtr utContext_;

    int workFunctionCount_;
    void Request();

    class MyThreadpoolStub : public ThreadpoolStub
    {
    public:
        MyThreadpoolStub(ReconfigurationAgent & ra) : ThreadpoolStub(ra, false) {}

        virtual void ExecuteOnThreadpool(ThreadpoolCallback callback)
        {
            callback();
        }
    };
};

bool TestBackgroundWorkManagerWithRetry::TestSetup()
{
	utContext_ = UnitTestContext::Create(UnitTestContext::Option::StubJobQueueManager);
    workFunctionCount_ = 0;

    IThreadpoolUPtr threadpoolStub(new MyThreadpoolStub(utContext_->RA));
    utContext_->UpdateThreadpool(std::move(threadpoolStub));

    utContext_->Config.MinimumIntervalBetweenPeriodicStateCleanup = TimeSpan::Zero;

	// The large timer retry interval is to make sure that the timer does not fire
	// These tests validate that the timer was set using the IsSet property on the timer
	// and cancel the timer before it fires
	utContext_->Config.FMMessageRetryInterval = TimeSpan::FromMilliseconds(1000);

    bgmr_ = std::make_unique<BackgroundWorkManagerWithRetry>(
		L"id",
		L"aidprefix",
        [this](std::wstring const &, ReconfigurationAgent&, BackgroundWorkManagerWithRetry&)
        {
            workFunctionCount_++;
        },
        utContext_->Config.MinimumIntervalBetweenPeriodicStateCleanupEntry,
		utContext_->Config.FMMessageRetryIntervalEntry,
		utContext_->RA);

	return true;
}

bool TestBackgroundWorkManagerWithRetry::TestCleanup()
{
	bgmr_->Close();
	bgmr_.reset();

	return utContext_->Cleanup();
}

void TestBackgroundWorkManagerWithRetry::Request()
{
	bgmr_->Request(L"a");
}

namespace Functional
{

namespace TestBackgroundWorkManagerWithRetrySuite
{
struct Cases : TestBackgroundWorkManagerWithRetry
{
    void RequestCausesCallbackToExecute();
    void SetTimerArmsTheTimer();
    void AskingForRetryAlsoArmsTimer();
    void NotAskingForRetryDoesNotRearmTimer();
    void TimerIsNotCancelledIfSetCallComesWhileCbRuns();
    void CompletingWorkWithImmediateCausesRetry();
};

void Cases::RequestCausesCallbackToExecute()
{
    Request();

    // the cb should execute
    expect(1 == workFunctionCount_) << fatal;

    // compelte the work function
    bgmr_->OnWorkComplete(false);
}

void Cases::SetTimerArmsTheTimer()
{
    bgmr_->SetTimer();

    // Timer sequence number should change i.e. it is armed
    expect(bgmr_->RetryTimerObj.IsSet) << fatal;

    // the cb should execute eventually
    BusyWaitUntil([&] { return workFunctionCount_ == 1;});
}

void Cases::AskingForRetryAlsoArmsTimer()
{       
    Request();

    // Complete cb and ask for retry
    bgmr_->OnWorkComplete(true);

    // Timer sequence number should change i.e. it is armed
    expect(bgmr_->RetryTimerObj.IsSet) << fatal;

    // the cb should execute eventually
    BusyWaitUntil([&] { return workFunctionCount_ == 2;});
}

void Cases::NotAskingForRetryDoesNotRearmTimer()
{
    Request();

    // Complete cb and do not ask for retry
    bgmr_->OnWorkComplete(false);

    // Timer sequence number should change i.e. it is armed
    expect(!(bgmr_->RetryTimerObj.IsSet)) << fatal;
}

void Cases::TimerIsNotCancelledIfSetCallComesWhileCbRuns()
{
    Request();

    // while the cb is running set the timer again
    bgmr_->SetTimer();

    // Complete cb and do not ask for retry
    bgmr_->OnWorkComplete(false);

    expect(bgmr_->RetryTimerObj.IsSet) << fatal;
}

void Cases::CompletingWorkWithImmediateCausesRetry()
{
    Request();

    bgmr_->OnWorkComplete(BackgroundWorkRetryType::Immediate);

    expect(2 == workFunctionCount_) << fatal;

    expect(!(bgmr_->RetryTimerObj.IsSet)) << fatal;
}

static const boost::ut::suite<"Functional/TestBackgroundWorkManagerWithRetrySuite"> tests = []
{
    using boost::ut::operator""_test;
    "Functional/TestBackgroundWorkManagerWithRetrySuite/RequestCausesCallbackToExecute"_test = [] { Cases().RequestCausesCallbackToExecute(); };
    "Functional/TestBackgroundWorkManagerWithRetrySuite/SetTimerArmsTheTimer"_test = [] { Cases().SetTimerArmsTheTimer(); };
    "Functional/TestBackgroundWorkManagerWithRetrySuite/AskingForRetryAlsoArmsTimer"_test = [] { Cases().AskingForRetryAlsoArmsTimer(); };
    "Functional/TestBackgroundWorkManagerWithRetrySuite/NotAskingForRetryDoesNotRearmTimer"_test = [] { Cases().NotAskingForRetryDoesNotRearmTimer(); };
    "Functional/TestBackgroundWorkManagerWithRetrySuite/TimerIsNotCancelledIfSetCallComesWhileCbRuns"_test = [] { Cases().TimerIsNotCancelledIfSetCallComesWhileCbRuns(); };
    "Functional/TestBackgroundWorkManagerWithRetrySuite/CompletingWorkWithImmediateCausesRetry"_test = [] { Cases().CompletingWorkWithImmediateCausesRetry(); };
};
}

}
