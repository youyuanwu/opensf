// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/LruCacheWaiterList.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/Atomics.h"
#include "Common/Config.h"
#include "Common/DateTime.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Random.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

    StringLiteral const TraceComponent("LruCacheWaiterListTest");

    class LruCacheWaiterListTest
    {
    protected:
        typedef std::shared_ptr<int> EntrySPtr;
        typedef LruCacheWaiterAsyncOperation<int> WaiterType;
        typedef std::shared_ptr<WaiterType> WaiterSPtr;
        typedef LruCacheWaiterList<int> WaiterList;

        static const int TestWaiterCount = 32;
        static const int SmallTimeoutInMilliseconds = 1000;
        static const int LargeTimeoutInMilliseconds = 10 * 1000;
        static const int TimeoutFactor = 3;

        LruCacheWaiterListTest() { expect(TestcaseSetup()) << fatal; }
        bool TestcaseSetup();

        typedef std::function<void(WaiterList &, int)> TestCaseHelperAction;
        void TestCaseHelper(std::wstring const & testcase, TestCaseHelperAction const &);

        static void AddWaiters(WaiterList &, int waiterCount, ManualResetEvent &, atomic_long &, std::vector<WaiterSPtr> &, TimeSpan const timeout);
        static void AddAndCompleteWaiters(WaiterList &, int waiterCount);
        static void AddAndFailWaiters(WaiterList &, int waiterCount);
        static void AddAndTimeoutWaiters(WaiterList &, int waiterCount);
        static void AddMixedWaiters(WaiterList &, int waiterCount);
        static TimeSpan GetRandomTimeout(Random &, std::wstring const & traceTag);
        static void VerifyWaiterUseCounts(std::vector<WaiterSPtr> &);
    };

    bool LruCacheWaiterListTest::TestcaseSetup()
    {
        Config cfg;
        return true;
    }

    void LruCacheWaiterListTest::AddWaiters(
        WaiterList & list, 
        int waiterCount,
        ManualResetEvent & waiterEvent,
        atomic_long & pendingWaiters,
        std::vector<WaiterSPtr> & waiters,
        TimeSpan const timeout)
    {
        Random rand(static_cast<int>(DateTime::Now().Ticks));

        waiterEvent.Reset();

        AsyncOperationSPtr root;

        for (auto ix=0; ix<waiterCount; ++ix)
        {
            auto waiterTimeout = timeout;

            if (waiterTimeout == TimeSpan::Zero)
            {
                waiterTimeout = GetRandomTimeout(rand, wformatString("waiter_timeout_{0}", ix));
            }

            auto waiter = list.AddWaiter(
                waiterTimeout,
                [&](AsyncOperationSPtr const&) 
                { 
                    if (--pendingWaiters == 0) 
                    { 
                        waiterEvent.Set(); 
                    } 
                },
                root);
            waiters.push_back(std::move(waiter));
        }

        expect(list.GetSize() == waiters.size()) << Common::formatString("waiters = {0}", list.GetSize()) << fatal;

        // Waiters should not be completing until they are started with StartOutsideLock()

        bool success = waiterEvent.WaitOne(TimeSpan::FromMilliseconds(SmallTimeoutInMilliseconds));
        expect(!success) << Common::formatString("waiterEvent = {0}", success) << fatal;
        expect(pendingWaiters.load() == waiters.size()) << Common::formatString("pending = {0}", pendingWaiters.load()) << fatal;

        for (auto it=waiters.begin(); it!=waiters.end(); ++it)
        {
            (*it)->StartOutsideLock(*it);
        }

        bool isFirstWaiter;
        EntrySPtr entry;

        auto error = WaiterType::End(waiters.front(), isFirstWaiter, entry);

        expect(error.IsSuccess()) << Common::formatString("error = {0}", error) << fatal;
        expect(isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
        expect(!entry) << Common::formatString("entry = {0}", entry.get()) << fatal;

        // Only the first waiter will complete immediately when started.
        // All subsequent waiters will either timeout or wait for external
        // completion by the first waiter.
        //
        if (waiterCount == 1)
        {
            success = waiterEvent.WaitOne(TimeSpan::FromMilliseconds(SmallTimeoutInMilliseconds));
            expect(success) << Common::formatString("waiterEvent = {0}", success) << fatal;
        }
        else
        {
            success = waiterEvent.WaitOne(TimeSpan::FromMilliseconds(SmallTimeoutInMilliseconds));
            expect(!success) << Common::formatString("waiterEvent = {0}", success) << fatal;
        }

        expect(pendingWaiters.load() == waiters.size() - 1) << Common::formatString("pending = {0}", pendingWaiters.load()) << fatal;
    }

    void LruCacheWaiterListTest::AddAndCompleteWaiters(/* [in] */ WaiterList & list, int waiterCount)
    {
        ManualResetEvent waiterEvent(false);
        atomic_long pendingWaiters(waiterCount);
        std::vector<WaiterSPtr> waiters;

        AddWaiters(list, waiterCount, waiterEvent, pendingWaiters, waiters, TimeSpan::MaxValue);

        // First waiter completes successfully
        //
        auto expectedValue = Random(static_cast<int>(DateTime::Now().Ticks)).Next();

        list.CompleteWaiters(std::make_shared<int>(expectedValue));
        expect(list.GetSize() == 0) << Common::formatString("waiters = {0}", list.GetSize()) << fatal;

        bool success = waiterEvent.WaitOne(TimeSpan::FromMilliseconds(LargeTimeoutInMilliseconds));
        expect(success) << Common::formatString("waiterEvent = {0}", success) << fatal;
        expect(pendingWaiters.load() == 0) << Common::formatString("pending = {0}", pendingWaiters.load()) << fatal;

        for (auto it=(waiters.begin() + 1); it!=waiters.end(); ++it)
        {
            bool isFirstWaiter;
            EntrySPtr entry;

            auto error = WaiterType::End(*it, isFirstWaiter, entry);

            expect(error.IsSuccess()) << Common::formatString("error = {0}", error) << fatal;
            expect(!isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
            expect(entry) << Common::formatString("entry = {0}", entry.get()) << fatal;
            expect(*entry == expectedValue) << Common::formatString("entry = {0}", *entry) << fatal;
        }

        VerifyWaiterUseCounts(waiters);
    }

    void LruCacheWaiterListTest::AddAndFailWaiters(/* [in] */ WaiterList & list, int waiterCount)
    {
        ManualResetEvent waiterEvent(false);
        atomic_long pendingWaiters(waiterCount);
        std::vector<WaiterSPtr> waiters;

        AddWaiters(list, waiterCount, waiterEvent, pendingWaiters, waiters, TimeSpan::MaxValue);

        // First waiter completes with an error
        //
        ErrorCode expectedError(ErrorCodeValue::OperationCanceled);

        list.CompleteWaiters(expectedError);
        expect(list.GetSize() == 0) << Common::formatString("waiters = {0}", list.GetSize()) << fatal;

        bool success = waiterEvent.WaitOne(TimeSpan::FromMilliseconds(LargeTimeoutInMilliseconds));
        expect(success) << Common::formatString("waiterEvent = {0}", success) << fatal;
        expect(pendingWaiters.load() == 0) << Common::formatString("pending = {0}", pendingWaiters.load()) << fatal;

        for (auto it=(waiters.begin() + 1); it!=waiters.end(); ++it)
        {
            bool isFirstWaiter;
            EntrySPtr entry;

            auto error = WaiterType::End(*it, isFirstWaiter, entry);

            expect(error.IsError(expectedError.ReadValue())) << Common::formatString("error = {0}", error) << fatal;
            expect(!isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
            expect(!entry) << Common::formatString("entry = {0}", entry.get()) << fatal;
        }

        VerifyWaiterUseCounts(waiters);
    }
    void LruCacheWaiterListTest::AddAndTimeoutWaiters(/* [in] */ WaiterList & list, int waiterCount)
    {
        ManualResetEvent waiterEvent(false);
        atomic_long pendingWaiters(waiterCount);
        std::vector<WaiterSPtr> waiters;

        AddWaiters(list, waiterCount, waiterEvent, pendingWaiters, waiters, 
            TimeSpan::FromMilliseconds(SmallTimeoutInMilliseconds * TimeoutFactor ));

        ErrorCode expectedError(ErrorCodeValue::Timeout);

        // First waiter does not complete, waiters will eventually timeout
        //
        bool success = waiterEvent.WaitOne(TimeSpan::FromMilliseconds(LargeTimeoutInMilliseconds));
        expect(success) << Common::formatString("waiterEvent = {0}", success) << fatal;
        expect(pendingWaiters.load() == 0) << Common::formatString("pending = {0}", pendingWaiters.load()) << fatal;

        for (auto it=(waiters.begin() + 1); it!=waiters.end(); ++it)
        {
            bool isFirstWaiter;
            EntrySPtr entry;

            auto error = WaiterType::End(*it, isFirstWaiter, entry);

            expect(error.IsError(expectedError.ReadValue())) << Common::formatString("error = {0}", error) << fatal;
            expect(!isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
            expect(!entry) << Common::formatString("entry = {0}", entry.get()) << fatal;
        }

        // When the first waiter finally completes, it must still remove
        // itself from the list.
        //
        list.CompleteWaiters(ErrorCodeValue::Timeout);
        expect(list.GetSize() == 0) << Common::formatString("waiters = {0}", list.GetSize()) << fatal;

        VerifyWaiterUseCounts(waiters);
    }

    void LruCacheWaiterListTest::AddMixedWaiters(/* [in] */ WaiterList & list, int waiterCount)
    {
        ManualResetEvent waiterEvent(false);
        atomic_long pendingWaiters(waiterCount);
        std::vector<WaiterSPtr> waiters;

        // Generate random timeouts
        AddWaiters(list, waiterCount, waiterEvent, pendingWaiters, waiters, TimeSpan::Zero);

        // Delay a random amount of time before first waiter completes.
        //
        auto rand = Random(static_cast<int>(DateTime::Now().Ticks));

        auto expectedValue = rand.Next();

        auto delay = GetRandomTimeout(rand, L"first_waiter_delay").TotalMilliseconds();

        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(delay)));

        list.CompleteWaiters(std::make_shared<int>(expectedValue));
        expect(list.GetSize() == 0) << Common::formatString("waiters = {0}", list.GetSize()) << fatal;

        // Expect random number of successful completions and timeouts
        //
        bool success = waiterEvent.WaitOne(TimeSpan::FromMilliseconds(LargeTimeoutInMilliseconds));
        expect(success) << Common::formatString("waiterEvent = {0}", success) << fatal;
        expect(pendingWaiters.load() == 0) << Common::formatString("pending = {0}", pendingWaiters.load()) << fatal;

        int successCount = 0;
        int timeoutCount = 0;

        for (auto it=(waiters.begin() + 1); it!=waiters.end(); ++it)
        {
            bool isFirstWaiter;
            EntrySPtr entry;

            auto error = WaiterType::End(*it, isFirstWaiter, entry);

            // Waiters must either timeout or complete successfully.
            //
            if (error.IsSuccess())
            {
                expect(!isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
                expect(entry) << Common::formatString("entry = {0}", entry.get()) << fatal;
                expect(*entry == expectedValue) << Common::formatString("entry = {0}", *entry) << fatal;

                ++successCount;
            }
            else
            {
                expect(error.IsError(ErrorCodeValue::Timeout)) << Common::formatString("error = {0}", error) << fatal;
                expect(!isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
                expect(!entry) << Common::formatString("entry = {0}", entry.get()) << fatal;

                ++timeoutCount;
            }
        }

        expect(successCount + timeoutCount + 1 == waiterCount) << Common::formatString("success = {0} timeout = {1}", successCount, timeoutCount) << fatal;

        VerifyWaiterUseCounts(waiters);

        Trace.WriteInfo(
            TraceComponent, 
            "Counts: delay = {0}ms, success = {1} timeout = {2}",
            delay,
            successCount,
            timeoutCount);
    }

    TimeSpan LruCacheWaiterListTest::GetRandomTimeout(Random & rand, std::wstring const & traceTag)
    {
        auto min = SmallTimeoutInMilliseconds * TimeoutFactor;
        auto max = min * 2;

        auto timeout = TimeSpan::FromMilliseconds(rand.Next(min, max));

        Trace.WriteInfo(
            TraceComponent, 
            "GetRandomTimeout({0}) = {1}",
            traceTag,
            timeout);

        return timeout;
    }

    void LruCacheWaiterListTest::VerifyWaiterUseCounts(std::vector<WaiterSPtr> & waiters)
    {
        int maxRetries = 10;
        int ix = 0;
        for (auto const & waiter : waiters)
        {
            auto useCount = waiter.use_count();
            for (auto retry=0; retry<maxRetries && useCount != 1; ++retry)
            {
                Trace.WriteInfo(
                    TraceComponent, 
                    "waiter {0}/{1} use_count retry {2}/{3}: {4} != 1", 
                    ix, 
                    waiters.size(), 
                    retry,
                    maxRetries,
                    useCount);

                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                useCount = waiter.use_count();
            }

            expect(useCount == 1) << Common::formatString("waiter {0}/{1} use_count: {2} != 1 ({3})", ix, waiters.size(), useCount, waiter.use_count()) << fatal;

            ++ix;
        }
    }

    void LruCacheWaiterListTest::TestCaseHelper(
        std::wstring const & testcase,
        TestCaseHelperAction const & action)
    {
        WaiterList list;

        for (auto ix = 1; ix <= TestWaiterCount; ix *= 2)
        {
            Trace.WriteInfo(
                TraceComponent,
                "Testcase: {0} with {1} waiter(s)",
                testcase,
                ix);

            action(list, ix);
        }
    }

    namespace LruCacheWaiterListTestSuite
    {
    struct Cases : LruCacheWaiterListTest
    {
        void CompleteWaitersTest();
        void FailWaitersTest();
        void TimeoutWaitersTest();
        void MixedWaitersTest();
        void CreateCompletedTest();
        void CreateFailedTest();
    };

        // Test completion of pending waiters on success
        //
        void Cases::CompleteWaitersTest()
    {
        Trace.WriteInfo(
            TraceComponent,
            "CompleteWaitersTest");

        TestCaseHelper(L"CompleteWaitersTest", AddAndCompleteWaiters);
    }

    // Test completion of pending waiters on failure
    //
    void Cases::FailWaitersTest()
    {
        Trace.WriteInfo(
            TraceComponent,
            "FailWaitersTest");

        TestCaseHelper(L"FailWaitersTest", AddAndFailWaiters);
    }

    // Test timeout of pending waiters
    //
    void Cases::TimeoutWaitersTest()
    {
        Trace.WriteInfo(
            TraceComponent,
            "TimeoutWaitersTest");

        TestCaseHelper(L"TimeoutWaitersTest", AddAndTimeoutWaiters);
    }

    // Test successful completion of pending waiters with some waiters already timed out.
    //
    void Cases::MixedWaitersTest()
    {
        Trace.WriteInfo(
            TraceComponent,
            "MixedWaitersTest");

        TestCaseHelper(L"MixedWaitersTest", AddMixedWaiters);
    }

    void Cases::CreateCompletedTest()
    {
        auto expected = std::make_shared<int>(42);

        auto operation = WaiterType::Create(
            expected,
            [](AsyncOperationSPtr const&) {},
            AsyncOperationSPtr());

        operation->StartOutsideLock(operation);

        bool isFirstWaiter;
        EntrySPtr entry;

        auto error = WaiterType::End(operation, isFirstWaiter, entry);

        expect(error.IsSuccess()) << Common::formatString("error = {0}", error) << fatal;
        expect(!isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
        expect(entry) << Common::formatString("entry = {0}", entry.get()) << fatal;
        expect(*entry == *expected) << Common::formatString("value = {0}", *entry) << fatal;
    }

    void Cases::CreateFailedTest()
    {
        auto expected = ErrorCodeValue::OperationFailed;

        auto operation = WaiterType::Create(
            expected,
            [](AsyncOperationSPtr const&) {},
            AsyncOperationSPtr());

        operation->StartOutsideLock(operation);

        bool isFirstWaiter;
        EntrySPtr entry;

        auto error = WaiterType::End(operation, isFirstWaiter, entry);

        expect(error.IsError(expected)) << Common::formatString("error = {0}", error) << fatal;
        expect(!isFirstWaiter) << Common::formatString("isFirstWaiter = {0}", isFirstWaiter) << fatal;
        expect(!entry) << Common::formatString("entry = {0}", entry.get()) << fatal;
    }

    static const boost::ut::suite<"LruCacheWaiterListTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "LruCacheWaiterListTestSuite/CompleteWaitersTest"_test = [] { Cases().CompleteWaitersTest(); };
        "LruCacheWaiterListTestSuite/FailWaitersTest"_test = [] { Cases().FailWaitersTest(); };
        "LruCacheWaiterListTestSuite/TimeoutWaitersTest"_test = [] { Cases().TimeoutWaitersTest(); };
        "LruCacheWaiterListTestSuite/MixedWaitersTest"_test = [] { Cases().MixedWaitersTest(); };
        "LruCacheWaiterListTestSuite/CreateCompletedTest"_test = [] { Cases().CreateCompletedTest(); };
        "LruCacheWaiterListTestSuite/CreateFailedTest"_test = [] { Cases().CreateFailedTest(); };
    };
    }
}
