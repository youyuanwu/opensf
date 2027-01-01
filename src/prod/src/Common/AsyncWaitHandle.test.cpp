// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AsyncWaitHandle.h"
#include "Common/AsyncOperation.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    Common::StringLiteral const TraceType("AsyncWaitHandleTest");
    namespace AsyncWaitHandleTest
    {

    static void TestManualResetEvent()
    {
        AsyncManualResetEvent manualResetEvent;

        AutoResetEvent resultEvent(false);
        manualResetEvent.BeginWaitOne(
            TimeSpan::MaxValue,
            [&manualResetEvent, &resultEvent] (AsyncOperationSPtr const & op)
            {
                ErrorCode result = manualResetEvent.EndWaitOne(op);
                expect(result.IsSuccess()) << fatal;
                resultEvent.Set();
            },
            AsyncOperationSPtr());

        manualResetEvent.Set();

        expect(resultEvent.WaitOne(TimeSpan::FromSeconds(60))) << fatal;

        expect(manualResetEvent.IsSet()) << fatal;

        expect(manualResetEvent.Reset().IsSuccess()) << fatal;

        expect(!(manualResetEvent.IsSet())) << fatal;
    }

    static void TestAutoResetEvent()
    {
        auto autoResetEvent = std::make_shared<AsyncAutoResetEvent>();

        AutoResetEvent resultEvent(false);
        autoResetEvent->BeginWaitOne(
            TimeSpan::MaxValue,
            [autoResetEvent, &resultEvent] (AsyncOperationSPtr const & op)
            {
                ErrorCode result = autoResetEvent->EndWaitOne(op);
                expect(result.IsSuccess()) << fatal;
                resultEvent.Set();
            },
            AsyncOperationSPtr());

        autoResetEvent->Set();

        expect(resultEvent.WaitOne(TimeSpan::FromSeconds(60))) << fatal;

        expect(!(autoResetEvent->IsSet())) << fatal;
    }

    static void AsyncWaitHandleSyncTest()
    {
        AsyncWaitHandle<true> waitHandle;

        expect(waitHandle.Set().IsSuccess()) << fatal;

        expect(waitHandle.IsSet()) << fatal;

        expect(waitHandle.WaitOne()) << fatal;

        expect(waitHandle.Reset().IsSuccess()) << fatal;

        expect(!(waitHandle.IsSet())) << fatal;

        ErrorCode waitResult = waitHandle.Wait(TimeSpan::FromSeconds(1));
        expect(waitResult.ReadValue() == ErrorCodeValue::Timeout) << fatal;
    }

    static void AsyncWaitHandleBasicAsyncTest()
    {
        AsyncWaitHandle<true> asyncWaitHandle;

        AutoResetEvent resultEvent(false);
        asyncWaitHandle.BeginWaitOne(
            TimeSpan::MaxValue,
            [&asyncWaitHandle, &resultEvent] (AsyncOperationSPtr const & op)
            {
                ErrorCode result = asyncWaitHandle.EndWaitOne(op);
                expect(result.IsSuccess()) << fatal;
                resultEvent.Set();
            },
            AsyncOperationSPtr());

        asyncWaitHandle.Set();

        expect(resultEvent.WaitOne(TimeSpan::FromSeconds(60))) << fatal;
    }

    static void AsyncWaitHandleAsyncTimeoutTest()
    {
        AsyncWaitHandle<true> asyncWaitHandle;

        AutoResetEvent resultEvent(false);
        asyncWaitHandle.BeginWaitOne(
            TimeSpan::FromSeconds(1),
            [&asyncWaitHandle, &resultEvent] (AsyncOperationSPtr const & op)
            {
                ErrorCode result = asyncWaitHandle.EndWaitOne(op);
                expect(result.ReadValue() == ErrorCodeValue::Timeout) << fatal;
                resultEvent.Set();
            },
            AsyncOperationSPtr());

        expect(resultEvent.WaitOne(TimeSpan::FromSeconds(60))) << fatal;
    }

    template <bool ManualReset> void AsyncWaitHandleDestructInCallback()
    {
        auto wh = std::make_shared<AsyncWaitHandle<ManualReset>>();

        AutoResetEvent callbackCanStart(false);
        AutoResetEvent resultEvent(false);
        wh->BeginWaitOne(
            TimeSpan::MaxValue,
            [wh, &callbackCanStart, &resultEvent] (AsyncOperationSPtr const & op) mutable
            {
                Trace.WriteInfo(TraceType, "callback waiting for action");
                callbackCanStart.WaitOne(); 
                Trace.WriteInfo(TraceType, "callback starting action");
                ErrorCode result = wh->EndWaitOne(op);
                expect(result.IsSuccess()) << fatal;
                wh.reset();
                resultEvent.Set();
                Trace.WriteInfo(TraceType, "leaving callback");
            },
            AsyncOperationSPtr());

        //make wh destruct in callback
        wh->Set();
        wh.reset();
        callbackCanStart.Set();

        expect(resultEvent.WaitOne(TimeSpan::FromSeconds(60))) << fatal;
 
    }

    static void ManualResetAsyncWaitHandleDestructInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AsyncWaitHandleDestructInCallback<true>();
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void AutoResetAsyncWaitHandleDestructInCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AsyncWaitHandleDestructInCallback<false>();
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    template <bool ManualReset> void AsyncWaitHandleDestructRaceCallback()
    {
        auto wh = std::make_shared<AsyncWaitHandle<ManualReset>>();

        AutoResetEvent callbackCanStart(false);
        AutoResetEvent resultEvent(false);
        wh->BeginWaitOne(
            TimeSpan::MaxValue,
            [&resultEvent, &callbackCanStart] (AsyncOperationSPtr const & op) mutable
            {
                Trace.WriteInfo(TraceType, "callback waiting for action");
                callbackCanStart.WaitOne(); 
                Trace.WriteInfo(TraceType, "callback starting action");
                ErrorCode result = op->End(op);
                expect(result.IsSuccess()) << fatal;
                resultEvent.Set();
                Trace.WriteInfo(TraceType, "leaving callback");
            },
            AsyncOperationSPtr());

        //make wh destruction and callback race
        wh->Set();
        wh.reset();
        callbackCanStart.Set();

        expect(resultEvent.WaitOne(TimeSpan::FromSeconds(60))) << fatal;
    }

    static void ManualResetAsyncWaitHandleDestructRaceCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AsyncWaitHandleDestructRaceCallback<true>();
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void AutoResetAsyncWaitHandleDestructRaceCallback()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AsyncWaitHandleDestructRaceCallback<false>();
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    template <bool ManualReset> void AsyncWaitHandleSetBeforeWait()
    {
        AsyncWaitHandle<ManualReset> asyncWaitHandle(true);

        AutoResetEvent resultEvent(false);
        asyncWaitHandle.BeginWaitOne(
            TimeSpan::MaxValue,
            [&asyncWaitHandle, &resultEvent] (AsyncOperationSPtr const & op)
            {
                ErrorCode result = asyncWaitHandle.EndWaitOne(op);
                expect(result.IsSuccess()) << fatal;
                resultEvent.Set();
            },
            AsyncOperationSPtr());

        expect(resultEvent.WaitOne(TimeSpan::FromSeconds(60))) << fatal;
    }

    static void ManualResetAsyncWaitHandleSetBeforeWait()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AsyncWaitHandleSetBeforeWait<true>();
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void AutoResetAsyncWaitHandleSetBeforeWait()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AsyncWaitHandleSetBeforeWait<false>();
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    template<bool ManualReset>
    static auto StartWait(AsyncWaitHandle<ManualReset> & event, TimeSpan timeout = TimeSpan::MaxValue)
    {
        auto result = std::make_shared<std::promise<ErrorCodeValue::Enum>>();
        auto operation = event.BeginWaitOne(timeout, [result](AsyncOperationSPtr const & op) {
            result->set_value(AsyncOperation::End(op).ReadValue());
        }, nullptr);
        return std::pair{operation, result->get_future()};
    }

    static void ExpectResult(std::future<ErrorCodeValue::Enum> & result, ErrorCodeValue::Enum expected)
    {
        expect(result.wait_for(std::chrono::seconds(5)) == std::future_status::ready) << fatal;
        expect(result.get() == expected) << fatal;
    }

    static void ManualResetReleasesAllWaiters()
    {
        AsyncManualResetEvent event;
        auto [first, firstResult] = StartWait(event);
        auto [second, secondResult] = StartWait(event);
        expect(event.Set().IsSuccess()) << fatal;
        ExpectResult(firstResult, ErrorCodeValue::Success);
        ExpectResult(secondResult, ErrorCodeValue::Success);
        expect(event.IsSet() && event.Reset().IsSuccess()) << fatal;

        auto [next, nextResult] = StartWait(event, TimeSpan::FromMilliseconds(25));
        ExpectResult(nextResult, ErrorCodeValue::Timeout);
    }

    static void WaitAfterResetIgnoresEarlierSignal()
    {
        AsyncManualResetEvent event(true);
        auto [first, firstResult] = StartWait(event);
        expect(event.Reset().IsSuccess()) << fatal;
        auto [next, nextResult] = StartWait(event, TimeSpan::FromMilliseconds(50));
        ExpectResult(nextResult, ErrorCodeValue::Timeout);
        expect(event.Set().IsSuccess()) << fatal;
        ExpectResult(firstResult, ErrorCodeValue::Success);
    }

    static void WaitFollowsSwappedHandle()
    {
        AsyncManualResetEvent first, second(true);
        first.swap(second);
        expect(first.IsSet() && !second.IsSet()) << fatal;
        auto [signaled, signaledResult] = StartWait(first, TimeSpan::FromSeconds(2));
        auto [unsignaled, unsignaledResult] = StartWait(second, TimeSpan::FromMilliseconds(50));
        ExpectResult(signaledResult, ErrorCodeValue::Success);
        ExpectResult(unsignaledResult, ErrorCodeValue::Timeout);
    }

    static void AutoResetSurvivesCancellationAndRearm()
    {
        AsyncAutoResetEvent event;
        auto [canceled, canceledResult] = StartWait(event);
        canceled->Cancel();
        ExpectResult(canceledResult, ErrorCodeValue::OperationCanceled);

        auto [removed, removedResult] = StartWait(event);
        auto [first, firstResult] = StartWait(event);
        auto [second, secondResult] = StartWait(event);
        removed->Cancel();
        ExpectResult(removedResult, ErrorCodeValue::OperationCanceled);
        expect(event.Set().IsSuccess()) << fatal;
        ExpectResult(firstResult, ErrorCodeValue::Success);
        expect(secondResult.wait_for(std::chrono::milliseconds(25)) == std::future_status::timeout) << fatal;
        expect(!event.IsSet() && event.Set().IsSuccess()) << fatal;
        ExpectResult(secondResult, ErrorCodeValue::Success);
    }

    static void CloseCompletesPendingWaiters()
    {
        auto event = std::make_unique<AsyncAutoResetEvent>();
        auto [first, firstResult] = StartWait(*event);
        auto [second, secondResult] = StartWait(*event);
        event.reset();
        ExpectResult(firstResult, ErrorCodeValue::Success);
        ExpectResult(secondResult, ErrorCodeValue::Success);
    }

    static const boost::ut::suite<"AsyncWaitHandleTest"> tests = []
    {
        using boost::ut::operator""_test;
        "AsyncWaitHandleTest/TestManualResetEvent"_test = TestManualResetEvent;
        "AsyncWaitHandleTest/TestAutoResetEvent"_test = TestAutoResetEvent;
        "AsyncWaitHandleTest/AsyncWaitHandleSyncTest"_test = AsyncWaitHandleSyncTest;
        "AsyncWaitHandleTest/AsyncWaitHandleBasicAsyncTest"_test = AsyncWaitHandleBasicAsyncTest;
        "AsyncWaitHandleTest/AsyncWaitHandleAsyncTimeoutTest"_test = AsyncWaitHandleAsyncTimeoutTest;
        "AsyncWaitHandleTest/ManualResetAsyncWaitHandleDestructInCallback"_test = ManualResetAsyncWaitHandleDestructInCallback;
        "AsyncWaitHandleTest/AutoResetAsyncWaitHandleDestructInCallback"_test = AutoResetAsyncWaitHandleDestructInCallback;
        "AsyncWaitHandleTest/ManualResetAsyncWaitHandleDestructRaceCallback"_test = ManualResetAsyncWaitHandleDestructRaceCallback;
        "AsyncWaitHandleTest/AutoResetAsyncWaitHandleDestructRaceCallback"_test = AutoResetAsyncWaitHandleDestructRaceCallback;
        "AsyncWaitHandleTest/ManualResetAsyncWaitHandleSetBeforeWait"_test = ManualResetAsyncWaitHandleSetBeforeWait;
        "AsyncWaitHandleTest/AutoResetAsyncWaitHandleSetBeforeWait"_test = AutoResetAsyncWaitHandleSetBeforeWait;
        "AsyncWaitHandleTest/ManualResetReleasesAllWaiters"_test = ManualResetReleasesAllWaiters;
        "AsyncWaitHandleTest/WaitAfterResetIgnoresEarlierSignal"_test = WaitAfterResetIgnoresEarlierSignal;
        "AsyncWaitHandleTest/WaitFollowsSwappedHandle"_test = WaitFollowsSwappedHandle;
        "AsyncWaitHandleTest/AutoResetSurvivesCancellationAndRearm"_test = AutoResetSurvivesCancellationAndRearm;
        "AsyncWaitHandleTest/CloseCompletesPendingWaiters"_test = CloseCompletesPendingWaiters;
    };
    }
} // end namespace Common
