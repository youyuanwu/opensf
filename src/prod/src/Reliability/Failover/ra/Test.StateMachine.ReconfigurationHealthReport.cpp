// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <iostream>
#include "Common/Config.h"
#include "Common/FormatHandler.h"
#include "Common/ConfigEntry.h"
#include "Common/Stopwatch.h"
#include "Common/ActivityDescription.h"
#include "Common/EnumTrace.h"
#include "Health.ReplicaHealthEvent.h"
#include "ReconfigurationProgressStages.h"

import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;

class TestStateMachine_ReconfigurationHealthReport : public StateMachineTestBase
{
protected:
    TestStateMachine_ReconfigurationHealthReport() : StateMachineTestBase()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestStateMachine_ReconfigurationHealthReport()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Enum reason, int replicaCount=-1);
    void VerifyHealthReportDescriptor(ReconfigurationProgressStages::Enum reason, int replicaCount);
    void ValidateClearHealthEvent();

};

bool TestStateMachine_ReconfigurationHealthReport::TestSetup()
{
    Test.UTContext.Config.ReconfigurationHealthReportThresholdEntry.Test_SetValue(TimeSpan::FromSeconds(5));
    Test.UTContext.Config.RemoteReplicaProgressQueryWaitDurationEntry.Test_SetValue(TimeSpan::FromSeconds(5));
    Test.UTContext.Config.ServiceReconfigurationApiTraceWarningThresholdEntry.Test_SetValue(TimeSpan::FromSeconds(5));
    return true;
}

bool TestStateMachine_ReconfigurationHealthReport::TestCleanup()
{
    return true;
}

void TestStateMachine_ReconfigurationHealthReport::ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Enum reason, int replicaCount)
{
    Test.UTContext.Clock.SetManualMode();
    Test.UTContext.Clock.AdvanceTimeBySeconds(10);

    Test.EntityExecutionContextTestUtilityObj.ExecuteEntityProcessor(
        L"SP1",
        [&](EntityExecutionContext & base)
    { 
        auto & context = base.As<FailoverUnitEntityExecutionContext>();
        Test.GetFT(L"SP1").CheckReconfigurationProgressAndHealthReportStatus(context);
    });

    Test.ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::ReconfigurationStuckWarning, L"SP1", 1, 1);

    VerifyHealthReportDescriptor(reason, replicaCount);

    Test.StateItemHelpers.HealthHelper.Reset();
}

void TestStateMachine_ReconfigurationHealthReport::VerifyHealthReportDescriptor(ReconfigurationProgressStages::Enum reason, int replicaCount)
{
    auto reportInfo = Test.StateItemHelpers.HealthHelper.GetLastReplicaHealthEvent();
    try
    {
        ReconfigurationStuckHealthReportDescriptor const & desc = dynamic_cast<ReconfigurationStuckHealthReportDescriptor const &>(reportInfo.Descriptor);
        Verify::AreEqual(reason, desc.ReconfigurationStuckReason);
        if (replicaCount > -1)
        {
            Verify::AreEqual(replicaCount, desc.Test_GetReplicaCount());
        }
    }
    catch (const std::bad_cast &)
    {
        Verify::Fail(L"Health Report Descriptor of has an unexpected type.");
    }
}

void TestStateMachine_ReconfigurationHealthReport::ValidateClearHealthEvent()
{
    Test.ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::ClearReconfigurationStuckWarning, L"SP1", 1, 1);
}


