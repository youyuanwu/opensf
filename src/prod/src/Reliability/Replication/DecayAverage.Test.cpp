// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <string>
#include "Common/StopwatchTime.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"
#include "Common/macro.h"
#include "DecayAverage.h"
#include "standarddeviation.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ReplicationUnitTest
{
    using namespace Common;
    using namespace std;
    using namespace Reliability::ReplicationComponent;

    static StringLiteral const PublicTestSource("TESTDecayAverage");

    class TestDecayAverage
    {
    protected:
        TestDecayAverage() { expect(Setup()) << fatal; }
        bool Setup();
    };

    namespace TestDecayAverageSuite
    {
    struct Cases : TestDecayAverage
    {
        void NoDecay_Basic();
        void NoDecay_Overflow();
        void SimpleAverage();
        void SimpleAverageOverflow();
        void SimpleStandardDeviation();
        void OverflowStandardDeviation();
    };

        void Cases::NoDecay_Basic()
    {
        DecayAverage avg(0.0, TimeSpan::FromTicks(1));
        avg.Update(TimeSpan::FromSeconds(10.0));
        expect(avg.Value == TimeSpan::FromSeconds(10)) << fatal;
        avg.Update(TimeSpan::FromSeconds(20.0));
        expect(avg.Value == TimeSpan::FromSeconds(20)) << fatal;
    }

    void Cases::NoDecay_Overflow()
    {
        DecayAverage avg(0.0, TimeSpan::FromTicks(1));
        avg.Update(TimeSpan::FromMinutes(numeric_limits<double>::max()));
        expect(avg.Value == TimeSpan::FromMilliseconds(std::numeric_limits<unsigned int>::max())) << fatal;
        avg.Update(TimeSpan::FromMinutes(numeric_limits<double>::max()));
        expect(avg.Value == TimeSpan::FromMilliseconds(std::numeric_limits<unsigned int>::max())) << fatal;
    }

    void Cases::SimpleAverage()
    {
        DecayAverage avg(1.0, TimeSpan::FromTicks(9999));
        avg.Update(TimeSpan::FromSeconds(10));
        expect(avg.Value == TimeSpan::FromSeconds(10)) << fatal;
        avg.Update(TimeSpan::FromSeconds(1));
        expect(avg.Value == TimeSpan::FromSeconds(5.5)) << fatal;
        avg.Update(TimeSpan::FromSeconds(100));
        expect(avg.Value == TimeSpan::FromSeconds(37)) << fatal;
    }

    void Cases::SimpleAverageOverflow()
    {
        DecayAverage avg(1.0, TimeSpan::FromTicks(1));
        std::this_thread::sleep_for(std::chrono::seconds(1));
        avg.Update(TimeSpan::FromMinutes(numeric_limits<double>::max()));
        expect(avg.Value == TimeSpan::FromMilliseconds(std::numeric_limits<unsigned int>::max())) << fatal;
    }

    void Cases::SimpleStandardDeviation()
    {
        StandardDeviation sd;
        sd.Add(TimeSpan::FromSeconds(60));
        sd.Add(TimeSpan::FromSeconds(60));
        sd.Add(TimeSpan::FromSeconds(60));

        expect(sd.Average == TimeSpan::FromSeconds(60)) << fatal;
        expect(sd.StdDev == TimeSpan::FromSeconds(0)) << fatal;

        sd.Clear();
        expect(sd.Average == TimeSpan::Zero) << fatal;
        expect(sd.StdDev == TimeSpan::FromSeconds(0)) << fatal;


        sd.Add(TimeSpan::FromSeconds(4));
        sd.Add(TimeSpan::FromSeconds(4));
        sd.Add(TimeSpan::FromSeconds(9));
        sd.Add(TimeSpan::FromSeconds(9));
        expect(sd.Average == TimeSpan::FromSeconds(6.5)) << fatal;
        expect(sd.StdDev == TimeSpan::FromSeconds(2.5)) << fatal;
    }

    void Cases::OverflowStandardDeviation()
    {
        StandardDeviation sd;
        // NOTE - Currently the max TimeSpan value does not exceed max value accepted by the Add() method and hence this test case is moot
        // Keeping in the test in case that ever changes and we fail this variation that time
        sd.Add(TimeSpan::MaxValue);
        sd.Add(TimeSpan::MaxValue);
        sd.Add(TimeSpan::Zero);
        sd.Add(TimeSpan::Zero);
        expect(sd.Average.TotalMilliseconds() == (TimeSpan::MaxValue/2).TotalMilliseconds()) << fatal;
        expect((sd.StdDev > TimeSpan::Zero) == true) << fatal;
    }

    static const boost::ut::suite<"TestDecayAverageSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestDecayAverageSuite/NoDecay_Basic"_test = [] { Cases().NoDecay_Basic(); };
        "TestDecayAverageSuite/NoDecay_Overflow"_test = [] { Cases().NoDecay_Overflow(); };
        "TestDecayAverageSuite/SimpleAverage"_test = [] { Cases().SimpleAverage(); };
        "TestDecayAverageSuite/SimpleAverageOverflow"_test = [] { Cases().SimpleAverageOverflow(); };
        "TestDecayAverageSuite/SimpleStandardDeviation"_test = [] { Cases().SimpleStandardDeviation(); };
        "TestDecayAverageSuite/OverflowStandardDeviation"_test = [] { Cases().OverflowStandardDeviation(); };
    };
    }

    bool TestDecayAverage::Setup()
    {
        return true;
    }
}
