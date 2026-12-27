// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <iostream>
#include "Common/Config.h"
#include "Common/FormatHandler.h"
#include "Common/ConfigEntry.h"
#include "Common/Stopwatch.h"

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

class TestStateMachine_NodeActivateDeactivate
{
protected:
    TestStateMachine_NodeActivateDeactivate() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_NodeActivateDeactivate() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();
public:
    template<MessageType::Enum T, MessageType::Enum TReply>
    void StalenessCheckHelper(wstring const & message, bool isFmm)
    {
        scenarioTest_->ActivateNode(4);
        SetupFTsForActivationNoOpScenario();

        scenarioTest_->ProcessFMMessageAndDrain<T>(message);

        scenarioTest_->ValidateNodeIsActivated(4);
        ValidateFTsForActivationNoOpScenario();

        // The caller passes in 3 as the activation sequence number
        if (isFmm)
        {
            scenarioTest_->ValidateFmmMessage<TReply>(L"3");
        }
        else
        {
            scenarioTest_->ValidateFMMessage<TReply>(L"3");
        }
    }

protected:
    void DeactivateTerminatesHostTestHelper(bool isFmm);

    void ActivateCancelsPreviousRunningDeactivateTestHelper(bool isFmm);

    void NodeUpAckActivatesBothTestHelper(bool isFmm);

    void SetTerminateDurationToZero()
    {
        scenarioTest_->UTContext.Config.NodeDeactivationMaxReplicaCloseDuration = TimeSpan::FromSeconds(0);
    }

    void AddOpenFT(wstring const & shortName)
    {
        scenarioTest_->AddFT(shortName, L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]");
    }

    void AddDownFT(wstring const & shortName)
    {
        scenarioTest_->AddFT(shortName, L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
    }

    void SetupFTsForActivationNoOpScenario()
    {
        scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]");
        scenarioTest_->AddFT(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]");
        scenarioTest_->AddFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
    }

    void ValidateFTsForActivationNoOpScenario()
    {
        scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]");
        scenarioTest_->ValidateFT(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]");
        scenarioTest_->ValidateFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
    }

    void ValidateActivateDeactivateMessageWasNoOp()
    {
        ValidateFTsForActivationNoOpScenario();
        scenarioTest_->ValidateNoMessages();
    }

    void SetupForNodeUpAckTest(bool addFT)
    {
        scenarioTest_->SetNodeUpAckProcessed(false, false);
        scenarioTest_->SetNodeActivationState(false, 1);

        if (addFT)
        {
            AddDownFT(L"SP1");
            AddDownFT(L"FM");
        }
    }

    FailoverUnit & GetFM()
    {
        return scenarioTest_->GetFT(L"FM");
    }

    FailoverUnit & GetOtherFT()
    {
        return scenarioTest_->GetFT(L"SP1");
    }

    void VerifyIsUp(bool expected, FailoverUnit& ft)
    {
        Verify::AreEqual(expected, ft.LocalReplica.IsUp, wformatString("IsUp"));
    }

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_NodeActivateDeactivate::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();
    return true;
}

bool TestStateMachine_NodeActivateDeactivate::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

void TestStateMachine_NodeActivateDeactivate::DeactivateTerminatesHostTestHelper(bool isFmm)
{
    SetTerminateDurationToZero();

    auto shortName = isFmm ? L"FM" : L"SP1";
    auto message = wformatString("3 {0}", isFmm);

    AddOpenFT(shortName);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(message);

    scenarioTest_->FireNodeDeactivationProgressCheckTimer(isFmm);

    scenarioTest_->ValidateTerminateCall(shortName);
}

void TestStateMachine_NodeActivateDeactivate::ActivateCancelsPreviousRunningDeactivateTestHelper(bool isFmm)
{
    auto shortName = isFmm ? L"FM" : L"SP1";
    auto deactivateRequest = wformatString("3 {0}", isFmm);
    auto activateRequest = wformatString("4 {0}", isFmm);

    AddOpenFT(shortName);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(deactivateRequest);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(activateRequest);

    scenarioTest_->ValidateNodeDeactivationProgressCheckNotRunning(isFmm);
}

void TestStateMachine_NodeActivateDeactivate::NodeUpAckActivatesBothTestHelper(bool isFmm)
{
    scenarioTest_->SetNodeActivationState(false, 1);
    scenarioTest_->SetNodeUpAckProcessed(false, false);
    scenarioTest_->ProcessNodeUpAck(L"true 2", isFmm);
    scenarioTest_->ValidateNodeActivationState(true, 2);
}

