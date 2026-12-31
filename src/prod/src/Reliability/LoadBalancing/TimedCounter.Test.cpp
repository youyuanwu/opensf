// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include "Common/DateTime.h"
#include "Common/StopwatchTime.h"
#include "Common/macro.h"
#include "TimedCounter.h"
#include "IntervalCounter.h"

import std;
import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

namespace PlacementAndLoadBalancingUnitTest
{
    using namespace Common;
    using namespace Reliability::LoadBalancingComponent;

    class TestTimedCounter
    {
    protected:
        TestTimedCounter() { expect(TestSetup()) << fatal; }
        bool TestSetup();

        void Record(TimedCounter & counter, std::size_t count, std::wstring const & time)
        {
            counter.Record(count, GetTime(time));
        }

        std::size_t GetCount(TimedCounter & counter, std::wstring const & time)
        {
            counter.Refresh(GetTime(time));
            return counter.GetCount();
        }

        StopwatchTime GetTime(std::wstring const & time)
        {
            DateTime now;
            DateTime::TryParse(GetTimeString(time), now);

            if (!hasStartDateTime_)
            {
                hasStartDateTime_ = true;
                startDateTime_ = now;
            }

            return StartStopwatchTime + (now - startDateTime_);
        }

        std::wstring GetTimeString(std::wstring const & time) const
        {
            return L"2012/04/10-" + time + L".000";
        }

        static const StopwatchTime StartStopwatchTime;
        StopwatchTime testTime_;
        bool hasStartDateTime_;
        DateTime startDateTime_;
    };

    // fix the starting time to simplify the test cases
    StopwatchTime const TestTimedCounter::StartStopwatchTime(1000200000000LL);


    namespace TestTimedCounterSuite
    {
    struct Cases : TestTimedCounter
    {
        void AFewWindowsTest();
        void ManyWindowsTest();
        void OneWindowTest();
        void MergeTest();
        void SmallStartTimeTest();
        void IntervalCounterBasicTest();
        void IntervalCounterSameRecordTimeTest();
        void IntervalCounterMoveAndCopyTest();
        void IntervalCounterExtensiveTest();
    };

    void Cases::AFewWindowsTest()
    {
        TimedCounter counter(TimeSpan::FromMinutes(1), 10);

        Record(counter, 10, L"10:25:00");
        expect(10u == GetCount(counter, L"10:25:00")) << fatal;
        expect(10u == GetCount(counter, L"10:25:10")) << fatal;
        expect(0u == GetCount(counter, L"10:26:00")) << fatal;

        std::int64_t expectedCount = 0;
        for (std::size_t i = 0; i < 60; i += 5)
        {
            std::size_t toAdd = 1 + i / 5;
            Record(counter, toAdd, wformatString("11:25:{0:02}", i));
            expectedCount += toAdd;
        }
        expect(static_cast<std::size_t>(expectedCount) == GetCount(counter, L"11:25:59")) << fatal;
        
        for (std::size_t i = 0; i < 60; i += 5)
        {
            if (i % 10 == 0)
            {
                expectedCount -= (1 + i / 5) * 2 + 1;
            }
            std::size_t toAdd = 101 + i / 5;
            Record(counter, toAdd, wformatString("11:26:{0:02}", i));
            expectedCount += toAdd;
        }
        expect(static_cast<std::size_t>(expectedCount) == GetCount(counter, L"11:26:59")) << fatal;
    }

    void Cases::ManyWindowsTest()
    {
        TimedCounter counter(TimeSpan::FromMinutes(1), 120);

        std::int64_t expectedCount = 0;
        for (std::size_t i = 0; i < 60; i += 5)
        {
            std::size_t toAdd = 1 + i / 5;
            Record(counter, toAdd, wformatString("11:25:{0:02}", i));
            expectedCount += toAdd;
        }
        expect(static_cast<std::size_t>(expectedCount) == GetCount(counter, L"11:25:59")) << fatal;
        
        for (std::size_t i = 0; i < 60; i += 5)
        {
            expectedCount -= 1 + i / 5;

            std::size_t toAdd = 101 + i / 5;
            Record(counter, toAdd, wformatString("11:26:{0:02}", i));
            expectedCount += toAdd;

            expect(static_cast<std::size_t>(expectedCount) == GetCount(counter, wformatString("11:26:{0:02}", i + 1))) << fatal;
        }
        
        for (int i = 0; i < 60; i += 5)
        {
            expectedCount -= 101 + i / 5;
            expect(static_cast<std::size_t>(expectedCount) == GetCount(counter, wformatString("11:27:{0:02}", i + 4))) << fatal;
        }
        expect(0u == GetCount(counter, L"11:28:00")) << fatal;
    }