namespace StateMachine
{

namespace TestStateMachine_ReconfigurationHealthReportSuite
{
struct Cases : TestStateMachine_ReconfigurationHealthReport
{
    void Phase4_ReplicatorRemovePendingHealthReportTest();
    void Phase4_ReplicaMessageStateRAReplyPendingHealthReportTest();
    void Phase4_ReplicaMessageStateRAReplyPendingInBuildHealthReportTest();
    void Phase4_LocalReplicaNotRepliedHealthReportTest();
    void Phase4_ClearReconfigurationStuckWarningHealthReportTest();
    void Phase3_UpReadyReplicasWaitingHealthReportTest();
    void Phase3_PcBelowReadQuorumHealthReportTest();
    void Phase3_ClearReconfigurationStuckWarningHealthReportTest();
    void Phase2_CatchupStuckWarningHealthReportTest();
    void Phase2_ClearReconfigurationStuckWarningHealthReportTest();
    void Phase1_DataLossReconfigurationStuckWarningHealthReportTest();
    void Phase1_DataLossExchangeReconfigurationStuckWarningHealthReportTest();
    void Phase1_GetLSNPendingNotExpiredReconfigurationStuckTest();
    void Phase1_GetLSNPendingReconfigurationStuckTest();
    void Phase1_GetLSNPendingIBReconfigurationStuckTest();
    void Phase1_GetLSNPendingSBReconfigurationStuckTest();
    void Phase1_GetLSNPendingDDReconfigurationStuckTest();
    void Phase1_ClearReportGetLSNCompleteTest();
    void Phase1_ClearReportGetLSNCompleteChangeConfigurationTest();
    void Phase1_ClearReportCloseReplicaTest();
    void Phase0_DemoteStuckReportTest();
    void Phase0_ClearDemoteStuckReportTest();
    void TestUpdateHealthReportGeneration_Phase1_WaitingForReadQuorum();
};

void Cases::Phase4_ReplicatorRemovePendingHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase4_Activate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [S/S/S RD U N F 2:1] [P/S/S RD D N R 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase4_UpReadyReplicasActivated);
}

void Cases::Phase4_ReplicaMessageStateRAReplyPendingHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase4_Activate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [S/S/S RD U N F 2:1] [P/S/S RD U RA F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase4_UpReadyReplicasPending);
}

void Cases::Phase4_ReplicaMessageStateRAReplyPendingInBuildHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase4_Activate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [S/S/S RD U N F 2:1] [P/S/S IB U RA F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase4_ReplicaStuckIB);
}

void Cases::Phase4_LocalReplicaNotRepliedHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase4_Activate 411/422/422 1:1 CM [S/P/P RD U RAP F 1:1] [S/S/S RD U N F 2:1] [P/S/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase4_LocalReplicaNotReplied);
}

void Cases::Phase4_ClearReconfigurationStuckWarningHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase4_Activate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [S/S/S RD U N F 2:1] [P/S/S RD U RA F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase4_UpReadyReplicasPending);

    Test.ProcessRemoteRAMessageAndDrain<MessageType::ActivateReply>(3, L"SP1", L"411/422 [P/S RD U 3:1] Success");

    ValidateClearHealthEvent();
}

void Cases::Phase3_UpReadyReplicasWaitingHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase3_Deactivate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [S/S/S RD U N F 2:1] [P/S/S RD U RA F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase3_WaitingForReplicas);
}

void Cases::Phase3_PcBelowReadQuorumHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase3_Deactivate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [S/S/S RD U RA F 2:1] [P/S/S RD U RA F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase3_PCBelowReadQuorum);
}


void Cases::Phase3_ClearReconfigurationStuckWarningHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase3_Deactivate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [S/S/S RD U N F 2:1] [P/S/S RD U RA F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase3_WaitingForReplicas);

    Test.ProcessRemoteRAMessageAndDrain<MessageType::DeactivateReply>(3, L"SP1", L"411/422 [P/S RD U 3:1] Success");

    ValidateClearHealthEvent();
}

void Cases::Phase2_CatchupStuckWarningHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase2_Catchup 411/422/422 1:1 CM [S/N/P RD U N F 1:1] [S/N/S RD U N F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase2_NoReplyFromRap);
}