namespace StateMachine
{

namespace TestStateMachine_NodeActivateDeactivateSuite
{
struct Cases : TestStateMachine_NodeActivateDeactivate
{
    void StaleActivateRequestSendsReply_FM();
    void StaleActivateRequestSendsReply_Fmm();
    void ActivateIsIgnoredUntilNodeIsReady1();
    void ActivateIsIgnoredUntilNodeIsReady2();
    void DeactivateIsIgnoredUntilNodeIsReady1();
    void DeactivateIsIgnoredUntilNodeIsReady2();
    void ActivationDeactivationSanityTest();
    void ActivateReopensAfterClosingDueToDeactivate();
    void ActivateDoesNotReopensAfterClosingDueToUpgrade();
    void ActivateDoesNotReopensAfterClosingDueToRuntimeDown();
    void ActivateReopensAfterClosingDueToAppHostDown();
    void ActivateDoesNotReopensAfterClosingDueToDrop();
    void ActivateReopensDeactivatedReplicas();
    void DeactivateForReplicasThatAreBeingOpenedSanityTest();
    void DeactivateForReplicasThatAreBeingReopenedSanityTest();
    void ActivateActivatesFromBoth_FM();
    void ActivateActivatesONlyFM_FMM();
    void DeactivateDeactivatesOnlySender_FM();
    void DeactivateDeactivatesOnlySender_Fmm();
    void DeactivateTerminatesHost();
    void CloseIsHandledWithDeactivateInProgress();
    void AppHostDownForDropping();
    void ActivateCancelsPreviousRunningDeactivate_FM();
    void ActivateCancelsPreviousRunningDeactivate_FMM();
    void DeactivateWithHigherInstanceWhilePreviousDeactivateIsPending();
    void ActivateWithHigherInstanceWhilePreviousActivateIsPending();
    void NodeUpAck_DelayedIsStale();
    void NodeUpAck_DelayedIsNotStale();
    void NodeUpAckAlreadyProcessed_StillUpdatesIfActivate();
    void NodeUpAckAlreadyProcessed_DoesNotUpdateIfDeactivate();
    void NodeUpAckWithFmActivatedActivatesBoth();
    void NodeUpAckWithFmmActivatedActivatesBoth();
    void NodeUpAckWithFmDeactivatedDeactivatesOnlyOne();
    void NodeUpAckWithFmmDeactivatedDeactivatesOnlyFmm();
};

void Cases::StaleActivateRequestSendsReply_FM()
{
    StalenessCheckHelper<MessageType::NodeActivateRequest, MessageType::NodeActivateReply>(L"3 false", false);
}

void Cases::StaleActivateRequestSendsReply_Fmm()
{
    StalenessCheckHelper<MessageType::NodeActivateRequest, MessageType::NodeActivateReply>(L"3 true", true);
}

void Cases::ActivateIsIgnoredUntilNodeIsReady1()
{
    // Node is initially deactivated and node up ack from fmm has not arrived
    // send activate message from fmm and it should be ignored
    scenarioTest_->DeactivateNode(2);
    scenarioTest_->SetNodeUpAckFromFmmProcessed(false);
    SetupFTsForActivationNoOpScenario();

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 true");

    ValidateActivateDeactivateMessageWasNoOp();
    scenarioTest_->ValidateNodeIsDeactivated(2);
}

void Cases::ActivateIsIgnoredUntilNodeIsReady2()
{
    scenarioTest_->DeactivateNode(2);
    scenarioTest_->SetNodeUpAckFromFMProcessed(false);
    SetupFTsForActivationNoOpScenario();

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");

    ValidateActivateDeactivateMessageWasNoOp();
    scenarioTest_->ValidateNodeIsDeactivated(2);
}

void Cases::DeactivateIsIgnoredUntilNodeIsReady1()
{
    scenarioTest_->ActivateNode(2);
    scenarioTest_->SetNodeUpAckFromFmmProcessed(false);
    SetupFTsForActivationNoOpScenario();

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 true");

    ValidateActivateDeactivateMessageWasNoOp();
    scenarioTest_->ValidateNodeIsActivated(2);
}

void Cases::DeactivateIsIgnoredUntilNodeIsReady2()
{
    scenarioTest_->ActivateNode(2);
    scenarioTest_->SetNodeUpAckFromFMProcessed(false);
    SetupFTsForActivationNoOpScenario();

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");

    ValidateActivateDeactivateMessageWasNoOp();
    scenarioTest_->ValidateNodeIsActivated(2);
}

void Cases::ActivationDeactivationSanityTest()
{
    scenarioTest_->DeactivateNode(3);

    // activating node should succeed
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"4 false");
    scenarioTest_->ValidateNodeActivationState(false, true, 4);
    scenarioTest_->ValidateFMMessage<MessageType::NodeActivateReply>(L"4");

