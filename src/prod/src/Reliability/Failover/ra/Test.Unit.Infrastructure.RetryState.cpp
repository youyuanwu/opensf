// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Stopwatch.h"
#include <cstdint>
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

class TestRetryState : public TestBase
{
protected:
    TestRetryState();

    void Start()
    {
        state_.Start();
    }

    void Finish()
    {
        state_.Finish();
    }

    void VerifyIsPending(bool expected)
    {
        Verify::AreEqual(expected, state_.IsPending, L"IsPending");
    }

    bool ShouldRetry(int seconds)
    {
        std::int64_t unused = 0;
        auto actual = state_.ShouldRetry(GetTime(seconds), unused);

        if (!actual)
        {
            Verify::AreEqual(0, unused, L"Sequence number not 0 when should retry is false");
        }

        return actual;
    }

    std::int64_t GetSequenceNumber(int seconds)
    {
        std::int64_t sequenceNumber = 0;
        auto shouldRetry = state_.ShouldRetry(GetTime(seconds), sequenceNumber);
        Verify::IsTrue(shouldRetry, L"ShouldRetry returned false when looking for seq num");
        return sequenceNumber;
    }

    void VerifyShouldRetry(int seconds, bool expected)
    {
        auto actual = ShouldRetry(seconds);
        Verify::AreEqual(expected, actual, L"Verify Should retry failed");
    }

    void VerifyOnRetry(std::int64_t sequenceNumber, int seconds, bool expected)
    {
        auto actual = OnRetry(sequenceNumber, seconds);
        Verify::AreEqual(expected, actual, L"OnRetry");
    }

    bool OnRetry(std::int64_t sequenceNumber, int seconds)
    {
        return state_.OnRetry(sequenceNumber, GetTime(seconds));
    }

    StopwatchTime GetTime(int seconds) const
    {
        return start_ + TimeSpan::FromSeconds(seconds);
    }

    IRetryPolicySPtr policy_;
    TimeSpanConfigEntry config_;
    Common::StopwatchTime start_;
    RetryState state_;
};

TestRetryState::TestRetryState() :
policy_ (make_shared<LinearRetryPolicy>(config_)),
start_(Stopwatch::Now()),
state_(policy_)
{
    config_.Test_SetValue(TimeSpan::FromSeconds(Interval));
}

