// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Timer.h"
#include <ktl.h>
#include <windows.h>
#include "Common/Atomics.h"
#include "Common/CommonConfig.h"
#include "Common/IntegerTypes.h"
#include "Common/RwLock.h"
#include "Common/Stopwatch.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;


using namespace std;

namespace Common
{
    Common::StringLiteral const TraceType("TimerTests");
    namespace TimerTests
    {

    void BasicTest(TimeSpan dueTime)
    {
        Common::atomic_long callCounter(0);
        ManualResetEvent callbackReadyToComplete(false);
        ManualResetEvent callbackAllowedToComplete(false);
        ManualResetEvent callbackCompleted(false);

        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [&callCounter, &callbackReadyToComplete, &callbackAllowedToComplete, &callbackCompleted]
            (TimerSPtr const &)
            {
                ++ callCounter;
                callbackReadyToComplete.Set();
                expect(callbackAllowedToComplete.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
                callbackCompleted.Set();
            });

        timer->Change(dueTime);

        callbackReadyToComplete.WaitOne();
        Trace.WriteInfo(TraceType, "callbackReadyToComplete.WaitOne() returned");
        expect(callCounter.load() == 1) << fatal;

        callbackAllowedToComplete.Set();

        timer->Cancel();
        timer.reset();

        expect(callbackCompleted.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
    }

    void TestCancelInCallback()
    {
        Common::ManualResetEvent callbackStartSignal(false);
        Common::ManualResetEvent callbackCompleted(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [&](TimerSPtr const & timerSPtr)
            {
                Trace.WriteNoise(TraceType, "in timer callback refCount = {0}", timerSPtr.use_count());
                callbackStartSignal.WaitOne();
                Trace.WriteNoise(TraceType, "Cancelling timer in callback ...");
                timerSPtr->Cancel();

                Trace.WriteNoise(TraceType, "in timer callback refCount = {0}", timerSPtr.use_count());
                Trace.WriteInfo(TraceType, "Timer canceled in callback");
                callbackCompleted.Set();
            });
        timer->Change(TimeSpan::Zero);
        callbackStartSignal.Set();
        callbackCompleted.WaitOne();
        Trace.WriteInfo(TraceType, "callbackCompleted.WaitOne() returned");
        timer.reset();
        LONG refCount = timer.use_count();
        Trace.WriteNoise(TraceType, "timer refCount = {0}", refCount);
        expect(refCount <= 1) << fatal;
    }

    void TestRecurringNoConcurrency()
    {
        const LONG total = 10;
        shared_ptr<atomic_long> callCounter = make_shared<atomic_long>(0);
        shared_ptr<ManualResetEvent> taskCompleted = make_shared<ManualResetEvent>(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [=](TimerSPtr const &)
            {
                if (callCounter->load() < total)
                {
                    ++ (*callCounter);
                    if (callCounter->load() == total)
                    {
                        taskCompleted->Set();
                    }
                }
            }, false);

        timer->Change(Common::TimeSpan::Zero, Common::TimeSpan::FromMilliseconds(1));

        taskCompleted->WaitOne();
        Trace.WriteNoise(TraceType, "taskCompleted.WaitOne() returned");
        expect(callCounter->load() == total) << fatal;

        timer->Cancel();
    }

    void TestRecurringNoConcurrencyCancelInCallback()
    {
        const LONG total = 10;
        shared_ptr<atomic_long> callCounter = make_shared<atomic_long>(0);
        shared_ptr<ManualResetEvent> taskCompleted = make_shared<ManualResetEvent>(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [=](TimerSPtr const & timerSPtr)
            {
                if (callCounter->load() < total)
                {
                    Trace.WriteNoise(TraceType, "incrementing callCounter ...");
                    auto value = ++ (*callCounter);
                    Trace.WriteNoise(TraceType, "callCounter incremented to {0}", callCounter->load());

                    if (value == total)
                    {
                        Trace.WriteNoise(TraceType, "Cancelling timer in callback ...");
                        timerSPtr->Cancel();
                        Trace.WriteNoise(TraceType, "timer cancelled");
                        taskCompleted->Set();
                        Trace.WriteNoise(TraceType, "taskCompleted set");
                    }
                }
            }, false);
        timer->Change(Common::TimeSpan::Zero, Common::TimeSpan::FromMilliseconds(1));
        expect(taskCompleted->WaitOne(TimeSpan::FromSeconds(30))) << fatal;

#ifdef PLATFORM_UNIX
        // POSIX timer does not support wait for callback completion
        expect(callCounter->load() >= total) << fatal;
#else
        expect(callCounter->load() == total) << fatal;
#endif
    }

    void TestRecurringWithConcurrency()
    {
        const LONG teamSize = 10;
        shared_ptr<RwLock> lock = make_shared<RwLock>();
        shared_ptr<atomic_long> callCounter = make_shared<atomic_long>(0);
        shared_ptr<ManualResetEvent> taskCompleted = make_shared<ManualResetEvent>(false);
        shared_ptr<ManualResetEvent> allCallbackReadySignal = make_shared<ManualResetEvent>(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [=](TimerSPtr const &)
            {
                bool teamFull = false;
                bool needToWaitForOthers = false;
                {
                    AcquireWriteLock grab(*lock);
                    if (callCounter->load() < teamSize)
                    {
                        Trace.WriteNoise(TraceType, "incrementing callCounter ...");
                        ++ (*callCounter);
                        Trace.WriteNoise(TraceType, "callCounter incremented to {0}", callCounter->load());
                        needToWaitForOthers = callCounter->load() < teamSize;
                    }
                    else
                    {
                        teamFull = true;
                    }
                }

                if (!teamFull)
                {
                    if (needToWaitForOthers)
                    {
                        Trace.WriteNoise(TraceType, "waiting for other callback instances to be called ...");
                        allCallbackReadySignal->WaitOne();
                        Trace.WriteNoise(TraceType, "all callback instances are ready now.");
                    }
                    else
                    {
                        Trace.WriteNoise(TraceType, "setting allCallbacksReadySignal ...");
                        allCallbackReadySignal->Set();
                        Trace.WriteNoise(TraceType, "allCallbacksReadySignal set");
                    }

                    bool setTaskCompleted;
                    {
                        AcquireWriteLock grab(*lock);
                        Trace.WriteNoise(TraceType, "concurrently incrementing callCounter ...");
                        ++ (*callCounter);
                        Trace.WriteNoise(TraceType, "callCounter incremented to {0}", callCounter->load());
                        setTaskCompleted = (callCounter->load() == teamSize + teamSize);
                    }

                    if (setTaskCompleted)
                    {
                        Trace.WriteNoise(TraceType, "setting taskCompleted");
                        taskCompleted->Set();
                        Trace.WriteNoise(TraceType, "taskCompleted set");
                    }
                }
            },
            true);
        timer->Change(Common::TimeSpan::Zero, Common::TimeSpan::FromMilliseconds(1));
        taskCompleted->WaitOne();
        Trace.WriteNoise(TraceType, "taskCompleted.WaitOne() returned");
        expect(callCounter->load() == teamSize + teamSize) << fatal;
        timer->Cancel();
        Trace.WriteNoise(TraceType, "timer cancelled");
    }

    void TestRecurringWithConcurrencyCancelInCallback()
    {
        const LONG teamSize = 10;
        shared_ptr<RwLock> lock = make_shared<RwLock>();
        shared_ptr<atomic_long> callCounter = make_shared<atomic_long>(0);
        shared_ptr<ManualResetEvent> taskCompleted = make_shared<ManualResetEvent>(false);
        shared_ptr<ManualResetEvent> allCallbackReadySignal = make_shared<ManualResetEvent>(false);
        shared_ptr<atomic_bool> timerCanceled = make_shared<atomic_bool>(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [=](TimerSPtr const & timerSPtr)
            {
                bool teamFull = false;
                bool needToWaitForOthers = false;
                {
                    AcquireWriteLock grab(*lock);
                    if (callCounter->load() < teamSize)
                    {
                        Trace.WriteNoise(TraceType, "incrementing callCounter ...");
                        ++ (*callCounter);
                        Trace.WriteNoise(TraceType, "callCounter incremented to {0}", callCounter->load());
                        needToWaitForOthers = callCounter->load() < teamSize;
                    }
                    else
                    {
                        teamFull = true;
                    }
                }

                if (!teamFull)
                {
                    if (needToWaitForOthers)
                    {
                        Trace.WriteNoise(TraceType, "waiting for other callback instances to be called ...");
                        allCallbackReadySignal->WaitOne();
                        Trace.WriteNoise(TraceType, "all callback instances are ready now.");
                    }
                    else
                    {
                        Trace.WriteNoise(TraceType, "setting allCallbacksReadySignal ...");
                        allCallbackReadySignal->Set();
                        Trace.WriteNoise(TraceType, "allCallbacksReadySignal set");
                    }

                    bool setTaskCompleted;
                    {
                        AcquireWriteLock grab(*lock);
                        Trace.WriteNoise(TraceType, "concurrently incrementing callCounter ...");
                        ++ (*callCounter);
                        Trace.WriteNoise(TraceType, "callCounter incremented to {0}", callCounter->load());
                        setTaskCompleted = (callCounter->load() == teamSize + teamSize);
                    }

                    if (setTaskCompleted)
                    {
                        timerCanceled->store(true);
                        Trace.WriteNoise(TraceType, "Cancelling timer in callback ...");
                        timerSPtr->Cancel();
                        Trace.WriteNoise(TraceType, "timer got canceled in callback");
                        taskCompleted->Set();
                        Trace.WriteNoise(TraceType, "taskCompleted set");
                    }
                }
            },
            true);
        timer->Change(Common::TimeSpan::Zero, Common::TimeSpan::FromMilliseconds(1));
        taskCompleted->WaitOne();
        Trace.WriteNoise(TraceType, "taskCompleted.WaitOne() returned");
        expect(callCounter->load() == teamSize + teamSize) << fatal;
        expect(timerCanceled->load()) << fatal;
    }


#ifdef PLATFORM_UNIX

#include <unistd.h>
#include <sys/syscall.h>

    static void BasicTest_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        BasicTest(TimeSpan::Zero);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestOneTickDueTime_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        BasicTest(TimeSpan::FromTicks(1));

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerCancelInCallback_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        TestCancelInCallback();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringNoConcurrency_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        TestRecurringNoConcurrency();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringNoConcurrencyCancelInCallback_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        TestRecurringNoConcurrencyCancelInCallback();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringWithConcurrency_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        TestRecurringWithConcurrency();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringWithConcurrencyCancelInCallback_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        TestRecurringWithConcurrencyCancelInCallback();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void ScaleTestFunc(TimeSpan dueTime, bool limitToOneShot)
    {
        auto timerCountBefore = Timer::ObjCount.load();
        Trace.WriteInfo(TraceType, "timerCount before = {0}", timerCountBefore);

        auto testStart = Stopwatch::Now();

        vector<TimerSPtr> timers;
        Common::AutoResetEvent allCompleted(false);
        atomic_long callCount(0);
        const uint timerCount = 10000;
        for(uint i = 0; i < timerCount; ++i)
        {
            TimerSPtr timer = Timer::Create(
                TimerTagDefault,
                [&](TimerSPtr const & timer)
                {
                    auto value = ++callCount;
                    Trace.WriteInfo(TraceType, "tid = {0:x}, callCount = {1}", syscall(SYS_gettid), value); 
                    if (value == timerCount)
                    {
                        allCompleted.Set();
                    }
                });

            if (limitToOneShot) timer->LimitToOneShot();
            timers.emplace_back(move(timer));
        }

        for(auto const & timer : timers)
        {
            timer->Change(dueTime);
        }

        const TimeSpan CompletionWait = TimeSpan::FromSeconds(30);
        bool expectComplete = (dueTime < CompletionWait); 
        if (expectComplete)
        {
            expect(allCompleted.WaitOne(CompletionWait)) << fatal;
        }
        auto afterWait = Stopwatch::Now();

        auto timerDisposeDelay = CommonConfig::GetConfig().TimerDisposeDelay;
        auto extraWait = timerDisposeDelay + timerDisposeDelay - (afterWait - testStart);
        if (extraWait > TimeSpan::Zero)
        {
            Trace.WriteInfo(TraceType, "wait {0} for timers created before this test to dispose", extraWait);
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(extraWait.TotalPositiveMilliseconds())));
        }