    scenarioTest_->ResetAll();

    // deactivating node should succeed
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"5 false");
    scenarioTest_->ValidateNodeActivationState(false, false, 5);
    scenarioTest_->ValidateFMMessage<MessageType::NodeDeactivateReply>(L"5");
}

void Cases::ActivateReopensAfterClosingDueToDeactivate()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"2 false");

    scenarioTest_->ResetAll();

    // At this time ReplicaClose has been sent to replica
    // Let the node get activated now
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    // ReplicaCloseReply
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    // FT should be reopened
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 SI [N/N/P SB U N F 1:2]");
}

void Cases::ActivateDoesNotReopensAfterClosingDueToUpgrade()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 ACMHc [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessage<MessageType::NodeDeactivateRequest>(L"2 false");

    scenarioTest_->ResetAll();

    // At this time ReplicaClose has been sent to replica
    // Let the node get activated now
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    // ReplicaCloseReply
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    // FT should be marked as down
    // Upgrade will reopen
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 1 I [N/N/P SB D N F 1:1]");
}

void Cases::ActivateDoesNotReopensAfterClosingDueToRuntimeDown()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->DeactivateNode(2);

    scenarioTest_->ProcessRuntimeClosedAndDrain(L"SP1");

    // At this time ReplicaClose has been sent to replica
    // Let the node get activated now
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    // ReplicaCloseReply
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    // FT should be marked as down
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 1 I [N/N/P SB D N F 1:1]");
}

void Cases::ActivateReopensAfterClosingDueToAppHostDown()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->DeactivateNode(2);

    scenarioTest_->ProcessAppHostClosedAndDrain(L"SP1");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    // FT should be reopened
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 SI [N/N/P SB U N F 1:2]");
}

void Cases::ActivateDoesNotReopensAfterClosingDueToDrop()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->DeactivateNode(2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SP1", L"000/411 [N/P RD U 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    // FT should be closed
    scenarioTest_->ValidateFT(L"SP1", L"C None 000/000/411 1:1 LP");
}

void Cases::ActivateReopensDeactivatedReplicas()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 1 - [N/N/P SB D N F 1:1]");

    scenarioTest_->DeactivateNode(2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2]");
}

void Cases::DeactivateForReplicasThatAreBeingOpenedSanityTest()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 MS [N/N/P IC U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    // replica close should be marked
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 MHn [N/N/P IC U N F 1:1]");
}

void Cases::DeactivateForReplicasThatAreBeingReopenedSanityTest()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:2 1 SM [N/N/P SB U N F 1:2]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");
    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(L"SP1", L"000/411 [N/P SB U 1:2] Success -");

    // replica close should be marked
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 MHn [N/N/P SB U N F 1:2]");

    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:2] Success -");
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 2 I [N/N/P SB D N F 1:2]");
}

void Cases::ActivateActivatesFromBoth_FM()
{
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 true");

    // Activate from FM
    scenarioTest_->ResetAll();
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"4 false");
    scenarioTest_->ValidateNodeActivationState(true, 4);

    scenarioTest_->ValidateNoFmmMessages();
}

void Cases::ActivateActivatesONlyFM_FMM()
{
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 true");

    // Activate from FM
    scenarioTest_->ResetAll();
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"4 true");
    scenarioTest_->ValidateNodeActivationState(true, true, 4);
    scenarioTest_->ValidateNodeActivationState(false, false, 3);

    scenarioTest_->ValidateNoFMMessages();
}

