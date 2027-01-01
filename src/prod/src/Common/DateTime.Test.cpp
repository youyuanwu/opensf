// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTime.h"
#include <cstdint>
#include "Common/TimeSpan.h"

#include "Common/Random.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{
    class TestDateTime
    {
    };

    static std::int64_t const TicksPerMillisecond = 10000;
    static std::int64_t const TicksPerSecond = TicksPerMillisecond * 1000;

    namespace TestDateTimeSuite
    {
    struct Cases : TestDateTime
    {
        void BasicDateTimeTest();
        void AddDateTimeTest();
        void SubtractDateTimeTest();
        void IsoStringTest();
    };


    void Cases::BasicDateTimeTest()
    {
        DateTime dateTime = DateTime::Now();
        expect(dateTime > DateTime::Zero) << fatal;
        expect(dateTime < DateTime::MaxValue) << fatal;
    }
    
    void Cases::AddDateTimeTest()
    {
        Random random = Random();
        //Testing unsafe add. 
        double seconds = static_cast<double>(random.Next());

        DateTime dateTime = DateTime::Now();
        TimeSpan timeSpan = TimeSpan::FromSeconds(seconds);

        std::int64_t dateTimeTicks = dateTime.Ticks;
        DateTime result = dateTime + timeSpan;
        expect(result.Ticks == (dateTimeTicks + (static_cast<std::int64_t>(seconds) * TicksPerSecond))) << fatal;
        
        //Testing checked add
        dateTime = DateTime::MaxValue;
        timeSpan = TimeSpan::FromSeconds(seconds);

        result = dateTime.AddWithMaxValueCheck(timeSpan);
        expect(result == DateTime::MaxValue) << fatal;
    }

   
    void Cases::SubtractDateTimeTest()
    {
        Random random = Random();
        //Testing unsafe add. 
        double seconds = static_cast<double>(random.Next());

        DateTime dateTime = DateTime::Now();
        TimeSpan timeSpan = TimeSpan::FromSeconds(seconds);

        std::int64_t dateTimeTicks = dateTime.Ticks;
        DateTime result = dateTime - timeSpan;
        expect(result.Ticks == (dateTimeTicks - (static_cast<std::int64_t>(seconds) * TicksPerSecond))) << fatal;

        //Testing checked subtract
        dateTime = DateTime::MaxValue;

        result = dateTime.SubtractWithMaxValueCheck(timeSpan);
        expect(result == DateTime::MaxValue) << fatal;

        DateTime dateTime1 = DateTime::Now();
        DateTime dateTime2 = DateTime::MaxValue;
        TimeSpan timeSpanResult = dateTime1.SubtractWithMaxValueCheck(dateTime2);
        expect(timeSpanResult == TimeSpan::MinValue) << fatal;

        dateTime = dateTime1 + timeSpan;
        timeSpanResult = dateTime - dateTime1;
        expect(timeSpanResult == timeSpan) << fatal;
    }

    void Cases::IsoStringTest()
    {
        DateTime dateTime = DateTime::Now();
        std::wstring isoStr = dateTime.ToIsoString();
        DateTime dateTime2 = DateTime(isoStr);
        std::wstring isoStr2 = dateTime2.ToIsoString();
        expect(isoStr == isoStr2) << fatal;
        std::wstring str = dateTime.ToString(true);
        DateTime dateTime3 = DateTime(str);
        expect(isoStr == dateTime3.ToIsoString()) << fatal;
    }

    static const boost::ut::suite<"TestDateTimeSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestDateTimeSuite/BasicDateTimeTest"_test = [] { Cases().BasicDateTimeTest(); };
        "TestDateTimeSuite/AddDateTimeTest"_test = [] { Cases().AddDateTimeTest(); };
        "TestDateTimeSuite/SubtractDateTimeTest"_test = [] { Cases().SubtractDateTimeTest(); };
        "TestDateTimeSuite/IsoStringTest"_test = [] { Cases().IsoStringTest(); };
        "TestDateTimeSuite/UnixEpochBoundary"_test = []
        {
            DateTime parsed;
            expect(DateTime::TryParse(L"1969-12-31T23:59:59.999Z", parsed)) << fatal;
            expect(parsed == DateTime::FromUnixTime(-1, 999000000));
            expect(parsed.ToIsoString() == L"1969-12-31T23:59:59.999Z");
            expect(!DateTime::TryParse(L"2025-02-29T00:00:00.000Z", parsed));
        };
    };
    }
}