        // clean up timers created in this test
        for(auto const & timer : timers)
        {
            timer->Cancel();
        }
        timers.clear();

        // wait for TimerFinalizer to dispose all timers
        // config Common/TimerDisposeDelay is set to 1 seconds in Common.Test.exe.cfg
        auto checkInterval = TimeSpan::FromMilliseconds(300);
        TimeSpan totalWait = TimeSpan::Zero;
        while((Timer::ObjCount.load() > timerCountBefore) && (totalWait < TimeSpan::FromSeconds(60)))
        {
            Trace.WriteInfo(TraceType, "Timer::ObjCount = {0}", Timer::ObjCount.load());
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(checkInterval.TotalMilliseconds())));
            totalWait = totalWait + checkInterval;
        }

        auto timerCountAfter = Timer::ObjCount.load();
        Trace.WriteInfo(TraceType, "timerCount after = {0}", timerCountAfter);
        expect(timerCountBefore >= timerCountAfter) << fatal;

        if (expectComplete)
        {
            expect(callCount.load() == timerCount) << fatal; //make sure callback is not called more than requested
        }
    }

    static void ScaleTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        ScaleTestFunc(TimeSpan::Zero, false);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void ScaleTest_AlwaysQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 0;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        ScaleTestFunc(TimeSpan::Zero, false);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void ScaleTest_MayQueue()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto saved = CommonConfig::GetConfig().PosixTimerLimit;
        CommonConfig::GetConfig().PosixTimerLimit = 10;
        KFinally([=] { CommonConfig::GetConfig().PosixTimerLimit = saved; });

        ScaleTestFunc(TimeSpan::Zero, false);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void ScaleTest_LimitToOneShot()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        ScaleTestFunc(TimeSpan::Zero, true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void ScaleTest_LimitToOneShot2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        ScaleTestFunc(TimeSpan::FromSeconds(100), true);

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    static void TestTimerWaitOnCancel()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Common::atomic_long callCounter(0);
        Common::AutoResetEvent callbackStarted(false);
        TimerSPtr timer = Timer::Create(
            "TestTimerWaitOnCancel",
            [&callCounter, &callbackStarted](TimerSPtr const &)
            {
                callbackStarted.Set();
                std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Wait for Cancel() to be called on the main test thread
                ++ callCounter;
            },
            false);

        timer->SetCancelWait();
        timer->Change(Common::TimeSpan::Zero);
        expect(callbackStarted.WaitOne(Common::TimeSpan::FromSeconds(30))) << fatal;
        timer->Cancel();
        timer.reset();

        auto callCounterValue = callCounter.load();
        Trace.WriteInfo(TraceType, "callCounter = {0}", callCounterValue);
        expect(callCounterValue == 1) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerWaitOnCancel2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Common::atomic_long callCounter(0);
        Common::AutoResetEvent callbackStarted(false);
        TimerSPtr timer = Timer::Create(
            "TestTimerWaitOnCancel2",
            [&callCounter, &callbackStarted](TimerSPtr const &)
            {
                callbackStarted.Set();
                std::this_thread::sleep_for(std::chrono::milliseconds(100)); // Wait for Cancel() to be called on the main test thread
                ++ callCounter;
            },
            false);

        timer->SetCancelWait();
        timer->Change(TimeSpan::Zero, TimeSpan::FromMilliseconds(1));
        expect(callbackStarted.WaitOne(Common::TimeSpan::FromSeconds(30))) << fatal;
        timer->Cancel();
        timer.reset();

        auto callCounterValue = callCounter.load();
        Trace.WriteInfo(TraceType, "callCounter = {0}", callCounterValue);
        expect(callCounterValue >= 1) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerWaitOnCancelFromCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Common::AutoResetEvent callbackCompleted(false);
        TimerSPtr timer = Timer::Create(
            __FUNCTION__,
            [&callbackCompleted](TimerSPtr const & timer)
            {
                // This cancel will be scheduled on threadpool, so no deadlock will occur
                timer->Cancel();
                callbackCompleted.Set();
            },
            false);

        timer->SetCancelWait();
        timer->Change(Common::TimeSpan::Zero);
        expect(callbackCompleted.WaitOne(Common::TimeSpan::FromSeconds(30))) << fatal;
        timer.reset();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestOneTickDueTime()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTest(TimeSpan::FromTicks(1));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerCancelInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        TestCancelInCallback();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringNoConcurrency()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        TestRecurringNoConcurrency();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringNoConcurrencyCancelInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        TestRecurringNoConcurrencyCancelInCallback();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringWithConcurrency()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        TestRecurringWithConcurrency();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerRecurringWithConcurrencyCancelInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        TestRecurringWithConcurrencyCancelInCallback();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerChangingDueTimeBeforeFiring()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        Common::atomic_long callCounter(0);
        shared_ptr<ManualResetEvent> callbackReadyToComplete = make_shared<ManualResetEvent>(false);
        shared_ptr<ManualResetEvent> callbackAllowedToComplete = make_shared<ManualResetEvent>(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [&callCounter, callbackReadyToComplete, callbackAllowedToComplete](TimerSPtr const &)
            {
                ++ callCounter;
                callbackReadyToComplete->Set();
                expect(callbackAllowedToComplete->WaitOne(TimeSpan::FromSeconds(30))) << fatal;
            });

        timer->Change(Common::TimeSpan::FromSeconds(3));
        timer->Change(Common::TimeSpan::Zero);

        callbackAllowedToComplete->Set();

        expect(callbackReadyToComplete->WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        expect(callCounter.load() == 1) << fatal;

        timer->Cancel();
        timer.reset();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerChangingDueTimeInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const LONG totalExpected = 10;
        shared_ptr<atomic_long> callCounter = make_shared<atomic_long>(0);
        shared_ptr<ManualResetEvent> taskCompleted = make_shared<ManualResetEvent>(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [=](TimerSPtr const & timerSPtr)
            {
                if (callCounter->load() < totalExpected)
                {
                    Trace.WriteNoise(TraceType, "incrementing callCounter ...");
                    ++ (*callCounter);
                    Trace.WriteNoise(TraceType, "callCounter incremented to {0}", callCounter->load());
                    timerSPtr->Change(Common::TimeSpan::FromMilliseconds(1));
                }
                else
                {
                    taskCompleted->Set();
                    Trace.WriteNoise(TraceType, "taskCompleted set");
                }
            },
            true);
        timer->Change(Common::TimeSpan::Zero);
        taskCompleted->WaitOne();
        timer->Cancel();
        Trace.WriteInfo(TraceType, "callCounter = {0}", callCounter->load());
        expect(callCounter->load() == totalExpected) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TestTimerChangingDueTimeInCallbackCancelInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        const LONG totalExpected = 10;
        shared_ptr<atomic_long> callCounter = make_shared<atomic_long>(0);
        shared_ptr<ManualResetEvent> taskCompleted = make_shared<ManualResetEvent>(false);
        TimerSPtr timer = Timer::Create(
            TimerTagDefault,
            [=](TimerSPtr const & timerSPtr)
            {
                if (callCounter->load() == totalExpected)
                {
                    Trace.WriteNoise(TraceType, "Cancelling timer in callback ...");
                    timerSPtr->Cancel();
                    Trace.WriteNoise(TraceType, "timer got canceled in callback");
                    taskCompleted->Set();
                    Trace.WriteNoise(TraceType, "taskCompleted set");
                }
                else
                {
                    Trace.WriteNoise(TraceType, "incrementing callCounter ...");
                    ++ (*callCounter);
                    Trace.WriteNoise(TraceType, "callCounter incremented to {0}", callCounter->load());
                    timerSPtr->Change(Common::TimeSpan::FromMilliseconds(1));
                }
            },
            true);
        timer->Change(Common::TimeSpan::Zero);
        taskCompleted->WaitOne();
        Trace.WriteInfo(TraceType, "callCounter = {0}", callCounter->load());
        expect(callCounter->load() == totalExpected) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }


    static void CancelWithoutStart()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        TimerSPtr timer = Timer::Create(TimerTagDefault, [](TimerSPtr const &) {});
        timer->Cancel();

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"TimerTests"> tests = []
    {
        using boost::ut::operator""_test;
        using boost::ut::operator/;
#ifdef PLATFORM_UNIX
        "TimerTests/BasicTest_AlwaysQueue"_test = BasicTest_AlwaysQueue;
        "TimerTests/TestOneTickDueTime_AlwaysQueue"_test = TestOneTickDueTime_AlwaysQueue;
        "TimerTests/TestTimerCancelInCallback_AlwaysQueue"_test = TestTimerCancelInCallback_AlwaysQueue;
        "TimerTests/TestTimerRecurringNoConcurrency_AlwaysQueue"_test = TestTimerRecurringNoConcurrency_AlwaysQueue;
        "TimerTests/TestTimerRecurringNoConcurrencyCancelInCallback_AlwaysQueue"_test = TestTimerRecurringNoConcurrencyCancelInCallback_AlwaysQueue;
        "TimerTests/TestTimerRecurringWithConcurrency_AlwaysQueue"_test = TestTimerRecurringWithConcurrency_AlwaysQueue;
        "TimerTests/TestTimerRecurringWithConcurrencyCancelInCallback_AlwaysQueue"_test = TestTimerRecurringWithConcurrencyCancelInCallback_AlwaysQueue;
        boost::ut::tag("manual") / "TimerTests/ScaleTest"_test = ScaleTest;
        boost::ut::tag("manual") / "TimerTests/ScaleTest_AlwaysQueue"_test = ScaleTest_AlwaysQueue;
        boost::ut::tag("manual") / "TimerTests/ScaleTest_MayQueue"_test = ScaleTest_MayQueue;
        boost::ut::tag("manual") / "TimerTests/ScaleTest_LimitToOneShot"_test = ScaleTest_LimitToOneShot;
        boost::ut::tag("manual") / "TimerTests/ScaleTest_LimitToOneShot2"_test = ScaleTest_LimitToOneShot2;
#endif
        "TimerTests/TestTimerWaitOnCancel"_test = TestTimerWaitOnCancel;
        "TimerTests/TestTimerWaitOnCancel2"_test = TestTimerWaitOnCancel2;
        "TimerTests/TestTimerWaitOnCancelFromCallback"_test = TestTimerWaitOnCancelFromCallback;
        "TimerTests/TestOneTickDueTime"_test = TestOneTickDueTime;
        "TimerTests/TestTimerCancelInCallback"_test = TestTimerCancelInCallback;
        "TimerTests/TestTimerRecurringNoConcurrency"_test = TestTimerRecurringNoConcurrency;
        "TimerTests/TestTimerRecurringNoConcurrencyCancelInCallback"_test = TestTimerRecurringNoConcurrencyCancelInCallback;
        "TimerTests/TestTimerRecurringWithConcurrency"_test = TestTimerRecurringWithConcurrency;
        "TimerTests/TestTimerRecurringWithConcurrencyCancelInCallback"_test = TestTimerRecurringWithConcurrencyCancelInCallback;
        "TimerTests/TestTimerChangingDueTimeBeforeFiring"_test = TestTimerChangingDueTimeBeforeFiring;
        "TimerTests/TestTimerChangingDueTimeInCallback"_test = TestTimerChangingDueTimeInCallback;
        "TimerTests/TestTimerChangingDueTimeInCallbackCancelInCallback"_test = TestTimerChangingDueTimeInCallbackCancelInCallback;
        "TimerTests/CancelWithoutStart"_test = CancelWithoutStart;
    };
    }
}