void Cases::DeactivateDeactivatesOnlySender_FM()
{
    scenarioTest_->SetNodeActivationState(true, 2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");

    scenarioTest_->ValidateNodeActivationState(false, false, 3);
    scenarioTest_->ValidateNodeActivationState(true, true, 2);

    scenarioTest_->ValidateNoFmmMessages();
}

void Cases::DeactivateDeactivatesOnlySender_Fmm()
{
    scenarioTest_->SetNodeActivationState(true, 2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 true");

    scenarioTest_->ValidateNodeActivationState(false, true, 2);
    scenarioTest_->ValidateNodeActivationState(true, false, 3);

    scenarioTest_->ValidateNoFMMessages();
}

void Cases::DeactivateTerminatesHost()
{
    DeactivateTerminatesHostTestHelper(false);
}

void Cases::CloseIsHandledWithDeactivateInProgress()
{
    AddOpenFT(L"SP1");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");
}

void Cases::AppHostDownForDropping()
{
    AddOpenFT(L"SP1");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");
}

void Cases::ActivateCancelsPreviousRunningDeactivate_FM()
{
    ActivateCancelsPreviousRunningDeactivateTestHelper(false);
}

void Cases::ActivateCancelsPreviousRunningDeactivate_FMM()
{
    ActivateCancelsPreviousRunningDeactivateTestHelper(true);
}

void Cases::DeactivateWithHigherInstanceWhilePreviousDeactivateIsPending()
{
    AddOpenFT(L"SP1");

    scenarioTest_->ProcessFMMessage<MessageType::NodeDeactivateRequest>(L"3 false");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"4 false");

    Verify::IsTrue(scenarioTest_->RA.NodeStateObj.GetNodeDeactivationState(FailoverManagerId(false)).Test_GetAsyncOp() != nullptr, L"Deactivation check should be running");
}

void Cases::ActivateWithHigherInstanceWhilePreviousActivateIsPending()
{
    AddDownFT(L"SP1");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"3 false");

    scenarioTest_->ResetAll();
    scenarioTest_->ProcessFMMessage<MessageType::NodeActivateRequest>(L"4 false");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"5 false");

    auto & ft = scenarioTest_->GetFT(L"SP1");
    Verify::IsTrue(ft.LocalReplica.IsUp, L"Replica not up");
}

void Cases::NodeUpAck_DelayedIsStale()
{
    SetupForNodeUpAckTest(true);
    
    // Process FM activated with higher instance
    // That should not open 
    // THen process FMM deactivated with lower instance
    // That should actually open as FM has been applied
    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 3", false);
    
    VerifyIsUp(false, GetFM());

    scenarioTest_->ProcessNodeUpAckAndDrain(L"false 1", true);

    VerifyIsUp(true, GetFM());
}

void Cases::NodeUpAck_DelayedIsNotStale()
{
    SetupForNodeUpAckTest(true);

    // Process FM activated with higher instance
    // That should not open 
    // THen process FMM deactivated with lower instance
    // That should actually open as FM has been applied
    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 3", false);

    VerifyIsUp(false, GetFM());

    scenarioTest_->ProcessNodeUpAckAndDrain(L"false 4", true);

    VerifyIsUp(false, GetFM());
}

void Cases::NodeUpAckAlreadyProcessed_StillUpdatesIfActivate()
{
    SetupForNodeUpAckTest(true);

    scenarioTest_->ProcessNodeUpAckAndDrain(L"false 2", true);

    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 3", false);

    VerifyIsUp(true, GetFM());
}

void Cases::NodeUpAckAlreadyProcessed_DoesNotUpdateIfDeactivate()
{
    SetupForNodeUpAckTest(true);

    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2", true);

    scenarioTest_->ProcessNodeUpAckAndDrain(L"false 3", false);

    VerifyIsUp(true, GetFM());
}

void Cases::NodeUpAckWithFmActivatedActivatesBoth()
{
    NodeUpAckActivatesBothTestHelper(false);
}

void Cases::NodeUpAckWithFmmActivatedActivatesBoth()
{
    scenarioTest_->SetNodeActivationState(false, 1);
    scenarioTest_->SetNodeUpAckProcessed(false, false);
    scenarioTest_->ProcessNodeUpAck(L"true 2", true);
    scenarioTest_->ValidateNodeActivationState(true, true, 2);
    scenarioTest_->ValidateNodeActivationState(false, false, 1);
}

void Cases::NodeUpAckWithFmDeactivatedDeactivatesOnlyOne()
{
    SetupForNodeUpAckTest(false);
    scenarioTest_->ProcessNodeUpAck(L"false 2", false);
    scenarioTest_->ValidateNodeActivationState(false, false, 2);
    scenarioTest_->ValidateNodeActivationState(true, false, 1);
}

void Cases::NodeUpAckWithFmmDeactivatedDeactivatesOnlyFmm()
{
    SetupForNodeUpAckTest(false);
    scenarioTest_->ProcessNodeUpAck(L"false 2", true);
    scenarioTest_->ValidateNodeActivationState(false, false, 1);
    scenarioTest_->ValidateNodeActivationState(true, false, 2);
}

