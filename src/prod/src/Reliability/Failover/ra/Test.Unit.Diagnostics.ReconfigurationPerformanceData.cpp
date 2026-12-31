// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TimeSpan.h"
#include <cstdint>

import boost.ut;
import opensf.failover.ra.diagnostics;
import opensf.failover.ra.testing;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class TestReconfigurationPerformanceData : public TestBase
{
protected:
    TestReconfigurationPerformanceData()
    {
        clock_.SetManualMode();
    }

    void Verify(int phase0, int phase1, int phase2, int phase3, int phase4, int total)
    {
        Verify::AreEqual(phase0, perfData_.Phase0Duration.TotalSeconds(), L"Phase0");
        Verify::AreEqual(phase1, perfData_.Phase1Duration.TotalSeconds(), L"Phase1");
        Verify::AreEqual(phase2, perfData_.Phase2Duration.TotalSeconds(), L"Phase2");
        Verify::AreEqual(phase3, perfData_.Phase3Duration.TotalSeconds(), L"Phase3");
        Verify::AreEqual(phase4, perfData_.Phase4Duration.TotalSeconds(), L"Phase4");
        Verify::AreEqual(total, perfData_.TotalDuration.TotalSeconds(), L"Total");
    }

    void Start()
    {
        Start(0);
    }

    void Start(std::int64_t phase0DurationInSeconds)
    {
        perfData_.OnStarted(TimeSpan::FromSeconds(static_cast<double>(phase0DurationInSeconds)), clock_);
    }

    void Advance(int seconds)
    {
        clock_.AdvanceTimeBySeconds(seconds);
    }

    Diagnostics::ReconfigurationPerformanceData perfData_;
    TestClock clock_;
};

namespace Unit
{

namespace TestReconfigurationPerformanceDataSuite
{
struct Cases : TestReconfigurationPerformanceData
{
    void Other_Deactivate_Activate();
    void Other_NoDeactivate_Activate();
    void Swap_Continue();
    void Swap_Abort();
    void Failover_Deactivate_Activate();
    void Failover_NoDeactivate_Activate();
    void Failover_ChangeConfig();
};

void Cases::Other_Deactivate_Activate()
{
    Start();

    Advance(1);

    perfData_.OnPhase2Finished(clock_);

    Advance(2);

    perfData_.OnPhase3Finished(clock_);

    Advance(3);

    perfData_.OnFinishedAtPhase4(clock_);

    Verify(0, 0, 1, 2, 3, 6);
}

void Cases::Other_NoDeactivate_Activate()
{
    Start();

    Advance(1);

    perfData_.OnPhase2Finished(clock_);

    Advance(2);

    perfData_.OnFinishedAtPhase4(clock_);

    Verify(0, 0, 1, 0, 2, 3);
}

void Cases::Swap_Continue()
{
    Start(1);

    Advance(2);

    perfData_.OnPhase1Finished(clock_);

    Advance(3);

    perfData_.OnPhase2Finished(clock_);

    Advance(4);

    perfData_.OnPhase3Finished(clock_);

    Advance(5);

    perfData_.OnFinishedAtPhase4(clock_);

    Verify(1, 2, 3, 4, 5, 15);
}

void Cases::Swap_Abort()
{
    Start();

    Advance(1);

    perfData_.OnFinishedAtPhase0(clock_);

    Verify(1, 0, 0, 0, 0, 1);
}

void Cases::Failover_Deactivate_Activate()
{
    Start();

    Advance(1);

    perfData_.OnPhase1Finished(clock_);

    Advance(2);

    perfData_.OnPhase2Finished(clock_);

    Advance(3);

    perfData_.OnPhase3Finished(clock_);

    Advance(4);

    perfData_.OnFinishedAtPhase4(clock_);

    Verify(0, 1, 2, 3, 4, 10);
}

void Cases::Failover_NoDeactivate_Activate()
{
    Start();

    Advance(1);

    perfData_.OnPhase1Finished(clock_);

    Advance(2);

    perfData_.OnPhase2Finished(clock_);

    Advance(4);

    perfData_.OnFinishedAtPhase4(clock_);

    Verify(0, 1, 2, 0, 4, 7);
}

void Cases::Failover_ChangeConfig()
{
    Start();

    Advance(1);

    perfData_.OnFinishedAtPhase1(clock_);

    Verify(0, 1, 0, 0, 0, 1);
}

static const boost::ut::suite<"Unit/TestReconfigurationPerformanceDataSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestReconfigurationPerformanceDataSuite/Other_Deactivate_Activate"_test = [] { Cases().Other_Deactivate_Activate(); };
    "Unit/TestReconfigurationPerformanceDataSuite/Other_NoDeactivate_Activate"_test = [] { Cases().Other_NoDeactivate_Activate(); };
    "Unit/TestReconfigurationPerformanceDataSuite/Swap_Continue"_test = [] { Cases().Swap_Continue(); };
    "Unit/TestReconfigurationPerformanceDataSuite/Swap_Abort"_test = [] { Cases().Swap_Abort(); };
    "Unit/TestReconfigurationPerformanceDataSuite/Failover_Deactivate_Activate"_test = [] { Cases().Failover_Deactivate_Activate(); };
    "Unit/TestReconfigurationPerformanceDataSuite/Failover_NoDeactivate_Activate"_test = [] { Cases().Failover_NoDeactivate_Activate(); };
    "Unit/TestReconfigurationPerformanceDataSuite/Failover_ChangeConfig"_test = [] { Cases().Failover_ChangeConfig(); };
};
}


}
