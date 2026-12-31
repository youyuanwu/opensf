// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TimeSpan.h"
#include <cstdint>
#include <limits>
#include <string>

#include "Common/Random.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    class TestTimeSpan
    {
    };

    static std::int64_t  const Int64MaxValue = std::numeric_limits<std::int64_t>::max();
    static std::int64_t  const Int64MinValue = std::numeric_limits<std::int64_t>::min();

    static std::int64_t const TicksPerMillisecond = 10000;
    static std::int64_t const TicksPerSecond = TicksPerMillisecond * 1000;
    static std::int64_t const TicksPerMinute = TicksPerSecond * 60;

    static double const MaxMilliseconds = static_cast<double>(Int64MaxValue / TicksPerMillisecond);
    static double const MaxSeconds = static_cast<double>(Int64MaxValue / TicksPerSecond);
    static double const MaxMinutes = static_cast<double>(Int64MaxValue / TicksPerMinute);

    namespace TestTimeSpanSuite
    {
    struct Cases : TestTimeSpan
    {
        void CreateTimeSpanTest();
        void TotalPositiveMillisecondsTest();
        void AddTimeSpanTest();
        void SubtractTimeSpanTest();
        void TimeSpanOperatorsTest();
        void TimeSpanIsoStringTest();
    };

    void Cases::CreateTimeSpanTest()
    {
        //Testing int64.MaxValue
        std::int64_t const maxValue = std::numeric_limits<std::int64_t>::max();
        int seconds = 5;
        int milliseconds = 477;
        int minutes = 48;
        int hours = 2;
        int days = 10675199;

        TimeSpan timeSpan = TimeSpan::FromTicks(maxValue);
        expect(timeSpan.Seconds == seconds) << fatal;
        expect(timeSpan.Milliseconds == milliseconds) << fatal;
        expect(timeSpan.Minutes == minutes) << fatal;
        expect(timeSpan.Hours == hours) << fatal;
        expect(timeSpan.Days == days) << fatal;

        //Testing max values for milli, seconds and minutes

        timeSpan = TimeSpan::FromMilliseconds(MaxMilliseconds + 1);
        expect(timeSpan == TimeSpan::MaxValue) << fatal;

        timeSpan = TimeSpan::FromSeconds(MaxSeconds + 1);
        expect(timeSpan == TimeSpan::MaxValue) << fatal;

        timeSpan = TimeSpan::FromMinutes(MaxMinutes + 1);
        expect(timeSpan == TimeSpan::MaxValue) << fatal;

        //Testing negative timespan
        std::int64_t const negativeValue = -837453874837489;
        seconds = -27;
        milliseconds = -483;
        minutes = -36;
        hours = -6;
        days = -969;

        timeSpan = TimeSpan::FromTicks(negativeValue);
        expect(timeSpan.Seconds == seconds) << fatal;
        expect(timeSpan.Milliseconds == milliseconds) << fatal;
        expect(timeSpan.Minutes == minutes) << fatal;
        expect(timeSpan.Hours == hours) << fatal;
        expect(timeSpan.Days == days) << fatal;

        //Testing TimeSpan::Zero
        timeSpan = TimeSpan::FromSeconds(0);
        expect(timeSpan == TimeSpan::Zero) << fatal;
    }

    void Cases::TotalPositiveMillisecondsTest()
    {
        double seconds = -10;
        double milliseconds = static_cast<double>(Int64MinValue);

        TimeSpan timeSpan1 = TimeSpan::FromSeconds(seconds);
        TimeSpan timeSpan2 = TimeSpan::FromMilliseconds(milliseconds);

        expect(timeSpan1.TotalPositiveMilliseconds() == 0) << fatal;
        expect(timeSpan2.TotalPositiveMilliseconds() == 0) << fatal;
    }

    void Cases::AddTimeSpanTest()
    {
        Random random = Random();
        //Testing unsafe add. 
        double seconds1 = static_cast<double>(random.Next());
        double seconds2 = static_cast<double>(random.Next());

        TimeSpan timeSpan1 = TimeSpan::FromSeconds(seconds1);
        TimeSpan timeSpan2 = TimeSpan::FromSeconds(seconds2);

        TimeSpan result = timeSpan1 + timeSpan2;
        expect(result.TotalSeconds() == ((seconds1 * TicksPerSecond + seconds2 * TicksPerSecond)/TicksPerSecond)) << fatal;

        //Testing safe add
        timeSpan1 = TimeSpan::MaxValue;
        timeSpan2 = TimeSpan::FromSeconds(seconds2);

        result = timeSpan1.AddWithMaxAndMinValueCheck(timeSpan2);
        expect(result == TimeSpan::MaxValue) << fatal;
    }

    void Cases::SubtractTimeSpanTest()
    {
        Random random = Random();
        //Testing unsafe subtract. 
        double seconds1 = static_cast<double>(random.Next());
        double seconds2 = static_cast<double>(random.Next());

        TimeSpan timeSpan1 = TimeSpan::FromSeconds(seconds1);
        TimeSpan timeSpan2 = TimeSpan::FromSeconds(seconds2);

        TimeSpan result = timeSpan1 - timeSpan2;
        expect(result.TotalSeconds() == ((seconds1 * TicksPerSecond - seconds2 * TicksPerSecond)/TicksPerSecond)) << fatal;

        //Testing safe subtract
        timeSpan1 = TimeSpan::MinValue;
        timeSpan2 = TimeSpan::FromSeconds(seconds2);

        result = timeSpan1.SubtractWithMaxAndMinValueCheck(timeSpan2);
        expect(result == TimeSpan::MinValue) << fatal;

        timeSpan1 = TimeSpan::MinValue;
        timeSpan2 = TimeSpan::MaxValue;
        result = timeSpan1.SubtractWithMaxAndMinValueCheck(timeSpan2);
        expect(result == TimeSpan::MinValue) << fatal;
    }

    void Cases::TimeSpanOperatorsTest()
    {
        TimeSpan timeSpan1 = TimeSpan::FromMinutes(100);
        TimeSpan timeSpan2 = TimeSpan::FromMinutes(200);
        TimeSpan timeSpan3 = TimeSpan::FromMinutes(200);
        TimeSpan timeSpan4 = TimeSpan::FromMinutes(400);

        expect(timeSpan1 < timeSpan2) << fatal;
        expect(timeSpan1 != timeSpan2) << fatal;
        expect(timeSpan3 == timeSpan2) << fatal;
        expect(timeSpan4 > timeSpan2) << fatal;
        expect(timeSpan3 <= timeSpan2) << fatal;
        expect(timeSpan4 >= timeSpan1) << fatal;
    }

    void Cases::TimeSpanIsoStringTest()
    {
        TimeSpan timeSpan1 = TimeSpan::FromMinutes(10);
        std::wstring str = timeSpan1.ToIsoString();
        TimeSpan timeSpan2;
        expect(TimeSpan::TryFromIsoString(str, timeSpan2)) << fatal;
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::FromMinutes(59);
        str = timeSpan1.ToIsoString();
        expect(TimeSpan::TryFromIsoString(str, timeSpan2)) << fatal;
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::FromMinutes(59) + TimeSpan::FromSeconds(1);
        str = timeSpan1.ToIsoString();
        expect(TimeSpan::TryFromIsoString(str, timeSpan2)) << fatal;
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::FromMinutes(1) + TimeSpan::FromSeconds(1);
        str = timeSpan1.ToIsoString();
        expect(TimeSpan::TryFromIsoString(str, timeSpan2)) << fatal;
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::FromMinutes(1441);// 1 day 1 minute
        str = timeSpan1.ToIsoString();
        expect(TimeSpan::TryFromIsoString(str, timeSpan2)) << fatal;
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::FromMinutes(2880);// 2 days
        str = timeSpan1.ToIsoString();
        TimeSpan::TryFromIsoString(str, timeSpan2);
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::FromMinutes(1440 * 30);// 1 month
        str = timeSpan1.ToIsoString();
        TimeSpan::TryFromIsoString(str, timeSpan2);
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::MaxValue;
        str = timeSpan1.ToIsoString();
        TimeSpan::TryFromIsoString(str, timeSpan2);
        str = timeSpan2.ToIsoString();
        expect(timeSpan1 == timeSpan2) << fatal;

        timeSpan1 = TimeSpan::MinValue;
        str = timeSpan1.ToIsoString();
        TimeSpan::TryFromIsoString(str, timeSpan2);
        auto str2 = timeSpan2.ToIsoString();
        expect(timeSpan1 == timeSpan2) << fatal;
        expect(str == str2) << fatal;
    }

    static const boost::ut::suite<"TestTimeSpanSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestTimeSpanSuite/CreateTimeSpanTest"_test = [] { Cases().CreateTimeSpanTest(); };
        "TestTimeSpanSuite/TotalPositiveMillisecondsTest"_test = [] { Cases().TotalPositiveMillisecondsTest(); };
        "TestTimeSpanSuite/AddTimeSpanTest"_test = [] { Cases().AddTimeSpanTest(); };
        "TestTimeSpanSuite/SubtractTimeSpanTest"_test = [] { Cases().SubtractTimeSpanTest(); };
        "TestTimeSpanSuite/TimeSpanOperatorsTest"_test = [] { Cases().TimeSpanOperatorsTest(); };
        "TestTimeSpanSuite/TimeSpanIsoStringTest"_test = [] { Cases().TimeSpanIsoStringTest(); };
    };
    }
}
