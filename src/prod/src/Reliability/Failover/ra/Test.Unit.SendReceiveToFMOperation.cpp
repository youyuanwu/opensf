// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Random.h"
#include "Common/TimeSpan.h"

import boost.ut;
import opensf.failover.requests;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Common;

class TestSendReceiveToFMOperation
{
};

namespace Unit
{

namespace TestSendReceiveToFMOperationSuite
{
struct Cases : TestSendReceiveToFMOperation
{
    void DelayCalculatorWithJitterTest();
    void DelayCalculatorWithIntervalLessThanOneDoesNotUseJitter();
};

void Cases::DelayCalculatorWithJitterTest()
{
    auto baseInterval = TimeSpan::FromSeconds(10);
    auto maxJitter = 0.3;
    auto maxJitterInterval = TimeSpan::FromSeconds(3);
        
    auto seed = 3;
    Random r(seed);
        
    SendReceiveToFMOperation::DelayCalculator delayCalculator(baseInterval, maxJitter);

    // Set the seed on the delay calculator
    delayCalculator.Test_Random.Reseed(seed);

    auto expectedDelay = baseInterval + TimeSpan::FromSeconds(maxJitterInterval.TotalSeconds() * r.NextDouble());
    auto actualDelay = delayCalculator.GetDelay();

    expect(expectedDelay == actualDelay) << "Jitter: Delay" << fatal;
}

void Cases::DelayCalculatorWithIntervalLessThanOneDoesNotUseJitter()
{
    auto baseInterval = TimeSpan::FromSeconds(0.5);
    auto maxJitter = 0.3;

    auto seed = 3;
    Random r(seed);

    SendReceiveToFMOperation::DelayCalculator delayCalculator(baseInterval, maxJitter);

    // Set the seed on the delay calculator
    delayCalculator.Test_Random.Reseed(seed);

    auto expectedDelay = baseInterval;
    auto actualDelay = delayCalculator.GetDelay();

    expect(expectedDelay == actualDelay) << "Jitter: Delay" << fatal;
}

static const boost::ut::suite<"Unit/TestSendReceiveToFMOperationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestSendReceiveToFMOperationSuite/DelayCalculatorWithJitterTest"_test = [] { Cases().DelayCalculatorWithJitterTest(); };
    "Unit/TestSendReceiveToFMOperationSuite/DelayCalculatorWithIntervalLessThanOneDoesNotUseJitter"_test = [] { Cases().DelayCalculatorWithIntervalLessThanOneDoesNotUseJitter(); };
};
}


}
