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
using namespace Common;
using namespace ReliabilityUnitTest;
using namespace Infrastructure;

namespace
{
    std::wstring DefaultActivityIdPrefix(L"foo");
}

class TimerHolder
{
    DENY_COPY(TimerHolder);
public:
    TimerHolder(std::unique_ptr<RetryTimer> && timer)
    : timer_(std::move(timer))
    {
    }

    ~TimerHolder()
    {
        if (timer_)
        {
            timer_->Close();
        }
    }

    __declspec(property(get=get_Timer)) RetryTimer & Timer;
    RetryTimer & get_Timer() { return *timer_; }

private:
    std::unique_ptr<RetryTimer> timer_;
};

std::uint32_t ShortTimerDurationInMs = 10;
std::uint32_t MiddleTimerDurationInMs = 100;

class TestRetryTimer
{
protected:
    TestRetryTimer() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestRetryTimer() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    std::unique_ptr<TimerHolder> CreateTimerHolderEx(std::uint32_t intervalInMs, RetryTimer::RetryTimerCallback const & callback)
    {
        testContext_->Config.FMMessageRetryInterval = TimeSpan::FromMilliseconds(intervalInMs);
        auto timer = std::make_unique<RetryTimer>(
            L"a", 
            testContext_->RA, 
            testContext_->Config.FMMessageRetryIntervalEntry,
            DefaultActivityIdPrefix, 
            callback);

        return std::make_unique<TimerHolder>(std::move(timer));
    }

    std::unique_ptr<TimerHolder> CreateTimerHolder(std::uint32_t intervalInMs, std::function<void ()> const & callback)
    {
        return CreateTimerHolderEx(intervalInMs, [=] (std::wstring const&, ReconfigurationAgent&) { callback(); });
    }

    std::unique_ptr<UnitTestContext> testContext_;
};

bool TestRetryTimer::TestSetup()
{
	testContext_ = UnitTestContext::Create();
	return true;
}

bool TestRetryTimer::TestCleanup()
{
	testContext_->Cleanup();
	return true;
}

namespace Functional
{

namespace TestRetryTimerSuite
{
struct Cases : TestRetryTimer
{
    void OnConstructSequenceNumberIsZero();
    void OnConstructTimerIsNotSet();
    void SetTimerInvokesCallback();
    void SetTimerIncrementsSequenceNumber();
    void SetTimerSetsIsSetToTrue();
    void TimerIsNotSetInCallback();
    void CallbackIsInvokedOnlyOnceRegardlessOfSetCount();
    void TryCancelWithEqualSequenceNumberCancelsCallback();
    void TryCancelWithLowerSequenceNumberDoesNotCancelCallback();
    void SettingTheTimerInTheCallbackWorks();
    void SetTimerThenCancelAndThenSetFiresTimer();
    void SetIsNoOpAfterClosingTimer();
    void CloseSetsTimerToNull();
    void SuccessfulTryCancelAfterCloseDoesNotRecreateTimer();
    void MultipleCloseIsNoOp();
    void CloseTimerWhileCallbackIsRunningDoesNotBlowUp();
    void ActivityIdPrefixTestHelper();
};

void Cases::OnConstructSequenceNumberIsZero()
{
    auto holder = CreateTimerHolder(ShortTimerDurationInMs, [] { });
    RetryTimer & timer = holder->Timer;
        
    expect(0 == timer.SequenceNumber) << fatal;
    timer.Close();
}

void Cases::OnConstructTimerIsNotSet()
{
    auto holder = CreateTimerHolder(ShortTimerDurationInMs, [] { });
    RetryTimer & timer = holder->Timer;

    expect(!(timer.IsSet)) << fatal;
    timer.Close();
}

void Cases::SetTimerInvokesCallback()
{
    Common::atomic_bool isInvoked(false);

    auto holder = CreateTimerHolder(ShortTimerDurationInMs, [&isInvoked] 
                                    {
                                        isInvoked.store(true);
                                    });

    RetryTimer & timer = holder->Timer;

    timer.Set();
        
    BusyWaitUntil([&isInvoked] { return isInvoked.load(); });

    timer.Close();
}

void Cases::SetTimerIncrementsSequenceNumber()
{
    auto holder = CreateTimerHolder(ShortTimerDurationInMs, []  {});

    RetryTimer & timer = holder->Timer;

    auto initialSequenceNumber = timer.SequenceNumber;

    timer.Set();

    auto finalSequenceNumber = timer.SequenceNumber;

    timer.Close();

    expect(1 == finalSequenceNumber - initialSequenceNumber) << fatal;
}

void Cases::SetTimerSetsIsSetToTrue()
{
    auto holder = CreateTimerHolder(ShortTimerDurationInMs, []  {});

    RetryTimer & timer = holder->Timer;

    timer.Set();
    expect(timer.IsSet) << fatal;
    timer.Close();
}

void Cases::TimerIsNotSetInCallback()
{
    RetryTimer* retryTimer = nullptr;
    bool timerSetValueInCallback = false;
        
    Common::atomic_bool isInvoked(false);

    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [&timerSetValueInCallback, &retryTimer, &isInvoked] 
                                    {
                                        timerSetValueInCallback = retryTimer->IsSet;
                                        isInvoked.store(true);
                                    });

