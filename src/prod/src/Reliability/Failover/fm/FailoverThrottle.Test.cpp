// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ConfigEntry.h"
#include "Common/Stopwatch.h"
#include "FailoverThrottle.h"

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.config;

using boost::ut::expect;
using boost::ut::fatal;

namespace FailoverManagerUnitTest
{
    using namespace Common;
    using namespace Reliability;
    using namespace Reliability::FailoverManagerComponent;

    class TestThrottleConfig
    {
    };

    namespace FailoverThrottleTestSuite
    {
    struct Cases : TestThrottleConfig
    {
        void TestThrottling();
        void TestThrottlingDynamicConfigLoading();
    };

    static void WaitPastInterval(Stopwatch const & timer, TimeSpan interval)
    {
        using namespace std::chrono;
        // sleep_for and the throttle's Stopwatch can run at slightly different rates.
        std::this_thread::sleep_for(milliseconds((interval - timer.Elapsed).TotalMilliseconds()));
        auto const deadline = steady_clock::now() + seconds(1);
        while (timer.Elapsed <= interval && steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(milliseconds(1));
        }
        expect(timer.Elapsed > interval) << fatal;
    }

    void Cases::TestThrottling()
    {
        auto const interval = TimeSpan::FromSeconds(3);
        FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessages = interval;
        FailoverThrottle throttle(FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessagesEntry);
        Stopwatch timer;

        //First call should return true as throttling hasn't yet started
        expect(throttle.IsThrottling()) << fatal;
        timer.Start();
        //The very next call should throttle
        expect(!(throttle.IsThrottling())) << fatal;
        WaitPastInterval(timer, interval);
        expect(throttle.IsThrottling()) << fatal;
        timer.Restart();

        //Should only return true once, restart the timer and return false while the timer runs
        expect(!(throttle.IsThrottling())) << fatal;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        expect(!(throttle.IsThrottling())) << fatal;
        WaitPastInterval(timer, interval);
        expect(throttle.IsThrottling()) << fatal;
    }

    void Cases::TestThrottlingDynamicConfigLoading()
    {
        auto const interval = TimeSpan::FromSeconds(3);
        FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessages = interval;
        FailoverThrottle throttle(FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessagesEntry);
        Stopwatch timer;

        //First call should return true as throttling hasn't yet started
        expect(throttle.IsThrottling()) << fatal;
        timer.Start();
        //The very next call should throttle
        expect(!(throttle.IsThrottling())) << fatal;

        //Change the wait time to check it changes dynamically
        FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessages = TimeSpan::FromSeconds(50);
        WaitPastInterval(timer, interval);
        //We did not wait enough time after the config change, this should return false
        expect(!(throttle.IsThrottling())) << fatal;
    }

    static const boost::ut::suite<"FailoverThrottleTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "FailoverThrottleTestSuite/TestThrottling"_test = [] { Cases().TestThrottling(); };
        "FailoverThrottleTestSuite/TestThrottlingDynamicConfigLoading"_test = [] { Cases().TestThrottlingDynamicConfigLoading(); };
    };
    }
}