namespace Unit
{

namespace TestRetryStateSuite
{
struct Cases : TestRetryState
{
    void InitiallyShouldRetryShouldBeFalse();
    void RetryShouldHappenAfterStart();
    void RetryShouldNotHappenIfFinished();
    void RetryShouldHappenIfStartAfterFinish();
    void RetryShouldHappenIfRestart();
    void RetryPolicyIsUsedForOnRetry();
    void RetryPolicyIsUsedForOnRetry2();
    void StaleSequenceNumberIsIgnored();
    void RetryPolicyIsClearedAfterStart();
    void OnRetryReturnsTrueIfUpdated();
    void OnRetryReturnsFalseIfStale();
    void OnRetryReturnsFalseIfNotRetrying();
    void OnRetryAssertsIfSequenceNumberIsGreater();
};

void Cases::InitiallyShouldRetryShouldBeFalse()
{
    VerifyIsPending(false);

    VerifyShouldRetry(0, false);
}

void Cases::RetryShouldHappenAfterStart()
{
    Start();

    VerifyShouldRetry(0, true);

    VerifyIsPending(true);
}

void Cases::RetryShouldNotHappenIfFinished()
{
    Start();

    Finish();

    VerifyShouldRetry(0, false);

    VerifyIsPending(false);
}

void Cases::RetryShouldHappenIfStartAfterFinish()
{
    Start();

    Finish();

    Start();

    VerifyShouldRetry(0, true);

    VerifyIsPending(true);
}

void Cases::RetryShouldHappenIfRestart()
{
    Start();

    Start();

    VerifyShouldRetry(0, true);

    VerifyIsPending(true);
}

void Cases::RetryPolicyIsUsedForOnRetry()
{
    Start();

    auto seq = GetSequenceNumber(1);

    OnRetry(seq, 1);

    VerifyShouldRetry(2, false);
}

void Cases::RetryPolicyIsUsedForOnRetry2()
{
    Start();

    auto seq = GetSequenceNumber(1);

    OnRetry(seq, 1);

    VerifyShouldRetry(1 + Interval, true);
}

void Cases::StaleSequenceNumberIsIgnored()
{
    Start();

    auto seq = GetSequenceNumber(0);

    Start();

    OnRetry(seq, 1);

    VerifyShouldRetry(1, true);
}

void Cases::RetryPolicyIsClearedAfterStart()
{
    Start();

    auto seq = GetSequenceNumber(2);

    OnRetry(seq, 2);

    Start();

    VerifyShouldRetry(3, true);
}

void Cases::OnRetryReturnsTrueIfUpdated()
{
    Start();

    VerifyOnRetry(GetSequenceNumber(2), 2, true);
}

void Cases::OnRetryReturnsFalseIfStale()
{
    Start();

    VerifyOnRetry(-1, 2, false);
}

void Cases::OnRetryReturnsFalseIfNotRetrying()
{
    Start();

    auto seq = GetSequenceNumber(2);

    Finish();

    VerifyOnRetry(seq, 2, false);
}

void Cases::OnRetryAssertsIfSequenceNumberIsGreater()
{
    Verify::Asserts([&]() { OnRetry(3, 0); }, L"OnRetryShouldAssert");
}

static const boost::ut::suite<"Unit/TestRetryStateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestRetryStateSuite/InitiallyShouldRetryShouldBeFalse"_test = [] { Cases().InitiallyShouldRetryShouldBeFalse(); };
    "Unit/TestRetryStateSuite/RetryShouldHappenAfterStart"_test = [] { Cases().RetryShouldHappenAfterStart(); };
    "Unit/TestRetryStateSuite/RetryShouldNotHappenIfFinished"_test = [] { Cases().RetryShouldNotHappenIfFinished(); };
    "Unit/TestRetryStateSuite/RetryShouldHappenIfStartAfterFinish"_test = [] { Cases().RetryShouldHappenIfStartAfterFinish(); };
    "Unit/TestRetryStateSuite/RetryShouldHappenIfRestart"_test = [] { Cases().RetryShouldHappenIfRestart(); };
    "Unit/TestRetryStateSuite/RetryPolicyIsUsedForOnRetry"_test = [] { Cases().RetryPolicyIsUsedForOnRetry(); };
    "Unit/TestRetryStateSuite/RetryPolicyIsUsedForOnRetry2"_test = [] { Cases().RetryPolicyIsUsedForOnRetry2(); };
    "Unit/TestRetryStateSuite/StaleSequenceNumberIsIgnored"_test = [] { Cases().StaleSequenceNumberIsIgnored(); };
    "Unit/TestRetryStateSuite/RetryPolicyIsClearedAfterStart"_test = [] { Cases().RetryPolicyIsClearedAfterStart(); };
    "Unit/TestRetryStateSuite/OnRetryReturnsTrueIfUpdated"_test = [] { Cases().OnRetryReturnsTrueIfUpdated(); };
    "Unit/TestRetryStateSuite/OnRetryReturnsFalseIfStale"_test = [] { Cases().OnRetryReturnsFalseIfStale(); };
    "Unit/TestRetryStateSuite/OnRetryReturnsFalseIfNotRetrying"_test = [] { Cases().OnRetryReturnsFalseIfNotRetrying(); };
    "Unit/TestRetryStateSuite/OnRetryAssertsIfSequenceNumberIsGreater"_test = [] { Cases().OnRetryAssertsIfSequenceNumberIsGreater(); };
};
}

}
