// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Stopwatch.h"
#include "Common/ConfigEntry.h"

import boost.ut;
import opensf.failover.ra.retry;
import opensf.failover.ra.testing;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

namespace
{
    const int Interval = 5;
}

class TestLinearRetryPolicy : public TestBase
{
protected:
    TestLinearRetryPolicy();

    void Clear()
    {
        policy_.Clear();
    }

    void OnRetry(int seconds)
    {
        policy_.OnRetry(GetTime(seconds));
    }

    bool ShouldRetry(int seconds)
    {
        return policy_.ShouldRetry(GetTime(seconds));
    }

    void VerifyShouldRetry(int seconds, bool expected)
    {
        auto actual = ShouldRetry(seconds);
        Verify::AreEqual(expected, actual, L"should retry");
    }

    StopwatchTime GetTime(int seconds) const
    {
        return StopwatchTime::Zero + TimeSpan::FromSeconds(seconds);
    }

    TimeSpanConfigEntry config_;
    LinearRetryPolicy policy_;
};

TestLinearRetryPolicy::TestLinearRetryPolicy() : policy_(config_)
{
    config_.Test_SetValue(TimeSpan::FromSeconds(Interval));
}

namespace Unit
{

namespace TestLinearRetryPolicySuite
{
struct Cases : TestLinearRetryPolicy
{
    void FirstRetryWithTimeLessThanInterval();
    void RetryAtClockOriginStillStartsTheInterval();
    void FirstRetryWithTimeEqualToInterval();
    void FirstRetryWithTimeGreaterThanInterval();
    void OnRetryShouldUpdateTheTime();
    void OnRetryWithGreaterThanInterval();
    void ClearShouldResetTheState();
};

void Cases::FirstRetryWithTimeLessThanInterval()
{
    VerifyShouldRetry(1, true);
}

void Cases::RetryAtClockOriginStillStartsTheInterval()
{
    VerifyShouldRetry(0, true);
    OnRetry(0);
    VerifyShouldRetry(Interval - 1, false);
    VerifyShouldRetry(Interval, true);
}

void Cases::FirstRetryWithTimeEqualToInterval()
{
    VerifyShouldRetry(5, true);
}

void Cases::FirstRetryWithTimeGreaterThanInterval()
{
    VerifyShouldRetry(6, true);
}

void Cases::OnRetryShouldUpdateTheTime()
{
    OnRetry(4);

    VerifyShouldRetry(8, false);
}

void Cases::OnRetryWithGreaterThanInterval()
{
    OnRetry(4);

    VerifyShouldRetry(9, true);
}

void Cases::ClearShouldResetTheState()
{
    OnRetry(1);
    Clear();
    VerifyShouldRetry(2, true);
}

static const boost::ut::suite<"Unit/TestLinearRetryPolicySuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestLinearRetryPolicySuite/FirstRetryWithTimeLessThanInterval"_test = [] { Cases().FirstRetryWithTimeLessThanInterval(); };
    "Unit/TestLinearRetryPolicySuite/RetryAtClockOriginStillStartsTheInterval"_test = [] { Cases().RetryAtClockOriginStillStartsTheInterval(); };
    "Unit/TestLinearRetryPolicySuite/FirstRetryWithTimeEqualToInterval"_test = [] { Cases().FirstRetryWithTimeEqualToInterval(); };
    "Unit/TestLinearRetryPolicySuite/FirstRetryWithTimeGreaterThanInterval"_test = [] { Cases().FirstRetryWithTimeGreaterThanInterval(); };
    "Unit/TestLinearRetryPolicySuite/OnRetryShouldUpdateTheTime"_test = [] { Cases().OnRetryShouldUpdateTheTime(); };
    "Unit/TestLinearRetryPolicySuite/OnRetryWithGreaterThanInterval"_test = [] { Cases().OnRetryWithGreaterThanInterval(); };
    "Unit/TestLinearRetryPolicySuite/ClearShouldResetTheState"_test = [] { Cases().ClearShouldResetTheState(); };
};
}

}