static const boost::ut::suite<"StateMachine/TestStateMachine_NodeActivateDeactivateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/StaleActivateRequestSendsReply_FM"_test = [] { Cases().StaleActivateRequestSendsReply_FM(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/StaleActivateRequestSendsReply_Fmm"_test = [] { Cases().StaleActivateRequestSendsReply_Fmm(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateIsIgnoredUntilNodeIsReady1"_test = [] { Cases().ActivateIsIgnoredUntilNodeIsReady1(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateIsIgnoredUntilNodeIsReady2"_test = [] { Cases().ActivateIsIgnoredUntilNodeIsReady2(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateIsIgnoredUntilNodeIsReady1"_test = [] { Cases().DeactivateIsIgnoredUntilNodeIsReady1(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateIsIgnoredUntilNodeIsReady2"_test = [] { Cases().DeactivateIsIgnoredUntilNodeIsReady2(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivationDeactivationSanityTest"_test = [] { Cases().ActivationDeactivationSanityTest(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateReopensAfterClosingDueToDeactivate"_test = [] { Cases().ActivateReopensAfterClosingDueToDeactivate(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateDoesNotReopensAfterClosingDueToUpgrade"_test = [] { Cases().ActivateDoesNotReopensAfterClosingDueToUpgrade(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateDoesNotReopensAfterClosingDueToRuntimeDown"_test = [] { Cases().ActivateDoesNotReopensAfterClosingDueToRuntimeDown(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateReopensAfterClosingDueToAppHostDown"_test = [] { Cases().ActivateReopensAfterClosingDueToAppHostDown(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateDoesNotReopensAfterClosingDueToDrop"_test = [] { Cases().ActivateDoesNotReopensAfterClosingDueToDrop(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateReopensDeactivatedReplicas"_test = [] { Cases().ActivateReopensDeactivatedReplicas(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateForReplicasThatAreBeingOpenedSanityTest"_test = [] { Cases().DeactivateForReplicasThatAreBeingOpenedSanityTest(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateForReplicasThatAreBeingReopenedSanityTest"_test = [] { Cases().DeactivateForReplicasThatAreBeingReopenedSanityTest(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateActivatesFromBoth_FM"_test = [] { Cases().ActivateActivatesFromBoth_FM(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateActivatesONlyFM_FMM"_test = [] { Cases().ActivateActivatesONlyFM_FMM(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateDeactivatesOnlySender_FM"_test = [] { Cases().DeactivateDeactivatesOnlySender_FM(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateDeactivatesOnlySender_Fmm"_test = [] { Cases().DeactivateDeactivatesOnlySender_Fmm(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateTerminatesHost"_test = [] { Cases().DeactivateTerminatesHost(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/CloseIsHandledWithDeactivateInProgress"_test = [] { Cases().CloseIsHandledWithDeactivateInProgress(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/AppHostDownForDropping"_test = [] { Cases().AppHostDownForDropping(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateCancelsPreviousRunningDeactivate_FM"_test = [] { Cases().ActivateCancelsPreviousRunningDeactivate_FM(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateCancelsPreviousRunningDeactivate_FMM"_test = [] { Cases().ActivateCancelsPreviousRunningDeactivate_FMM(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/DeactivateWithHigherInstanceWhilePreviousDeactivateIsPending"_test = [] { Cases().DeactivateWithHigherInstanceWhilePreviousDeactivateIsPending(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/ActivateWithHigherInstanceWhilePreviousActivateIsPending"_test = [] { Cases().ActivateWithHigherInstanceWhilePreviousActivateIsPending(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAck_DelayedIsStale"_test = [] { Cases().NodeUpAck_DelayedIsStale(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAck_DelayedIsNotStale"_test = [] { Cases().NodeUpAck_DelayedIsNotStale(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAckAlreadyProcessed_StillUpdatesIfActivate"_test = [] { Cases().NodeUpAckAlreadyProcessed_StillUpdatesIfActivate(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAckAlreadyProcessed_DoesNotUpdateIfDeactivate"_test = [] { Cases().NodeUpAckAlreadyProcessed_DoesNotUpdateIfDeactivate(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAckWithFmActivatedActivatesBoth"_test = [] { Cases().NodeUpAckWithFmActivatedActivatesBoth(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAckWithFmmActivatedActivatesBoth"_test = [] { Cases().NodeUpAckWithFmmActivatedActivatesBoth(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAckWithFmDeactivatedDeactivatesOnlyOne"_test = [] { Cases().NodeUpAckWithFmDeactivatedDeactivatesOnlyOne(); };
    "StateMachine/TestStateMachine_NodeActivateDeactivateSuite/NodeUpAckWithFmmDeactivatedDeactivatesOnlyFmm"_test = [] { Cases().NodeUpAckWithFmmDeactivatedDeactivatesOnlyFmm(); };
};
}


}