void Cases::Phase2_ClearReconfigurationStuckWarningHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase2_Catchup 411/422/422 1:1 CM [S/N/P RD U N F 1:1] [S/N/S RD U N F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase2_NoReplyFromRap);

    Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [S/P RD U 1:1] [S/S RD U 2:1] [P/S RD U 3:1] Success C");

    ValidateClearHealthEvent();
}

void Cases::Phase1_DataLossReconfigurationStuckWarningHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S DD D N F 2:1] [S/N/S DD D N F 3:1] [S/N/S DD D N F 4:1] [P/N/S DD D N F 5:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_DataLoss);
}

void Cases::Phase1_DataLossExchangeReconfigurationStuckWarningHealthReportTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/511/511 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S RD U RA F 2:1 1 1] [S/N/S DD D N F 3:1] [S/N/S DD D N F 4:1] [P/N/S DD D N F 5:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_DataLoss);
}

void Cases::Phase1_GetLSNPendingNotExpiredReconfigurationStuckTest()
{
    Test.UTContext.Config.RemoteReplicaProgressQueryWaitDurationEntry.Test_SetValue(TimeSpan::FromSeconds(50));

    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S RD D N F 2:1] [P/N/S RD D N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);
}

void Cases::Phase1_GetLSNPendingReconfigurationStuckTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S RD U RA F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);
}

void Cases::Phase1_GetLSNPendingIBReconfigurationStuckTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S IB U RA F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);
}

void Cases::Phase1_GetLSNPendingSBReconfigurationStuckTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S SB D RA F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);
}

void Cases::Phase1_GetLSNPendingDDReconfigurationStuckTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S DD D N F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);
}


void Cases::Phase1_ClearReportGetLSNCompleteTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S RD U N F 2:1] [P/N/S RD U RA F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);

    Test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(3, L"SP1", L"411/422 [P/S RD U 3:1 1 1] Success");

    ValidateClearHealthEvent();
}

void Cases::Phase1_ClearReportGetLSNCompleteChangeConfigurationTest()
{
    auto & test = Test;
    test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S RD U RA F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);

    test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(2, L"SP1", L"411/422 [S/S RD U 2:1 1 2] Success");

    ValidateClearHealthEvent();
}

void Cases::Phase1_ClearReportCloseReplicaTest()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S RD U N F 2:1] [P/N/S RD U N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum);

    Test.EntityExecutionContextTestUtilityObj.ExecuteEntityProcessor(
        L"SP1",
        [&](EntityExecutionContext & base)
    {
        auto & context = base.As<FailoverUnitEntityExecutionContext>();
        Test.GetFT(L"SP1").StartCloseLocalReplica(ReplicaCloseMode::Close, ReconfigurationAgent::InvalidNode, context, ActivityDescription::Empty);
    });

    ValidateClearHealthEvent();
}

void Cases::Phase0_DemoteStuckReportTest()
{
    Test.AddFT(L"SP1", L"O Phase0_Demote 411/000/422 {411:0} 1:1 CM [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase0_NoReplyFromRAP);
}

void Cases::Phase0_ClearDemoteStuckReportTest()
{
    Test.AddFT(L"SP1", L"O Phase0_Demote 411/000/422 {411:0} 1:1 CMBN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase0_NoReplyFromRAP);

    Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1] [P/S RD U 1:1] [S/P RD U 2:1] [S/S DD D 3:1] Success C");

    ValidateClearHealthEvent();
}

void Cases::TestUpdateHealthReportGeneration_Phase1_WaitingForReadQuorum()
{
    Test.AddFT(L"SP1", L"O Phase1_GetLSN 411/422/422 1:1 CM [S/N/P RD U N F 1:1 1 1] [S/N/S RD U RA F 2:1] [P/N/S RD U RA F 3:1] [S/N/S RD U RA F 4:1] [S/N/S RD U RA F 5:1]");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum, 4);

    Test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(3, L"SP1", L"411/422 [P/S RD U 3:1 1 1] Success");

    ExecuteReconfigurationCheckAndVerifyHealthReportIsWarning(ReconfigurationProgressStages::Phase1_WaitingForReadQuorum, 3);

    Test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(4, L"SP1", L"411/422 [S/S RD U 4:1 1 1] Success");

    ValidateClearHealthEvent();
}


