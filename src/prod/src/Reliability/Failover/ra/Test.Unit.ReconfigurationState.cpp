// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FailoverUnitTypes.h"
#include <cstdint>
#include "Infrastructure.CommitTypeDescription.h"
#include "Infrastructure.Clock.h"
#include "Test.Utility.TestLog.h"
#include "Test.Utility.Verify.h"
#include "Test.Utility.ConfigurationManager.h"
#include "Test.Utility.CommitTypeDescriptionUtility.h"
#include "Test.Utility.StubUpdateContext.h"
#include "Test.Utility.TestBase.h"
#include "Test.Utility.Clock.h"
#include "Test.Utility.FMMessageStateHolder.h"

import std;
import boost.ut;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class ReconfigurationStateTest : public TestBase
{
protected:
    ReconfigurationStateTest()
    {
        reconfigState_ = std::make_unique<ReconfigurationState>(&ftDesc_, &sdDesc_);
        clock_.SetManualMode();
    }

    void StartAndFinishPhase0()
    {
        StartDemote();

        clock_.AdvanceTimeBySeconds(3);

        reconfigState_->FinishDemote(clock_);
    }

    void VerifyIsNotReconfiguring(std::int64_t expectedPhase0Duration)
    {
        VerifyPhase(FailoverUnitReconfigurationStage::None);
        Verify::IsTrue(!reconfigState_->IsReconfiguring, L"IsReconfiguring");
        Verify::AreEqual(StopwatchTime::Zero, reconfigState_->StartTime, L"Start Time");
        VerifyPhase0Duration(expectedPhase0Duration);
    }

    void VerifyPhase0Duration(std::int64_t expectedPhase0Duration)
    {
        Verify::AreEqual(reconfigState_->Phase0Duration.TotalSeconds(), expectedPhase0Duration, L"ExpectedPhase0");
    }

    void VerifyPhase(FailoverUnitReconfigurationStage::Enum expected)
    {
        Verify::AreEqual(reconfigState_->ReconfigurationStage, expected, L"Stage");
    }

    void StartFailover()
    {
        reconfigState_->Start(ReconfigurationType::Failover, TimeSpan::Zero, clock_);
    }

    void StartDemote()
    {
        reconfigState_->Start(ReconfigurationType::SwapPrimary, TimeSpan::MaxValue, clock_);
    }

    void StartOther()
    {
        reconfigState_->Start(ReconfigurationType::Other, TimeSpan::Zero, clock_);
    }

    void StartContinueSwap(std::int64_t expectedPhase0)
    {
        reconfigState_->Start(true, false, true, TimeSpan::FromSeconds(static_cast<double>(expectedPhase0)), clock_);
    }

    void StartReconfigurationAndVerifyTimeTestHelper(ReconfigurationType::Enum type)
    {
        auto startTime = clock_.Now();
        reconfigState_->Start(type, TimeSpan::Zero, clock_);

        Verify::AreEqual(startTime, reconfigState_->StartTime, L"StartTime");
    }

    void StartPhase2Catchup()
    {
        reconfigState_->StartPhase2Catchup(clock_);
    }

    void StartPhase3Deactivate()
    {
        reconfigState_->StartPhase3Deactivate(clock_);
    }

    void StartPhase4Activate()
    {
        reconfigState_->StartPhase4Activate(clock_);
    }

    void Finish()
    {
        reconfigState_->Finish(Federation::NodeInstance(), clock_, queue_);
    }

    void FinishDemote()
    {
        reconfigState_->FinishDemote(clock_);
    }

    void VerifyResult(ReconfigurationResult::Enum result)
    {
        Verify::AreEqual(result, reconfigState_->Result, L"Result");
    }

    std::unique_ptr<ReconfigurationState> reconfigState_;
    TestClock clock_;
    FailoverUnitDescription ftDesc_;
    ServiceDescription sdDesc_;
    StateMachineActionQueue queue_;
};