    void Cases::OneWindowTest()
    {
        TimedCounter counter(TimeSpan::FromMinutes(1), 1);

        std::int64_t expectedCount = 0;

        for (std::size_t i = 0; i < 60; i += 5)
        {
            std::size_t toAdd = 1 + i / 5;
            Record(counter, toAdd, wformatString("11:25:{0:02}", i));
            expectedCount += toAdd;
        }

        expect(static_cast<std::size_t>(expectedCount) == GetCount(counter, L"11:25:59")) << fatal;
        expect(0u == GetCount(counter, L"11:26:00")) << fatal;
    }

    void Cases::MergeTest()
    {
        TimedCounter counterA(TimeSpan::FromMinutes(1), 10);
        
        TimedCounter counterB(TimeSpan::FromMinutes(1), 10);
        Record(counterA, 10, L"10:25:00");
        Record(counterB, 20, L"10:25:30");

        counterA.Merge(counterB, GetTime(L"10:25:31"));
        expect(30u == GetCount(counterA, L"10:25:31")) << fatal;

        TimedCounter counterC(TimeSpan::FromMinutes(1), 10);
        Record(counterC, 30, L"10:25:40");
        Record(counterC, 40, L"10:25:45");

        counterA.Merge(counterC, GetTime(L"10:26:01"));
        expect(90u == GetCount(counterA, L"10:26:01")) << fatal;
    }

    void Cases::SmallStartTimeTest()
    {
        TimedCounter counter(TimeSpan::FromMinutes(60), 10);
        StopwatchTime start = StopwatchTime::Zero;
        counter.Record(11, start);

        counter.Refresh(start);
        expect(11u == counter.GetCount()) << fatal;
        counter.Refresh(start + TimeSpan::FromMinutes(30));
        expect(11u == counter.GetCount()) << fatal;
        counter.Refresh(start + TimeSpan::FromMinutes(59));
        expect(11u == counter.GetCount()) << fatal;
        counter.Refresh(start + TimeSpan::FromMinutes(61));
        expect(0u == counter.GetCount()) << fatal;
    }

    void Cases::IntervalCounterBasicTest()
    {
        IntervalCounter counter(TimeSpan::FromSeconds(10));

        counter.Record(3000u, GetTime(L"10:10:10"));
        counter.Record(1u, GetTime(L"10:10:19"));

        expect(3001u == counter.GetCount()) << fatal;
        expect(2u == counter.GetCountsSize()) << fatal;

        counter.Record(5u, GetTime(L"10:10:21"));

        expect(6u == counter.GetCount()) << fatal;
        expect(2u == counter.GetCountsSize()) << fatal;

        counter.Refresh(GetTime(L"10:10:30"));

        expect(1u == counter.GetCountsSize()) << fatal;
        expect(5u == counter.GetCount()) << fatal;

        counter.Refresh(GetTime(L"11:10:31"));

        expect(0u == counter.GetCountsSize()) << fatal;
        expect(0u == counter.GetCount()) << fatal;
    }

    void Cases::IntervalCounterSameRecordTimeTest()
    {
        IntervalCounter counter(TimeSpan::FromSeconds(1));

        for (std::size_t i = 1u; i <= 100u; i++)
        {
            counter.Record(i, GetTime(L"11:11:11"));
        }

        expect(1u == counter.GetCountsSize()) << fatal;
        expect(5050u == counter.GetCount()) << fatal;

        counter.Refresh(GetTime(L"11:11:12"));
        expect(0u == counter.GetCount()) << fatal;
    }