static const boost::ut::suite<"StateMachine/TestStateMachine_ReconfigurationHealthReportSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase4_ReplicatorRemovePendingHealthReportTest"_test = [] { Cases().Phase4_ReplicatorRemovePendingHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase4_ReplicaMessageStateRAReplyPendingHealthReportTest"_test = [] { Cases().Phase4_ReplicaMessageStateRAReplyPendingHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase4_ReplicaMessageStateRAReplyPendingInBuildHealthReportTest"_test = [] { Cases().Phase4_ReplicaMessageStateRAReplyPendingInBuildHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase4_LocalReplicaNotRepliedHealthReportTest"_test = [] { Cases().Phase4_LocalReplicaNotRepliedHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase4_ClearReconfigurationStuckWarningHealthReportTest"_test = [] { Cases().Phase4_ClearReconfigurationStuckWarningHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase3_UpReadyReplicasWaitingHealthReportTest"_test = [] { Cases().Phase3_UpReadyReplicasWaitingHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase3_PcBelowReadQuorumHealthReportTest"_test = [] { Cases().Phase3_PcBelowReadQuorumHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase3_ClearReconfigurationStuckWarningHealthReportTest"_test = [] { Cases().Phase3_ClearReconfigurationStuckWarningHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase2_CatchupStuckWarningHealthReportTest"_test = [] { Cases().Phase2_CatchupStuckWarningHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase2_ClearReconfigurationStuckWarningHealthReportTest"_test = [] { Cases().Phase2_ClearReconfigurationStuckWarningHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_DataLossReconfigurationStuckWarningHealthReportTest"_test = [] { Cases().Phase1_DataLossReconfigurationStuckWarningHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_DataLossExchangeReconfigurationStuckWarningHealthReportTest"_test = [] { Cases().Phase1_DataLossExchangeReconfigurationStuckWarningHealthReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_GetLSNPendingNotExpiredReconfigurationStuckTest"_test = [] { Cases().Phase1_GetLSNPendingNotExpiredReconfigurationStuckTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_GetLSNPendingReconfigurationStuckTest"_test = [] { Cases().Phase1_GetLSNPendingReconfigurationStuckTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_GetLSNPendingIBReconfigurationStuckTest"_test = [] { Cases().Phase1_GetLSNPendingIBReconfigurationStuckTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_GetLSNPendingSBReconfigurationStuckTest"_test = [] { Cases().Phase1_GetLSNPendingSBReconfigurationStuckTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_GetLSNPendingDDReconfigurationStuckTest"_test = [] { Cases().Phase1_GetLSNPendingDDReconfigurationStuckTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_ClearReportGetLSNCompleteTest"_test = [] { Cases().Phase1_ClearReportGetLSNCompleteTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_ClearReportGetLSNCompleteChangeConfigurationTest"_test = [] { Cases().Phase1_ClearReportGetLSNCompleteChangeConfigurationTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase1_ClearReportCloseReplicaTest"_test = [] { Cases().Phase1_ClearReportCloseReplicaTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase0_DemoteStuckReportTest"_test = [] { Cases().Phase0_DemoteStuckReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/Phase0_ClearDemoteStuckReportTest"_test = [] { Cases().Phase0_ClearDemoteStuckReportTest(); };
    "StateMachine/TestStateMachine_ReconfigurationHealthReportSuite/TestUpdateHealthReportGeneration_Phase1_WaitingForReadQuorum"_test = [] { Cases().TestUpdateHealthReportGeneration_Phase1_WaitingForReadQuorum(); };
};
}


}