    RetryTimer & timer = holder->Timer;

    retryTimer = &timer;
    timer.Set();

    BusyWaitUntil([&] () { return isInvoked.load(); });

    expect(!(timerSetValueInCallback)) << fatal;

    timer.Close();
}

void Cases::CallbackIsInvokedOnlyOnceRegardlessOfSetCount()
{
    Common::atomic_long value(0);

    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [&value] 
                                    {
                                        value++;
                                    });

    RetryTimer & timer = holder->Timer;

    timer.Set();
    timer.Set();
        
    BusyWaitUntil([&] () { return 1 == value.load(); });
        
    expect(1 == value.load()) << fatal;
    timer.Close();
}

void Cases::TryCancelWithEqualSequenceNumberCancelsCallback()
{
    Common::atomic_bool isInvoked(false);

    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [&isInvoked] 
                                    {
                                        isInvoked.store(true);
                                    });

    RetryTimer & timer = holder->Timer;

    timer.Set();
    expect(timer.IsSet) << fatal;
    expect(timer.TryCancel(timer.SequenceNumber)) << fatal;
    expect(!(timer.IsSet)) << fatal;
    std::this_thread::sleep_for(std::chrono::milliseconds(2 * MiddleTimerDurationInMs));

    // the isInvoked should be false
    expect(!(isInvoked.load())) << fatal;
        
    timer.Close();
}

void Cases::TryCancelWithLowerSequenceNumberDoesNotCancelCallback()
{
    Common::atomic_bool isInvoked(false);

    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [&isInvoked] 
                                    {
                                        isInvoked.store(true);
                                    });

    RetryTimer & timer = holder->Timer;

    timer.Set();
    expect(timer.IsSet) << fatal;
    expect(!(timer.TryCancel(timer.SequenceNumber - 1))) << fatal;
    expect(timer.IsSet) << fatal;
        
    BusyWaitUntil([&isInvoked] { return isInvoked.load(); }, 20, MiddleTimerDurationInMs * 10);

    timer.Close();
}

void Cases::SettingTheTimerInTheCallbackWorks()
{
    RetryTimer* timerPtr = nullptr;
        
    Common::atomic_long count(0);        

    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [&count, &timerPtr] 
                                    {
                                        count++;
                                        if (count.load() == 1)
                                        {
                                            timerPtr->Set();
                                        }
                                    });

    RetryTimer & timer = holder->Timer;

    timerPtr = &timer;

    timer.Set();

    BusyWaitUntil([&count] { return count.load() == 2; });

    timer.Close();
}