namespace Unit
{

namespace ReconfigurationStateTestSuite
{
struct Cases : ReconfigurationStateTest
{
    void InitiallyObjectIsNone();
    void DuringReconfigurationStartTimeIsSet_Failover();
    void DuringReconfigurationStartTimeIsSet_Swap();
    void DuringReconfigurationStartTimeIsSet_Other();
    void DuringReconfigurationStartTimeIsSet_ContinueDemote();
    void Start_ClearsPhase0Time_Promote();
    void Start_ClearsPhase0Time_Swap();
    void Start_ClearsPhase0Time_Other();
    void Start_ClearsResult();
    void ResetClearsState();
    void Flow_WithoutPhase3();
    void Finish_PromoteToPrimary_ClearsTime();
    void Finish_ChangeConfiguration_ClearsTime();
    void Finish_Demote();
    void Finish_AbortSwap_ClearsTime();
    void GetElapsedTimeTest();
    void ReconfigurationTimeElapsedTest();
};

void Cases::InitiallyObjectIsNone()
{
    VerifyIsNotReconfiguring(0);
}

void Cases::DuringReconfigurationStartTimeIsSet_Failover()
{
    StartReconfigurationAndVerifyTimeTestHelper(ReconfigurationType::Failover);
}

void Cases::DuringReconfigurationStartTimeIsSet_Swap()
{
    StartReconfigurationAndVerifyTimeTestHelper(ReconfigurationType::SwapPrimary);
}

void Cases::DuringReconfigurationStartTimeIsSet_Other()
{
    StartReconfigurationAndVerifyTimeTestHelper(ReconfigurationType::Other);
}

void Cases::DuringReconfigurationStartTimeIsSet_ContinueDemote()
{
    StartContinueSwap(10);

    VerifyPhase0Duration(10);
}

void Cases::Start_ClearsPhase0Time_Promote()
{
    StartAndFinishPhase0();

    StartReconfigurationAndVerifyTimeTestHelper(ReconfigurationType::Failover);
}

void Cases::Start_ClearsPhase0Time_Swap()
{
    StartAndFinishPhase0();

    StartReconfigurationAndVerifyTimeTestHelper(ReconfigurationType::SwapPrimary);
}

void Cases::Start_ClearsPhase0Time_Other()
{
    StartAndFinishPhase0();

    StartReconfigurationAndVerifyTimeTestHelper(ReconfigurationType::Other);
}

void Cases::Start_ClearsResult()
{
    StartAndFinishPhase0();

    StartFailover();

    VerifyResult(ReconfigurationResult::Invalid);
}

void Cases::ResetClearsState()
{
    StartFailover();

    reconfigState_->Reset();

    VerifyIsNotReconfiguring(0);
    
    VerifyResult(ReconfigurationResult::Invalid);
}

void Cases::Flow_WithoutPhase3()
{
    StartFailover();

    StartPhase2Catchup();

    StartPhase4Activate();

    Finish();

    VerifyIsNotReconfiguring(0);

    VerifyResult(ReconfigurationResult::Completed);
}

void Cases::Finish_PromoteToPrimary_ClearsTime()
{
    StartFailover();

    StartPhase2Catchup();

    StartPhase3Deactivate();

    StartPhase4Activate();

    Finish();

    VerifyIsNotReconfiguring(0);

    VerifyResult(ReconfigurationResult::Completed);
}

void Cases::Finish_ChangeConfiguration_ClearsTime()
{
    StartFailover();

    reconfigState_->FinishWithChangeConfiguration(Federation::NodeInstance(), clock_, queue_);

    VerifyIsNotReconfiguring(0);

    VerifyResult(ReconfigurationResult::ChangeConfiguration);
}

void Cases::Finish_Demote()
{
    StartDemote();

    auto phase0Duration = 3;
    clock_.AdvanceTimeBySeconds(phase0Duration);

    reconfigState_->FinishDemote(clock_);

    VerifyIsNotReconfiguring(phase0Duration);

    VerifyResult(ReconfigurationResult::DemoteCompleted);
}

void Cases::Finish_AbortSwap_ClearsTime()
{
    StartDemote();

    reconfigState_->StartAbortPhase0Demote(clock_);

    reconfigState_->FinishAbortSwapPrimary(Federation::NodeInstance(), clock_, queue_);

    VerifyIsNotReconfiguring(0);

    VerifyResult(ReconfigurationResult::AbortSwapPrimary);
}

void Cases::GetElapsedTimeTest()
{
    StartFailover();

    auto expected = TimeSpan::FromSeconds(10);
    clock_.AdvanceTime(expected);

    auto actual = reconfigState_->GetCurrentReconfigurationDuration(clock_);

    Verify::AreEqual(expected, actual, L"ElapsedTime");
}

void Cases::ReconfigurationTimeElapsedTest()
{
    StartFailover();

    StartPhase2Catchup();
    
    auto expected = TimeSpan::FromSeconds(10);
    clock_.AdvanceTime(expected);

    auto actual = reconfigState_->GetCurrentReconfigurationPhaseTimeElapsed(clock_);

    Verify::AreEqual(expected, actual, L"ReconfigurationElapsedTime");
}

static const boost::ut::suite<"Unit/ReconfigurationStateTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/ReconfigurationStateTestSuite/InitiallyObjectIsNone"_test = [] { Cases().InitiallyObjectIsNone(); };
    "Unit/ReconfigurationStateTestSuite/DuringReconfigurationStartTimeIsSet_Failover"_test = [] { Cases().DuringReconfigurationStartTimeIsSet_Failover(); };
    "Unit/ReconfigurationStateTestSuite/DuringReconfigurationStartTimeIsSet_Swap"_test = [] { Cases().DuringReconfigurationStartTimeIsSet_Swap(); };
    "Unit/ReconfigurationStateTestSuite/DuringReconfigurationStartTimeIsSet_Other"_test = [] { Cases().DuringReconfigurationStartTimeIsSet_Other(); };
    "Unit/ReconfigurationStateTestSuite/DuringReconfigurationStartTimeIsSet_ContinueDemote"_test = [] { Cases().DuringReconfigurationStartTimeIsSet_ContinueDemote(); };
    "Unit/ReconfigurationStateTestSuite/Start_ClearsPhase0Time_Promote"_test = [] { Cases().Start_ClearsPhase0Time_Promote(); };
    "Unit/ReconfigurationStateTestSuite/Start_ClearsPhase0Time_Swap"_test = [] { Cases().Start_ClearsPhase0Time_Swap(); };
    "Unit/ReconfigurationStateTestSuite/Start_ClearsPhase0Time_Other"_test = [] { Cases().Start_ClearsPhase0Time_Other(); };
    "Unit/ReconfigurationStateTestSuite/Start_ClearsResult"_test = [] { Cases().Start_ClearsResult(); };
    "Unit/ReconfigurationStateTestSuite/ResetClearsState"_test = [] { Cases().ResetClearsState(); };
    "Unit/ReconfigurationStateTestSuite/Flow_WithoutPhase3"_test = [] { Cases().Flow_WithoutPhase3(); };
    "Unit/ReconfigurationStateTestSuite/Finish_PromoteToPrimary_ClearsTime"_test = [] { Cases().Finish_PromoteToPrimary_ClearsTime(); };
    "Unit/ReconfigurationStateTestSuite/Finish_ChangeConfiguration_ClearsTime"_test = [] { Cases().Finish_ChangeConfiguration_ClearsTime(); };
    "Unit/ReconfigurationStateTestSuite/Finish_Demote"_test = [] { Cases().Finish_Demote(); };
    "Unit/ReconfigurationStateTestSuite/Finish_AbortSwap_ClearsTime"_test = [] { Cases().Finish_AbortSwap_ClearsTime(); };
    "Unit/ReconfigurationStateTestSuite/GetElapsedTimeTest"_test = [] { Cases().GetElapsedTimeTest(); };
    "Unit/ReconfigurationStateTestSuite/ReconfigurationTimeElapsedTest"_test = [] { Cases().ReconfigurationTimeElapsedTest(); };
};
}


}