    void Cases::IntervalCounterMoveAndCopyTest()
    {
        IntervalCounter counter(TimeSpan::FromMinutes(1));

        counter.Record(1u, GetTime(L"10:10:10"));
        counter.Record(2u, GetTime(L"10:10:11"));
        counter.Record(3u, GetTime(L"10:10:12"));
        counter.Record(4u, GetTime(L"10:10:13"));
        counter.Record(5u, GetTime(L"10:10:14"));

        IntervalCounter copiedCounter(counter);
        IntervalCounter movedCounter(std::move(counter));

        expect(5u == copiedCounter.GetCountsSize()) << fatal;
        expect(15u == copiedCounter.GetCount()) << fatal;

        expect(5u == movedCounter.GetCountsSize()) << fatal;
        expect(15u == movedCounter.GetCount()) << fatal;

        counter.Refresh(GetTime(L"10:11:15"));
        expect(0u == counter.GetCountsSize()) << fatal;

        expect(5u == copiedCounter.GetCountsSize()) << fatal;
        expect(15u == copiedCounter.GetCount()) << fatal;

        expect(5u == movedCounter.GetCountsSize()) << fatal;
        expect(15u == movedCounter.GetCount()) << fatal;
    }

    void Cases::IntervalCounterExtensiveTest()
    {
        IntervalCounter counter(TimeSpan::FromMinutes(1));

        counter.Refresh(StopwatchTime::Zero);

        counter.Record(9999u, StopwatchTime::Zero);

        for (std::size_t i = 1u; i <= 100u; i++)
        {
            counter.Record(i, StopwatchTime::Zero + TimeSpan::FromSeconds(static_cast<double>(i)));
        }

        expect(60u == counter.GetCountsSize()) << fatal;
        expect(4230u == counter.GetCount()) << fatal;

        for (int i = 0; i < 100; i++)
        {
            counter.Record(0u, StopwatchTime::Zero + TimeSpan::FromSeconds(100));
        }

        expect(60u == counter.GetCountsSize()) << fatal;
        expect(4230u == counter.GetCount()) << fatal;

        counter.Refresh(StopwatchTime::Zero + TimeSpan::FromSeconds(101));

        expect(59u == counter.GetCountsSize()) << fatal;

        expect(4189u == counter.GetCount()) << fatal;

        counter.Reset();

        expect(0u == counter.GetCountsSize()) << fatal;

        counter.Record(5u, StopwatchTime::Zero + TimeSpan::FromMinutes(3.141592));
        counter.Record(10u, StopwatchTime::Zero + TimeSpan::FromMinutes(4.141591));

        expect(15u == counter.GetCount()) << fatal;

        counter.Refresh(StopwatchTime::Zero + TimeSpan::FromMinutes(4.15));

        expect(10u == counter.GetCount()) << fatal;

        counter.Refresh(StopwatchTime::Zero + TimeSpan::FromMinutes(5.16));

        expect(0u == counter.GetCount()) << fatal;

        counter.Record(1u, GetTime(L"10:59:59"));
        counter.Record(2u, GetTime(L"11:00:01"));

        expect(3u == counter.GetCount()) << fatal;

        counter.Refresh(StopwatchTime::MaxValue);

        expect(0u == counter.GetCountsSize()) << fatal;
    }

    static const boost::ut::suite<"TestTimedCounterSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestTimedCounterSuite/AFewWindowsTest"_test = [] { Cases().AFewWindowsTest(); };
        "TestTimedCounterSuite/ManyWindowsTest"_test = [] { Cases().ManyWindowsTest(); };
        "TestTimedCounterSuite/OneWindowTest"_test = [] { Cases().OneWindowTest(); };
        "TestTimedCounterSuite/MergeTest"_test = [] { Cases().MergeTest(); };
        "TestTimedCounterSuite/SmallStartTimeTest"_test = [] { Cases().SmallStartTimeTest(); };
        "TestTimedCounterSuite/IntervalCounterBasicTest"_test = [] { Cases().IntervalCounterBasicTest(); };
        "TestTimedCounterSuite/IntervalCounterSameRecordTimeTest"_test = [] { Cases().IntervalCounterSameRecordTimeTest(); };
        "TestTimedCounterSuite/IntervalCounterMoveAndCopyTest"_test = [] { Cases().IntervalCounterMoveAndCopyTest(); };
        "TestTimedCounterSuite/IntervalCounterExtensiveTest"_test = [] { Cases().IntervalCounterExtensiveTest(); };
    };
    }

    bool TestTimedCounter::TestSetup()
    {
        hasStartDateTime_ = false;
        return true;
    }

}