void Cases::SetTimerThenCancelAndThenSetFiresTimer()
{
    Common::atomic_bool isInvoked(false);

    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [&isInvoked] 
                                    {
                                        isInvoked.store(true);
                                    });

    RetryTimer & timer = holder->Timer;

    // Set the timer
    timer.Set();

    // Cancel the timer
    timer.TryCancel(timer.SequenceNumber);

    // call back cant have been invoked
    expect(!(isInvoked.load())) << fatal;

    // Set the timer again
    timer.Set();

    // callback should be invoked

    BusyWaitUntil([&isInvoked] { return isInvoked.load();});
    timer.Close();
}

void Cases::SetIsNoOpAfterClosingTimer()
{
    Common::atomic_bool isInvoked(false);

    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [&isInvoked] 
                                    {
                                        isInvoked.store(true);
                                    });

    RetryTimer & timer = holder->Timer;

    // Close the timer
    timer.Close();

    // set
    timer.Set();
    expect(!(timer.IsSet)) << fatal;

    // wait 
    std::this_thread::sleep_for(std::chrono::milliseconds(MiddleTimerDurationInMs * 4));

    // assert that cb was not invoked
    expect(!(isInvoked.load())) << fatal;
}

void Cases::CloseSetsTimerToNull()
{
    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [] 
                                    {            
                                    });

    RetryTimer & timer = holder->Timer;

    timer.Close();

    expect(timer.Test_GetRawTimer() == nullptr) << fatal;
}

void Cases::SuccessfulTryCancelAfterCloseDoesNotRecreateTimer()
{
    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [] 
                                    {            
                                    });

    RetryTimer & timer = holder->Timer;

    timer.Close();

    timer.TryCancel(timer.SequenceNumber);
    expect(!(timer.IsSet)) << fatal;

    expect(timer.Test_GetRawTimer() == nullptr) << fatal;
}

void Cases::MultipleCloseIsNoOp()
{
    auto holder = CreateTimerHolder(MiddleTimerDurationInMs, [] 
                                    {            
                                    });

    RetryTimer & timer = holder->Timer;

    timer.Close();

    timer.Close();
    expect(!(timer.IsSet)) << fatal;
}

void Cases::CloseTimerWhileCallbackIsRunningDoesNotBlowUp()
{
    ManualResetEvent ev;
    Common::atomic_bool hasCallbackStarted(false);
    Common::atomic_bool hasCallbackEnded(false);

    auto holder = CreateTimerHolder(ShortTimerDurationInMs, [&] 
                                    {            
                                        hasCallbackStarted.store(true);
                                        ev.WaitOne();
                                        hasCallbackEnded.store(true);
                                    });

    RetryTimer & timer = holder->Timer;

    // reset the event
    ev.Reset();
        
    // Set the timer
    timer.Set();

    // Wait for the callback to start and it to wait on the event
    BusyWaitUntil([&] { return hasCallbackStarted.load(); });

    // Close the timer while callback is running
    timer.Close();

    // Timer should be null
    expect(nullptr == timer.Test_GetRawTimer()) << fatal;

    // Set the event - this resumes the cb
    ev.Set();

    // Wait for callback to end
    BusyWaitUntil([&] { return hasCallbackEnded.load(); });

    // Set again - this should not AV either
    timer.Set();
}

