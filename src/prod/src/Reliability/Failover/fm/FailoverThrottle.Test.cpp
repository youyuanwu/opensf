// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ConfigEntry.h"
#include "Common/Stopwatch.h"
#include "FailoverThrottle.h"

import boost.ut;
import opensf.common.formatting;
import opensf.failover.config;

using boost::ut::expect;
using boost::ut::fatal;

namespace FailoverManagerUnitTest
{
    using namespace Common;
    using namespace std;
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

    void Cases::TestThrottling()
    {
        FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessages = TimeSpan::FromSeconds(3);
        FailoverThrottle throttle(FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessagesEntry);

        //First call should return true as throttling hasn't yet started
        expect(throttle.IsThrottling()) << fatal;
        //The very next call should throttle
        expect(!(throttle.IsThrottling())) << fatal;
        //Wait for the time we passed on the constructor as the throttle time
        std::this_thread::sleep_for(std::chrono::seconds(3));
        //After the throttle time passed, should return true
        expect(throttle.IsThrottling()) << fatal;

        //Should only return true once, restart the timer and return false while the timer runs
        expect(!(throttle.IsThrottling())) << fatal;
        std::this_thread::sleep_for(std::chrono::seconds(1));
        expect(!(throttle.IsThrottling())) << fatal;
        std::this_thread::sleep_for(std::chrono::seconds(2));

        expect(throttle.IsThrottling()) << fatal;
    }

    void Cases::TestThrottlingDynamicConfigLoading()
    {
        FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessages = TimeSpan::FromSeconds(3);
        FailoverThrottle throttle(FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessagesEntry);

        //First call should return true as throttling hasn't yet started
        expect(throttle.IsThrottling()) << fatal;
        //The very next call should throttle
        expect(!(throttle.IsThrottling())) << fatal;

        //Change the wait time to check it changes dynamically
        FailoverConfig::GetConfig().MinSecondsBetweenQueueFullRejectMessages = TimeSpan::FromSeconds(50);
        //Wait for the time we passed on the constructor as the throttle time
        std::this_thread::sleep_for(std::chrono::seconds(3));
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
