// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Stopwatch.h"
#include <cstdint>

import boost.ut;
import opensf.failover.ra.diagnostics;
import opensf.failover.ra.testing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class TestRAStopwatch
{
protected:
    TestRAStopwatch()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestRAStopwatch()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void Start()
    {
        stopwatch_.Start(clock_);
    }

    void Stop()
    {
        stopwatch_.Stop(clock_);
    }

    void ValidateIsRunning()
    {
        Verify::IsTrue(stopwatch_.IsRunning, L"IsRunning");
    }

    void ValidateIsNotRunning()
    {
        Verify::IsTrue(!stopwatch_.IsRunning, L"IsRunning");
    }

    void ValidateElapsed(std::int64_t expectedSeconds)
    {
        Verify::AreEqual(expectedSeconds, stopwatch_.Elapsed.TotalSeconds(), L"Elapsed");
    }

    void AdvanceTime(int elapsed)
    {
        clock_.AdvanceTimeBySeconds(elapsed);
    }

private:
    TestClock clock_;
    RAStopwatch stopwatch_;
};

bool TestRAStopwatch::TestSetup()
{
    clock_.SetManualMode();
    return true;
}

bool TestRAStopwatch::TestCleanup()
{
    return true;
}

namespace Unit
{

namespace TestRAStopwatchSuite
{
struct Cases : TestRAStopwatch
{
    void StopwatchIsInitiallyStopped();
    void ElapsedIsInitiallyZero();
    void StopwatchIsRunningAfterFirstStart();
    void ElapsedIsZeroAfterFirstStart();
    void StopwatchIsStoppedAfterFirstMeasurement();
    void StopwatchReturnsElapsedAfterFirstStop();
};

void Cases::StopwatchIsInitiallyStopped()
{
    ValidateIsNotRunning();
}

void Cases::ElapsedIsInitiallyZero()
{
    ValidateElapsed(0);
}

void Cases::StopwatchIsRunningAfterFirstStart()
{
    Start();

    ValidateIsRunning();
}

void Cases::ElapsedIsZeroAfterFirstStart()
{
    Start();
    
    ValidateElapsed(0);
}

void Cases::StopwatchIsStoppedAfterFirstMeasurement()
{
    Start();

    AdvanceTime(1);

    Stop();

    ValidateIsNotRunning();
}

void Cases::StopwatchReturnsElapsedAfterFirstStop()
{
    Start();

    AdvanceTime(1);

    Stop();

    ValidateElapsed(1);
}

static const boost::ut::suite<"Unit/TestRAStopwatchSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestRAStopwatchSuite/StopwatchIsInitiallyStopped"_test = [] { Cases().StopwatchIsInitiallyStopped(); };
    "Unit/TestRAStopwatchSuite/ElapsedIsInitiallyZero"_test = [] { Cases().ElapsedIsInitiallyZero(); };
    "Unit/TestRAStopwatchSuite/StopwatchIsRunningAfterFirstStart"_test = [] { Cases().StopwatchIsRunningAfterFirstStart(); };
    "Unit/TestRAStopwatchSuite/ElapsedIsZeroAfterFirstStart"_test = [] { Cases().ElapsedIsZeroAfterFirstStart(); };
    "Unit/TestRAStopwatchSuite/StopwatchIsStoppedAfterFirstMeasurement"_test = [] { Cases().StopwatchIsStoppedAfterFirstMeasurement(); };
    "Unit/TestRAStopwatchSuite/StopwatchReturnsElapsedAfterFirstStop"_test = [] { Cases().StopwatchReturnsElapsedAfterFirstStop(); };
};
}


}