void Cases::ActivityIdPrefixTestHelper()
{
    ExclusiveLock lock;
    std::vector<std::wstring> activityIds;

    std::size_t totalTries = 3;

    auto holder = CreateTimerHolderEx(ShortTimerDurationInMs, [&] (std::wstring const & aid, ReconfigurationAgent&)
                                        {
                                            AcquireExclusiveLock grab(lock);
                                            activityIds.push_back(aid);
                                        });

    RetryTimer & timer = holder->Timer;

    // let callbacks happen
    for(std::size_t i = 0; i < totalTries; i++)
    {
        std::size_t expected = i + 1;
        timer.Set();
        BusyWaitUntil([&] () -> bool
            {
                AcquireExclusiveLock grab(lock);
                return expected == activityIds.size();
            });
    }

    // close timer
    timer.Close();

    // assert three callbacks
    expect(totalTries == activityIds.size()) << fatal;

    // each aid should start with the correct prefix
    for(std::size_t i = 0; i < activityIds.size(); i++)
    {
        expect(0 == activityIds[i].compare(0, DefaultActivityIdPrefix.size(), DefaultActivityIdPrefix.c_str())) << fatal;
    }

    // each aid should be unique
    for(std::size_t i = 0; i < activityIds.size(); i++)
    {
        for(std::size_t j = 0; j < activityIds.size(); j++)
        {
            if (i == j) 
            {
                continue;
            }

            expect(activityIds[i] != activityIds[j]) << fatal;
        }
    }
}

static const boost::ut::suite<"Functional/TestRetryTimerSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Functional/TestRetryTimerSuite/OnConstructSequenceNumberIsZero"_test = [] { Cases().OnConstructSequenceNumberIsZero(); };
    "Functional/TestRetryTimerSuite/OnConstructTimerIsNotSet"_test = [] { Cases().OnConstructTimerIsNotSet(); };
    "Functional/TestRetryTimerSuite/SetTimerInvokesCallback"_test = [] { Cases().SetTimerInvokesCallback(); };
    "Functional/TestRetryTimerSuite/SetTimerIncrementsSequenceNumber"_test = [] { Cases().SetTimerIncrementsSequenceNumber(); };
    "Functional/TestRetryTimerSuite/SetTimerSetsIsSetToTrue"_test = [] { Cases().SetTimerSetsIsSetToTrue(); };
    "Functional/TestRetryTimerSuite/TimerIsNotSetInCallback"_test = [] { Cases().TimerIsNotSetInCallback(); };
    "Functional/TestRetryTimerSuite/CallbackIsInvokedOnlyOnceRegardlessOfSetCount"_test = [] { Cases().CallbackIsInvokedOnlyOnceRegardlessOfSetCount(); };
    "Functional/TestRetryTimerSuite/TryCancelWithEqualSequenceNumberCancelsCallback"_test = [] { Cases().TryCancelWithEqualSequenceNumberCancelsCallback(); };
    "Functional/TestRetryTimerSuite/TryCancelWithLowerSequenceNumberDoesNotCancelCallback"_test = [] { Cases().TryCancelWithLowerSequenceNumberDoesNotCancelCallback(); };
    "Functional/TestRetryTimerSuite/SettingTheTimerInTheCallbackWorks"_test = [] { Cases().SettingTheTimerInTheCallbackWorks(); };
    "Functional/TestRetryTimerSuite/SetTimerThenCancelAndThenSetFiresTimer"_test = [] { Cases().SetTimerThenCancelAndThenSetFiresTimer(); };
    "Functional/TestRetryTimerSuite/SetIsNoOpAfterClosingTimer"_test = [] { Cases().SetIsNoOpAfterClosingTimer(); };
    "Functional/TestRetryTimerSuite/CloseSetsTimerToNull"_test = [] { Cases().CloseSetsTimerToNull(); };
    "Functional/TestRetryTimerSuite/SuccessfulTryCancelAfterCloseDoesNotRecreateTimer"_test = [] { Cases().SuccessfulTryCancelAfterCloseDoesNotRecreateTimer(); };
    "Functional/TestRetryTimerSuite/MultipleCloseIsNoOp"_test = [] { Cases().MultipleCloseIsNoOp(); };
    "Functional/TestRetryTimerSuite/CloseTimerWhileCallbackIsRunningDoesNotBlowUp"_test = [] { Cases().CloseTimerWhileCallbackIsRunningDoesNotBlowUp(); };
    "Functional/TestRetryTimerSuite/ActivityIdPrefixTestHelper"_test = [] { Cases().ActivityIdPrefixTestHelper(); };
};
}

}
