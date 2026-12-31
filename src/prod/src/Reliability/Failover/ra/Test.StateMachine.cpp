// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ScenarioTypes.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::Upgrade;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;

namespace JobItemType
{
    enum Enum
    {
        Dropped = 0,
        ReadOnly = 1,
        ReadWrite = 2,
    };
}

#pragma region ReplicaUp
class TestStateMachine_ReplicaUp
{
protected:
    TestStateMachine_ReplicaUp() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_ReplicaUp() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void DroppedFTTestHelper(std::wstring const & ft, std::wstring const & replicaUpReply);

    ScenarioTest & GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_ReplicaUp::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();
    return true;
}

bool TestStateMachine_ReplicaUp::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_ReplicaUp::DroppedFTTestHelper(std::wstring const & ft, std::wstring const & replicaUpReply)
{
    // FT was closed and sent by RA in dropped list
    GetScenarioTest().AddFT(ft, L"C None 000/000/411 1:1 -");

    // FM can send in either
    GetScenarioTest().ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(replicaUpReply);

    GetScenarioTest().ValidateFT(ft, L"C None 000/000/411 1:1 L");
}

namespace StateMachine
{

namespace TestStateMachine_ReplicaUpSuite
{
struct Cases : TestStateMachine_ReplicaUp
{
    void FTClearReplicaUpReplyPendingOnDeleteReplica();
    void FTClearReplicaUpReplyPendingOnDoReconfiguration();
};

void Cases::FTClearReplicaUpReplyPendingOnDeleteReplica()
{
    // On receiving the DeleteReplica message with the same instance id (restarted replica),
    // the ReplicaUpReplyPending flag should get cleared since the FM knows about this instance
    // of the replica, defect#: 1226155

    GetScenarioTest().AddFT(L"SP1", L"O None 000/000/411 1:2 CMK [N/N/P SB U N F 1:2]");

    GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SP1", L"000/411 [N/P RD U 1:2]");

    GetScenarioTest().ValidateFT(L"SP1", L"O None 000/000/411 1:2 CMHlL [N/N/P ID U N F 1:2]");
}

void Cases::FTClearReplicaUpReplyPendingOnDoReconfiguration()
{
    // On receiving the DoReconfiguration message with the same instance id (restarted replica),
    // the ReplicaUpReplyPending flag should get cleared since the FM knows about this instance
    // of the replica

    GetScenarioTest().AddFT(L"SP1", L"O None 000/000/411 1:2 CMK [N/N/P SB U N F 1:2]");

    GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/422 [P/P RD U 1:2]");

    GetScenarioTest().ValidateFT(L"SP1", L"O Phase1_GetLSN 411/000/422 {411:0} 1:2 CMN [P/N/P SB U RAP F 1:2]");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ReplicaUpSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReplicaUpSuite/FTClearReplicaUpReplyPendingOnDeleteReplica"_test = [] { Cases().FTClearReplicaUpReplyPendingOnDeleteReplica(); };
    "StateMachine/TestStateMachine_ReplicaUpSuite/FTClearReplicaUpReplyPendingOnDoReconfiguration"_test = [] { Cases().FTClearReplicaUpReplyPendingOnDoReconfiguration(); };
};
}

}

#pragma endregion

#pragma region Health

class TestStateMachine_Health
{
protected:
    TestStateMachine_Health() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_Health() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    // the message has to have replica id = 1 and instance id = 3
    template<MessageType::Enum IncomingMessage>
    void ReplicaCreateReportsHealthTestHelper(std::wstring const & ftShortName, std::wstring const & message)
    {
        test_->ProcessFMMessageAndDrain<IncomingMessage>(ftShortName, message);

        test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::OK, ftShortName, 1, 3);

        test_->StateItemHelpers.ResetAll();
    }

    void ReplicaCloseReportsHealthTestHelper(std::wstring const & ftShortName);

    ScenarioTestUPtr test_;
};

bool TestStateMachine_Health::TestSetup()
{
    test_ = ScenarioTest::Create();
    return true;
}

bool TestStateMachine_Health::TestCleanup()
{
    return test_->Cleanup();
}
void TestStateMachine_Health::ReplicaCloseReportsHealthTestHelper(std::wstring const & ftShortName)
{
    test_->AddFT(ftShortName, L"O None 000/000/411 1:1 CMHlL [N/N/N ID U N F 1:1]");

    test_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(ftShortName, L"000/411 [N/N RD U 1:1] Success D");

    test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Close, ftShortName, 1, 1);
    test_->StateItemHelpers.ResetAll();
}

namespace StateMachine
{

namespace TestStateMachine_HealthSuite
{
struct Cases : TestStateMachine_Health
{
    void ReplicaCreateReportsHealth();
    void ReplicaRestartReportsHealth();
    void ReplicaCloseReportsHealth();
    void ReplicaRestartOnServiceTypeRegisteredReportsHealth();
    void ReplicaGoingDownReportsHealth();
    void ReplicaDeleteDoesNotReportHealth();
    void ReplicaRecreateSecondaryDoesNotReportHealth();
    void ReplicaRecreateIdleDoesNotReportHealth();
};

void Cases::ReplicaCreateReportsHealth()
{
    ReplicaCreateReportsHealthTestHelper<MessageType::AddInstance>(L"SL1", L"000/411 [N/N IB U 1:3]");

    ReplicaCreateReportsHealthTestHelper<MessageType::AddPrimary>(L"SP1", L"000/411 [P/P IB U 1:3]");

    ReplicaCreateReportsHealthTestHelper<MessageType::AddPrimary>(L"SV1", L"000/411 [P/P IB U 1:3]");
}

void Cases::ReplicaRestartReportsHealth()
{
    test_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    test_->ProcessRAPMessageAndDrain<MessageType::ReportFault>(L"SP1", L"000/411 [N/P RD U 1:1] transient");

    test_->ResetAll();
    test_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Restart, L"SP1", 1, 2);
}

void Cases::ReplicaCloseReportsHealth()
{
    ReplicaCloseReportsHealthTestHelper(L"SL1");
    ReplicaCloseReportsHealthTestHelper(L"SV1");
    ReplicaCloseReportsHealthTestHelper(L"SP1");
}

void Cases::ReplicaRestartOnServiceTypeRegisteredReportsHealth()
{
    test_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    test_->ProcessAppHostClosedAndDrain(L"SP1");
    test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Close, L"SP1", 1, 1);
    test_->ResetAll();

    // Register service type
    test_->RA.ProcessServiceTypeRegistered(HostingStub::CreateRegistrationHelper(Default::GetInstance().SP1_SP1_STContext));
    test_->DrainJobQueues();

    test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Restart, L"SP1", 1, 2);
}

void Cases::ReplicaGoingDownReportsHealth()
{
    test_->AddFT(L"SP1", L"O None 000/000/411 1:1 ACMHc [N/N/P RD U N F 1:1]");

    test_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/N RD U 1:1] Success D");
    test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Close, L"SP1", 1, 1);
}

void Cases::ReplicaDeleteDoesNotReportHealth()
{
    test_->AddFT(L"SP1", L"C None 000/000/411 1:1 -");

    test_->ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SP1", L"000/411 [N/N DD D 1:1]");
    test_->StateItemHelpers.HealthHelper.ValidateNoReplicaHealthEvent();
}

void Cases::ReplicaRecreateSecondaryDoesNotReportHealth()
{
    test_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/S SB U N F 1:1] [N/N/P RD U N F 2:1]");

    test_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"411/411 [S/S IB U 1:1]");

    test_->DumpFT(L"SP1");
    Verify::IsTrueLogOnError(test_->GetFT(L"SP1").LocalReplicaOpenPending.IsSet, L"OpenPending");
    test_->StateItemHelpers.HealthHelper.ValidateNoReplicaHealthEvent();
}

void Cases::ReplicaRecreateIdleDoesNotReportHealth()
{
    test_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/I SB U N F 1:1]");

    test_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"000/411 [N/I IB U 1:1]");

    test_->DumpFT(L"SP1");
    Verify::IsTrueLogOnError(test_->GetFT(L"SP1").LocalReplicaOpenPending.IsSet, L"OpenPending");
    test_->StateItemHelpers.HealthHelper.ValidateNoReplicaHealthEvent();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_HealthSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_HealthSuite/ReplicaCreateReportsHealth"_test = [] { Cases().ReplicaCreateReportsHealth(); };
    "StateMachine/TestStateMachine_HealthSuite/ReplicaRestartReportsHealth"_test = [] { Cases().ReplicaRestartReportsHealth(); };
    "StateMachine/TestStateMachine_HealthSuite/ReplicaCloseReportsHealth"_test = [] { Cases().ReplicaCloseReportsHealth(); };
    "StateMachine/TestStateMachine_HealthSuite/ReplicaRestartOnServiceTypeRegisteredReportsHealth"_test = [] { Cases().ReplicaRestartOnServiceTypeRegisteredReportsHealth(); };
    "StateMachine/TestStateMachine_HealthSuite/ReplicaGoingDownReportsHealth"_test = [] { Cases().ReplicaGoingDownReportsHealth(); };
    "StateMachine/TestStateMachine_HealthSuite/ReplicaDeleteDoesNotReportHealth"_test = [] { Cases().ReplicaDeleteDoesNotReportHealth(); };
    "StateMachine/TestStateMachine_HealthSuite/ReplicaRecreateSecondaryDoesNotReportHealth"_test = [] { Cases().ReplicaRecreateSecondaryDoesNotReportHealth(); };
    "StateMachine/TestStateMachine_HealthSuite/ReplicaRecreateIdleDoesNotReportHealth"_test = [] { Cases().ReplicaRecreateIdleDoesNotReportHealth(); };
};
}

}

#pragma endregion

#pragma region Upgrade

class TestStateMachine_Upgrade
{
protected:
    TestStateMachine_Upgrade() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_Upgrade() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void UpgradeTargetingNoFTsTestHelper(std::wstring const & upgradeMessage);

    void UpgradeWithReplicaRestartTestHelper(std::wstring const & upgradeMessage);

    void UpgradeWithLowerInstanceDoesNotAffectReplicas(std::wstring const & upgradeMessage);

#pragma region RA Ready tests

    template<MessageType::Enum TMsg>
    void MessageShouldBeDroppedIfRAIsNotReadyTestHelper(std::wstring const & message, bool isFM, bool isFmm)
    {
        scenarioTest_->SetNodeUpAckProcessed(isFM, isFmm);
        scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

        scenarioTest_->ProcessFMMessageAndDrain<TMsg>(message);
        expect(scenarioTest_->RA.UpgradeMessageProcessorObj.Test_UpgradeMap.empty()) << fatal;
    }

    void UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm);

    void CancelShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm);

#pragma endregion

    void FireCloseCompletionCheckTimer(std::uint64_t instanceId);
    void FireDropCompletionCheckTimer(std::uint64_t instanceId);
    void FireReplicaDownCompletionCheckTimer(std::uint64_t instanceId);
    void ValidateUpgradeIsComplete(std::uint64_t instanceId);
    UpgradeMessageProcessor::UpgradeElement const * GetElement(std::uint64_t instanceId);

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_Upgrade::TestSetup()
{
    // Setup all async operations on hosting to complete immediately
    scenarioTest_ = ScenarioTest::Create();

    scenarioTest_->HostingHelper.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();

    // Add additional FT contexts
    // SL2x, SV2x, SP2x with the same info as SL2, SV2 and SP2 except that they are all in service package SP1
    // This is to test the scenario where hosting returns a RuntimeId for restarting replicas
    SingleFTReadContext sl2x = Default::GetInstance().SL2_FTContext;
    sl2x.ShortName = L"SL2x";
    sl2x.STInfo = Default::GetInstance().SL1_SP1_STContext;
    sl2x.STInfo.RuntimeId = L"Runtime2";

    SingleFTReadContext sv2x = Default::GetInstance().SV2_FTContext;
    sv2x.ShortName = L"SV2x";
    sv2x.STInfo = Default::GetInstance().SV1_SP1_STContext;
    sv2x.STInfo.RuntimeId = L"Runtime2";

    SingleFTReadContext sp2x = Default::GetInstance().SP2_FTContext;
    sp2x.ShortName = L"SP2x";
    sp2x.STInfo = Default::GetInstance().SP1_SP1_STContext;
    sp2x.STInfo.RuntimeId = L"Runtime2";

    scenarioTest_->AddFTContext(L"SL2x", sl2x);
    scenarioTest_->AddFTContext(L"SV2x", sv2x);
    scenarioTest_->AddFTContext(L"SP2x", sp2x);

    return true;
}

bool TestStateMachine_Upgrade::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

void TestStateMachine_Upgrade::FireCloseCompletionCheckTimer(std::uint64_t instanceId)
{
    scenarioTest_->FireApplicationUpgradeCloseCompletionCheckTimer(instanceId);
}

void TestStateMachine_Upgrade::FireDropCompletionCheckTimer(std::uint64_t instanceId)
{
    scenarioTest_->FireApplicationUpgradeDropCompletionCheckTimer(instanceId);
}

void TestStateMachine_Upgrade::FireReplicaDownCompletionCheckTimer(std::uint64_t instanceId)
{
    scenarioTest_->FireApplicationUpgradeReplicaDownCompletionCheckTimer(instanceId);
}

UpgradeMessageProcessor::UpgradeElement const * TestStateMachine_Upgrade::GetElement(std::uint64_t instanceId)
{
    return scenarioTest_->GetUpgradeElementForApplicationUpgrade(instanceId);
}

void TestStateMachine_Upgrade::ValidateUpgradeIsComplete(std::uint64_t instanceId)
{
    scenarioTest_->ValidateApplicationUpgradeIsCompleted(instanceId);
}

void TestStateMachine_Upgrade::UpgradeTargetingNoFTsTestHelper(std::wstring const & upgradeMessage)
{
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(upgradeMessage);
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 | ");
    ValidateUpgradeIsComplete(2);
}

void TestStateMachine_Upgrade::UpgradeWithReplicaRestartTestHelper(std::wstring const & upgradeMessage)
{
    // Affect only the runtimes in the first service package
    // The scenario is:
    //   6 replicas. Each of the same service package running at v1
    //   3 are running on Runtime1 and other three on Runtime2
    // Upgrade from v1 -> v2 and only replicas of Runtime1 are affected
    // Validate that version on all 6 is updated to v2
    // Validate that only Runtime1 replicas are closed/restarted
    // Validate the close completion check is retried
    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SL1_SP1_STContext);
    scenarioTest_->AddFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
    scenarioTest_->AddFT(L"SL2x", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
    scenarioTest_->AddFT(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->AddFT(L"SV2x", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->AddFT(L"SP2x", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(upgradeMessage);

    scenarioTest_->ResetAll();

    // This should cause it to resend the messages
    FireCloseCompletionCheckTimer(2);
    scenarioTest_->RequestWorkAndDrain(scenarioTest_->StateItemHelpers.ReplicaCloseRetryHelper);

    scenarioTest_->ResetAll();

    // Send ReplicaCloseReply
    // Replica Down is sent for all non services
    scenarioTest_->ProcessRAPMessage<MessageType::ReplicaCloseReply>(L"SL1", L"000/411 [N/N RD U 1:1] Success -");
    scenarioTest_->ProcessRAPMessage<MessageType::ReplicaCloseReply>(L"SV1", L"000/411 [N/N RD U 1:1] Success -");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/N RD U 1:1] Success -");
    scenarioTest_->ValidateFMMessage<MessageType::ReplicaUp>();
    scenarioTest_->ResetAll();

    // Run the timer again and it should complete
    FireCloseCompletionCheckTimer(2);

    // Wait for replica down
    FireReplicaDownCompletionCheckTimer(2);
    scenarioTest_->ResetAll();

    // Process Replica Down Reply for two FT
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SL1 000/000/411 [N/N/N DD D 1:1]} {SV1 000/000/411 [N/N/P DD D 1:1]} |");

    scenarioTest_->DumpFT(L"SL1");

    // Fire the timer again - upgrade should be stuck
    FireReplicaDownCompletionCheckTimer(2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");

    // Fire the timer again
    scenarioTest_->ResetAll();
    FireReplicaDownCompletionCheckTimer(2);

    // Upgrade should be complete
    ValidateUpgradeIsComplete(2);

    // Stateless and Volatile are closed
    // Persisted is restarted
    scenarioTest_->ValidateFT(L"SL1", L"C None 000/000/411 1:1 LP");
    scenarioTest_->ValidateFT(L"SL2x", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1 (2.0:2.0:2)]");
    scenarioTest_->ValidateFT(L"SV1", L"C None 000/000/411 1:1 LP");
    scenarioTest_->ValidateFT(L"SV2x", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1 (2.0:2.0:2)]");
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");
    scenarioTest_->ValidateFT(L"SP2x", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1 (2.0:2.0:2)]");

    // The upgrade reply should contain the persisted service
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 | ");
}

void TestStateMachine_Upgrade::UpgradeWithLowerInstanceDoesNotAffectReplicas(std::wstring const & upgradeMessage)
{
    // Validate that replicas at a higher instance are not affected
    // The scenario is:
    //   3 replicas (SL/SV/SP) each running v 3.0
    // Upgrade to v2 and replicas are affected
    // Validate that no change happens to the FTs
    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SL1_SP1_STContext);
    scenarioTest_->AddFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1 (3.0:3.0:3)]");
    scenarioTest_->AddFT(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1 (3.0:3.0:3)]");
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1 (3.0:3.0:3)]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(upgradeMessage);

    // Validate reply is sent
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 | ");

    // Validate no change to replicas
    scenarioTest_->ValidateFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1 (3.0:3.0:3)]");
    scenarioTest_->ValidateFT(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1 (3.0:3.0:3)]");
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1 (3.0:3.0:3)]");
}

void TestStateMachine_Upgrade::UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm)
{
    MessageShouldBeDroppedIfRAIsNotReadyTestHelper<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0]", isFM, isFmm);
}

void TestStateMachine_Upgrade::CancelShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm)
{
    MessageShouldBeDroppedIfRAIsNotReadyTestHelper<MessageType::CancelApplicationUpgradeRequest>(L"3 Rolling false", isFM, isFmm);
}

namespace StateMachine
{

namespace TestStateMachine_UpgradeSuite
{
struct Cases : TestStateMachine_Upgrade
{
    void UpgradeWaitsForReplicasThatWereAlreadyClosing();
    void UpgradeWithDeletedServiceTypes1();
    void UpgradeWithDeletedServiceTypes3();
    void UpgradeThatOnlyCausesTypesToBeDeletedIsNoOp();
    void UpgradeTargetingNoFTsIsNoOp_Rolling();
    void UpgradeTargetingNoFTsIsNoOp_Rolling_NotificationOnly();
    void UpgradeTargetingNoFTsIsNoOp_Rolling_ForceRestart();
    void RollingNotificationOnlyUpgradeTestScenario();
    void RollingUpgradeTestScenario();
    void RollingForceUpgradeTestScenario();
    void RollingNotification_UpgradeWithLowerInstanceDoesNotAffectReplicas();
    void Rolling_UpgradeWithLowerInstanceDoesNotAffectReplicas();
    void RollingForceRestart_UpgradeWithLowerInstanceDoesNotAffectReplicas();
    void CancelTest1();
    void CancelTest2();
    void UpgradeShouldReopenReplicasThatWereDownAtStart();
    void UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario1();
    void UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario2();
    void UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario3();
    void UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario4();
    void UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario5();
    void UpgradeOnlySendsPackagesBeingUpgradedAsPartOfDownloadSpecification();
    void UpgradeWithAppHostBeingClosedInTheMiddle();
    void UpgradeWithReplicaRestart();
    void UpgradeWithReplicaDrop();
    void UpgradeShouldBeDroppedIfRAIsNotReady_Fmm();
    void UpgradeShouldBeDroppedIfRAIsNotReady_FM();
    void UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM();
    void CancelShouldBeDroppedIfRAIsNotReady_Fmm();
    void CancelShouldBeDroppedIfRAIsNotReady_FM();
    void CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM();
    void UpgradeTerminatesServiceHost();
};

void Cases::UpgradeWaitsForReplicasThatWereAlreadyClosing()
{
    // Test a scenario where an FT is being closed (because of say node deactivation and an upgrade request comes)
    // The upgrade must wait for the close to complete
    // Setup:
    // SP1 closing
    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] | ");
    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    scenarioTest_->ResetAll();

    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");
    scenarioTest_->ResetAll();

    FireReplicaDownCompletionCheckTimer(2);

    // the upgrade should be complete
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");
    ValidateUpgradeIsComplete(2);

    // Validate FTs
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");
}

void Cases::UpgradeWithDeletedServiceTypes1()
{
    // Test a scenario where a service package is removed
    // Setup:
    // Two FTs, one persisted from SP1 and another from SP2
    // Upgrade message in which SP1 is upgraded and SP2 has been removed
    // The upgrade should wait for SP1 to be closed (and then reopened at the end)
    // and for SP2 to be Dropped from the node
    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->AddFT(L"SL2", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
    scenarioTest_->AddFT(L"SV2", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->AddFT(L"SP2", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] | [SP2 SP2_ST] [SP2 SL2_ST] [SP2 SV2_ST]");

    // The upgrade should be closing SP1
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 AHcCM [N/N/P RD U N F 1:1 (2.0:2.0:2)]");
    scenarioTest_->ValidateFT(L"SP2", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->StateItemHelpers.ReplicaCloseRetryHelper.ValidateTimerIsSet();

    scenarioTest_->ResetAll();

    // Validate the retry once
    FireCloseCompletionCheckTimer(2);
    scenarioTest_->RequestWorkAndDrain(scenarioTest_->StateItemHelpers.ReplicaCloseRetryHelper);

    // Now process DeleteReplica From FM
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL2", L"000/411 [N/N RD U 1:1]");
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV2", L"000/411 [N/P RD U 1:1]");
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SP2", L"000/411 [N/P RD U 1:1]");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SL2", L"000/411 [N/N RD U 1:1] Success D");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SV2", L"000/411 [N/P RD U 1:1] Success D");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP2", L"000/411 [N/P RD U 1:1] Success D");

    // Also let the close complete for SP1
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P SB D 1:1] Success -");

    scenarioTest_->ResetAll();

    // Perform close check again
    // This time we should succeed because the replica has been closed
    FireCloseCompletionCheckTimer(2);

    // Fire the replica down completion check
    FireReplicaDownCompletionCheckTimer(2);

    // The upgrade should still be waiting for replica down for SP1
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");

    scenarioTest_->ResetAll();
    FireReplicaDownCompletionCheckTimer(2);

    // the upgrade should be complete
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");
    ValidateUpgradeIsComplete(2);

    // Validate FTs
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");
    scenarioTest_->ValidateFT(L"SL2", L"C None 000/000/411 1:1 LP");
    scenarioTest_->ValidateFT(L"SV2", L"C None 000/000/411 1:1 LP");
    scenarioTest_->ValidateFT(L"SP2", L"C None 000/000/411 1:1 LP");
}

void Cases::UpgradeWithDeletedServiceTypes3()
{
    // Test a scenario where a service package is upgraded and one of the service types in that package is deleted
    // Hosting is requesting the runtime for this service package to go down
    // RA must not close this service
    // Setup:
    // Two FTs, SL1, SV1 both in Runtime1.
    // The service type for SV1 is deleted
    // The runtime is closed for Runtime1
    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SL1_SP1_STContext);
    scenarioTest_->AddFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
    scenarioTest_->AddFT(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] | [SP1 SV1_ST]");

    scenarioTest_->ResetAll();

    // Validate the retry once
    FireCloseCompletionCheckTimer(2);
    scenarioTest_->RequestWorkAndDrain(scenarioTest_->StateItemHelpers.ReplicaCloseRetryHelper);
    scenarioTest_->ResetAll();

    // Now process DeleteReplica 
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/P RD U 1:1]");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SL1", L"000/411 [N/N RD U 1:1] Success -");

    scenarioTest_->ResetAll();

    // Perform close check again
    // This time we should succeed because the replica has been closed
    FireCloseCompletionCheckTimer(2);

    // The upgrade should still be in WaitForDrop
    Verify::AreEqual(UpgradeStateName::ApplicationUpgrade_WaitForDropCompletion, GetElement(2)->Current->CurrentState);

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SV1", L"000/411 [N/P RD U 1:1] Success D");
    FireDropCompletionCheckTimer(2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SL1 000/000/411 [N/N/N RD D 1:1]} |");

    scenarioTest_->ResetAll();
    FireReplicaDownCompletionCheckTimer(2);

    // the upgrade should be complete
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");
    ValidateUpgradeIsComplete(2);

    // Validate FTs
    scenarioTest_->ValidateFT(L"SL1", L"C None 000/000/411 1:1 -");
    scenarioTest_->ValidateFT(L"SV1", L"C None 000/000/411 1:1 LP");
}

void Cases::UpgradeThatOnlyCausesTypesToBeDeletedIsNoOp()
{
    // An upgrade which only causes service types to be deleted should be no-op
    // One FT SL1 which is of a service type being deleted
    scenarioTest_->AddFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] | [SP1 SL1_ST]");
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");

    // Validate FTs
    scenarioTest_->ValidateFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
}

void Cases::UpgradeTargetingNoFTsIsNoOp_Rolling()
{
    UpgradeTargetingNoFTsTestHelper(L"2 Rolling false");
}

void Cases::UpgradeTargetingNoFTsIsNoOp_Rolling_NotificationOnly()
{
    UpgradeTargetingNoFTsTestHelper(L"2 Rolling_NotificationOnly false");
}

void Cases::UpgradeTargetingNoFTsIsNoOp_Rolling_ForceRestart()
{
    UpgradeTargetingNoFTsTestHelper(L"2 Rolling_ForceRestart false");
}

void Cases::RollingNotificationOnlyUpgradeTestScenario()
{
    UpgradeWithReplicaRestartTestHelper(L"2 Rolling_NotificationOnly false [SP1 2.0]");
}

void Cases::RollingUpgradeTestScenario()
{
    UpgradeWithReplicaRestartTestHelper(L"2 Rolling false [SP1 2.0]");
}

void Cases::RollingForceUpgradeTestScenario()
{
    UpgradeWithReplicaRestartTestHelper(L"2 Rolling_ForceRestart false [SP1 2.0]");
}

void Cases::RollingNotification_UpgradeWithLowerInstanceDoesNotAffectReplicas()
{
    UpgradeWithLowerInstanceDoesNotAffectReplicas(L"2 Rolling_NotificationOnly false");
}

void Cases::Rolling_UpgradeWithLowerInstanceDoesNotAffectReplicas()
{
    UpgradeWithLowerInstanceDoesNotAffectReplicas(L"2 Rolling false");
}

void Cases::RollingForceRestart_UpgradeWithLowerInstanceDoesNotAffectReplicas()
{
    UpgradeWithLowerInstanceDoesNotAffectReplicas(L"2 Rolling_ForceRestart false");
}

void Cases::CancelTest1()
{
    // Sanity to set instance id 2 as too high
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::CancelApplicationUpgradeRequest>(L"2 Rolling false");
    scenarioTest_->ValidateFMMessage<MessageType::CancelApplicationUpgradeReply>(L"2 |");

    scenarioTest_->ResetAll();

    // instance id 1 is dropped
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"1 Rolling false");
    scenarioTest_->ValidateNoMessages();
}

void Cases::CancelTest2()
{
    scenarioTest_->HostingHelper.HostingObj.DownloadApplicationAsyncApi.SetCompleteAsynchronously();

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    // Upgrade is stuck on download
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0]");
    scenarioTest_->ResetAll();

    // cancel current instance
    // cancel should be sent
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::CancelApplicationUpgradeRequest>(L"3 Rolling false");
    scenarioTest_->ValidateFMMessage<MessageType::CancelApplicationUpgradeReply>(L"3 |");

    // complete the async op
    scenarioTest_->ResetAll();
    scenarioTest_->UTContext.Hosting.DownloadApplicationAsyncApi.FinishOperationWithSuccess(nullptr);

    // this should send no information as the upgrade is still stuck
    scenarioTest_->ValidateNoMessages();
}

void Cases::UpgradeShouldReopenReplicasThatWereDownAtStart()
{
    scenarioTest_->SetFindServiceTypeRegistrationState(L"SP1", FindServiceTypeRegistrationError::CategoryName::RetryableErrorForReopen);
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 1 - [N/N/P SB D N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0]");

    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");
}

// App upgrade comes in during EnumerateFT phase
void Cases::UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario1()
{
	scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
	scenarioTest_->ProcessFMMessage<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0]");
	scenarioTest_->DeactivateNode(2);
	scenarioTest_->DrainJobQueues();
	
	// Validate FTs. Replica is not opened
	scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1 (2.0:2.0:2)]");
}

// Node is deactivated and then app upgrade happened
void Cases::UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario2()
{
	scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
	scenarioTest_->DeactivateNode(2);
	scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0]");
	
	// Validate FTs. Replica is not opened
	scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1 (2.0:2.0:2)]");
}

// App upgrade comes in during download phase
void Cases::UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario3()
{
	scenarioTest_->HostingHelper.HostingObj.DownloadApplicationAsyncApi.SetCompleteAsynchronously();
	scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
	scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0]");
	scenarioTest_->DeactivateNode(2);

	scenarioTest_->UTContext.Hosting.DownloadApplicationAsyncApi.FinishOperationWithSuccess(nullptr);
	scenarioTest_->DrainJobQueues();

	// Validate FTs. Replica is not opened
	scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1 (2.0:2.0:2)]");
}

// Node is deactivated after replica closed during app upgrade
void Cases::UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario4()
{
	scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
	scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

	scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] | ");
	scenarioTest_->ResetAll();

	scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

	scenarioTest_->ResetAll();

	scenarioTest_->DeactivateNode(2);

	FireCloseCompletionCheckTimer(2);

	scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");
	scenarioTest_->ResetAll();

	scenarioTest_->DrainJobQueues();

	FireReplicaDownCompletionCheckTimer(2);

	// the upgrade should be complete
	scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");
	ValidateUpgradeIsComplete(2);

	// Validate replica is not opened
	scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 1 - [N/N/P SB D N F 1:1 (2.0:2.0:2)]");
}

// Node is deactivated after replica closed during app upgrade, the get activated
void Cases::UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario5()
{
	scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
	scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

	scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] | ");
	scenarioTest_->ResetAll();

	scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

	scenarioTest_->ResetAll();

	scenarioTest_->DeactivateNode(2);

	FireCloseCompletionCheckTimer(2);

	scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");
	scenarioTest_->ResetAll();

	scenarioTest_->ActivateNode(3);

	scenarioTest_->DrainJobQueues();

	FireReplicaDownCompletionCheckTimer(2);

	// the upgrade should be complete
	scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");
	ValidateUpgradeIsComplete(2);

	// Validate replica is opened
	scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");
}

void Cases::UpgradeOnlySendsPackagesBeingUpgradedAsPartOfDownloadSpecification()
{
    // In this we have three service packages
    // SP1 and SP2 and RA has replica of both service package
    // Package SP3_NotExist has no replicas on node
    // Replica of SP2 is Closed on the node by the time upgrade arrives
    // Test validates that when RA calls Download on hosting, it only provides SP1
    // It further validates that in Upgrade call to Hosting both SP1 and SP2 and SP3_NotExist are provided

    // Setup code
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->AddClosedFT(L"SP2");

    // Execute upgrade
    // No runtimes are affected so no replica close
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling true [SP1 2.0] [SP2 2.0] [SP3 2.0]");

    // upgrade should now be completed
    scenarioTest_->ValidateApplicationUpgradeIsCompleted(2);

    // Validation of api calls to hosting
    auto & hosting = scenarioTest_->HostingHelper;

    hosting.ValidateDownloadCount(1);
    hosting.ValidateDownloadSpecification(0, 1);
    hosting.ValidateDownloadPackageSpecification(0, 0, 2, 0, L"SP1");

    hosting.ValidateAnalyzeCount(1);
    hosting.ValidateAnalyzeSpecification(0, 1);
    hosting.ValidateAnalyzePackageSpecification(0, 0, 2, 0, L"SP1");

    hosting.ValidateUpgradeCount(1);
    hosting.ValidateUpgradeSpecification(0, 1);
    hosting.ValidateUpgradePackageSpecification(0, 0, 2, 0, L"SP1");
}

void Cases::UpgradeWithAppHostBeingClosedInTheMiddle()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]");
    scenarioTest_->AddFT(L"SP2", L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");

    scenarioTest_->HostingHelper.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();

    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP2_SP2_STContext);
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] [SP2 2.0] |");

    scenarioTest_->ProcessAppHostClosedAndDrain(L"SP1");
    scenarioTest_->ProcessAppHostClosedAndDrain(L"SP2");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} {SP2 000/000/411 [N/N/P SB D 1:1]} | ");

    // Upgrade should complete
    scenarioTest_->ResetAll();
    scenarioTest_->FireApplicationUpgradeCloseCompletionCheckTimer(2);
    scenarioTest_->ValidateApplicationUpgradeIsCompleted(2);

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");

    // Validate the service description version matching ft version
    auto & ft = scenarioTest_->GetFT(L"SP1");
    Verify::AreEqual(ft.LocalReplica.PackageVersionInstance, ft.ServiceDescription.PackageVersionInstance, L"PackageVersionInstance");
}

void Cases::UpgradeWithReplicaRestart()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->HostingHelper.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();

    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] |");

    scenarioTest_->ResetAll();
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReportFault>(L"SP1", L"000/411 [N/P SB U 1:1] transient");

    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");


    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ValidateApplicationUpgradeIsCompleted(2);

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");
}

void Cases::UpgradeWithReplicaDrop()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReportFault>(L"SP1", L"000/411 [N/P SB U 1:1] permanent");

    scenarioTest_->HostingHelper.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();

    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] |");

    scenarioTest_->ResetAll();


    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ResetAll();

    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P SB U 1:1] Success -");

    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ValidateApplicationUpgradeIsCompleted(2);

    scenarioTest_->ValidateFT(L"SP1", L"C None 000/000/411 1:1 G");
}

void Cases::UpgradeShouldBeDroppedIfRAIsNotReady_Fmm()
{
    UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(true, false);
}

void Cases::UpgradeShouldBeDroppedIfRAIsNotReady_FM()
{
    UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(false, true);
}

void Cases::UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM()
{
    UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(false, false);
}

void Cases::CancelShouldBeDroppedIfRAIsNotReady_Fmm()
{
    CancelShouldBeDroppedIfRAIsNotReadyTestHelper(true, false);
}

void Cases::CancelShouldBeDroppedIfRAIsNotReady_FM()
{
    CancelShouldBeDroppedIfRAIsNotReadyTestHelper(false, true);
}

void Cases::CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM()
{
    CancelShouldBeDroppedIfRAIsNotReadyTestHelper(false, false);
}

void Cases::UpgradeTerminatesServiceHost()
{
    // Setup:
    // SP1 closing
    scenarioTest_->UTContext.Config.ApplicationUpgradeMaxReplicaCloseDuration = TimeSpan::Zero;

    scenarioTest_->UTContext.Hosting.AddAffectedRuntime(Default::GetInstance().SP1_SP1_STContext);
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] | ");
    scenarioTest_->ResetAll();

    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ProcessAppHostClosedAndDrain(L"SP1");
    FireCloseCompletionCheckTimer(2);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");
    scenarioTest_->ResetAll();

    FireReplicaDownCompletionCheckTimer(2);

    // the upgrade should be complete
    scenarioTest_->ValidateFMMessage<MessageType::NodeUpgradeReply>(L"2 |");
    ValidateUpgradeIsComplete(2);

    // Validate FTs
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 S [N/N/P SB U N F 1:2 (2.0:2.0:2)]");

    // validate terminate was called
    scenarioTest_->ValidateTerminateCall(L"SP1");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_UpgradeSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeWaitsForReplicasThatWereAlreadyClosing"_test = [] { Cases().UpgradeWaitsForReplicasThatWereAlreadyClosing(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeWithDeletedServiceTypes1"_test = [] { Cases().UpgradeWithDeletedServiceTypes1(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeWithDeletedServiceTypes3"_test = [] { Cases().UpgradeWithDeletedServiceTypes3(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeThatOnlyCausesTypesToBeDeletedIsNoOp"_test = [] { Cases().UpgradeThatOnlyCausesTypesToBeDeletedIsNoOp(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeTargetingNoFTsIsNoOp_Rolling"_test = [] { Cases().UpgradeTargetingNoFTsIsNoOp_Rolling(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeTargetingNoFTsIsNoOp_Rolling_NotificationOnly"_test = [] { Cases().UpgradeTargetingNoFTsIsNoOp_Rolling_NotificationOnly(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeTargetingNoFTsIsNoOp_Rolling_ForceRestart"_test = [] { Cases().UpgradeTargetingNoFTsIsNoOp_Rolling_ForceRestart(); };
    "StateMachine/TestStateMachine_UpgradeSuite/RollingNotificationOnlyUpgradeTestScenario"_test = [] { Cases().RollingNotificationOnlyUpgradeTestScenario(); };
    "StateMachine/TestStateMachine_UpgradeSuite/RollingUpgradeTestScenario"_test = [] { Cases().RollingUpgradeTestScenario(); };
    "StateMachine/TestStateMachine_UpgradeSuite/RollingForceUpgradeTestScenario"_test = [] { Cases().RollingForceUpgradeTestScenario(); };
    "StateMachine/TestStateMachine_UpgradeSuite/RollingNotification_UpgradeWithLowerInstanceDoesNotAffectReplicas"_test = [] { Cases().RollingNotification_UpgradeWithLowerInstanceDoesNotAffectReplicas(); };
    "StateMachine/TestStateMachine_UpgradeSuite/Rolling_UpgradeWithLowerInstanceDoesNotAffectReplicas"_test = [] { Cases().Rolling_UpgradeWithLowerInstanceDoesNotAffectReplicas(); };
    "StateMachine/TestStateMachine_UpgradeSuite/RollingForceRestart_UpgradeWithLowerInstanceDoesNotAffectReplicas"_test = [] { Cases().RollingForceRestart_UpgradeWithLowerInstanceDoesNotAffectReplicas(); };
    "StateMachine/TestStateMachine_UpgradeSuite/CancelTest1"_test = [] { Cases().CancelTest1(); };
    "StateMachine/TestStateMachine_UpgradeSuite/CancelTest2"_test = [] { Cases().CancelTest2(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldReopenReplicasThatWereDownAtStart"_test = [] { Cases().UpgradeShouldReopenReplicasThatWereDownAtStart(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario1"_test = [] { Cases().UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario1(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario2"_test = [] { Cases().UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario2(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario3"_test = [] { Cases().UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario3(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario4"_test = [] { Cases().UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario4(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario5"_test = [] { Cases().UpgradeShouldNotOpenDownReplicaOnDeactivatedNodeScenario5(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeOnlySendsPackagesBeingUpgradedAsPartOfDownloadSpecification"_test = [] { Cases().UpgradeOnlySendsPackagesBeingUpgradedAsPartOfDownloadSpecification(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeWithAppHostBeingClosedInTheMiddle"_test = [] { Cases().UpgradeWithAppHostBeingClosedInTheMiddle(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeWithReplicaRestart"_test = [] { Cases().UpgradeWithReplicaRestart(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeWithReplicaDrop"_test = [] { Cases().UpgradeWithReplicaDrop(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldBeDroppedIfRAIsNotReady_Fmm"_test = [] { Cases().UpgradeShouldBeDroppedIfRAIsNotReady_Fmm(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldBeDroppedIfRAIsNotReady_FM"_test = [] { Cases().UpgradeShouldBeDroppedIfRAIsNotReady_FM(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM"_test = [] { Cases().UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM(); };
    "StateMachine/TestStateMachine_UpgradeSuite/CancelShouldBeDroppedIfRAIsNotReady_Fmm"_test = [] { Cases().CancelShouldBeDroppedIfRAIsNotReady_Fmm(); };
    "StateMachine/TestStateMachine_UpgradeSuite/CancelShouldBeDroppedIfRAIsNotReady_FM"_test = [] { Cases().CancelShouldBeDroppedIfRAIsNotReady_FM(); };
    "StateMachine/TestStateMachine_UpgradeSuite/CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM"_test = [] { Cases().CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM(); };
    "StateMachine/TestStateMachine_UpgradeSuite/UpgradeTerminatesServiceHost"_test = [] { Cases().UpgradeTerminatesServiceHost(); };
};
}

}

#pragma endregion

#pragma region Upgrade and CreateReplica

class TestStateMachine_PackageVersionInstance
{
protected:
    ScenarioTestHolderUPtr holder_;

    class Version
    {
    public:
        enum Enum
        {
            None,
            V1,
            V2,
            V3
        };

        static ServiceModel::ServicePackageVersionInstance Get(Version::Enum version)
        {
            static const ServiceModel::ServicePackageVersionInstance v1 = Reader::ReadHelper<ServiceModel::ServicePackageVersionInstance>(L"1.0:1.0:1");
            static const ServiceModel::ServicePackageVersionInstance v2 = Reader::ReadHelper<ServiceModel::ServicePackageVersionInstance>(L"2.0:2.0:2");
            static const ServiceModel::ServicePackageVersionInstance v3 = Reader::ReadHelper<ServiceModel::ServicePackageVersionInstance>(L"3.0:3.0:3");

            if (version == Version::None)
            {
                return ServiceModel::ServicePackageVersionInstance::Invalid;
            }
            else if (version == Version::V1)
            {
                return v1;
            }
            else if (version == Version::V2)
            {
                return v2;
            }
            else if (version == Version::V3)
            {
                return v3;
            }
            else
            {
                Assert::CodingError("invalid value");
            }
        }
    };

    void VerifyPackageVersionInstance(std::wstring const & ftShortName, Version::Enum expected);
    void AddServicePackage(std::wstring const & ftShortName, Version::Enum version);
    void AddFindServiceTypeRegistrationVersionMismatch(std::wstring const & ftShortName, Version::Enum version);
    void ProcessAddPrimary(std::wstring const & ftShortName);
    void UpgradeToV2();

    void Execute(Version::Enum ftVersion, bool isUp, bool hasRegistration, Version::Enum messageVersion, Version::Enum upgradeVersion, Version::Enum expected)
    {
        auto ftVersionInstance = Version::Get(ftVersion);
        auto messageVersionInstance = Version::Get(messageVersion);
        auto upgradeVersionInstance = Version::Get(upgradeVersion);

        auto actual = ReconfigurationAgent::Test_GetServicePackageVersionInstance(ftVersionInstance, isUp, hasRegistration, messageVersionInstance, upgradeVersionInstance);

        Verify::AreEqual(Version::Get(expected), actual);
    }
};

void TestStateMachine_PackageVersionInstance::VerifyPackageVersionInstance(std::wstring const & ftShortName, Version::Enum expected)
{
    auto & test = holder_->ScenarioTestObj;
    auto & ft = test.GetFT(ftShortName);
    auto expectedVersion = Version::Get(expected);
    Verify::AreEqual(ft.LocalReplica.PackageVersionInstance, expectedVersion, L"LocalReplica");
    Verify::AreEqual(ft.ServiceDescription.PackageVersionInstance, expectedVersion, L"ServiceDescription");
}

void TestStateMachine_PackageVersionInstance::AddServicePackage(std::wstring const & ftShortName, Version::Enum)
{
    auto upgradedSTContext = Default::GetInstance().SP1_SP1_STContext;
    upgradedSTContext.ServicePackageVersionInstance = Version::Get(Version::V3);

    auto upgradedFTContext = Default::GetInstance().SP1_FTContext;
    upgradedFTContext.STInfo = upgradedSTContext;
    upgradedFTContext.ShortName = ftShortName;

    holder_->ScenarioTestObj.AddFTContext(ftShortName, upgradedFTContext);
}

void TestStateMachine_PackageVersionInstance::UpgradeToV2()
{
    holder_->ScenarioTestObj.ProcessFMMessageAndDrain<MessageType::NodeUpgradeRequest>(L"2 Rolling false [SP1 2.0] |");
}

void TestStateMachine_PackageVersionInstance::AddFindServiceTypeRegistrationVersionMismatch(std::wstring const &, Version::Enum version)
{
    auto stContext = Default::GetInstance().SP1_SP1_STContext;
    stContext.ServicePackageVersionInstance = Version::Get(version);

    holder_->ScenarioTestObj.HostingHelper.HostingObj.AddFindServiceTypeExpectation(stContext, ErrorCodeValue::HostingServiceTypeRegistrationVersionMismatch);
}

void TestStateMachine_PackageVersionInstance::ProcessAddPrimary(std::wstring const & ftShortName)
{
    holder_->ScenarioTestObj.ProcessFMMessageAndDrain<MessageType::AddPrimary>(ftShortName, L"411/422 [P/P IB U 1:1]");
}

namespace StateMachine
{

namespace TestStateMachine_PackageVersionInstanceSuite
{
struct Cases : TestStateMachine_PackageVersionInstance
{
    void InitialCreate();
    void InitialCreateInLowerVersionAndNodeHasProcessedUpgrade();
    void CreateReplica();
    void CreateReplicaAndNodeHasProcessedUpgrade();
    void CreateReplicaWithHigherInstance();
    void CreateReplicaWithHigherInstanceAndNodeHasProcessedUpgrade();
    void FTHasHigherInstance();
    void IntegrationTest();
    void FindServiceTypeRegistration_VersionMismatch_Uses_VersionReturnedByFind();
    void FindServiceTypeRegistration_VersionMismatchHigherThanUpgrade_Uses_VersionReturnedByFind();
    void FindServiceTypeRegistration_VersionMismatchLowerThanUpgrade_NoChange();
    void UpdateServiceSetsPackageVersionInstanceOnServiceDescription();
};

void Cases::InitialCreate()
{
    // First time a create replica is received
    // Upgrade table is empty and ft is just created
    // Expect the version to be version in message
    Execute(Version::None, false, false, Version::V1, Version::None, Version::V1);
    Execute(Version::None, false, false, Version::V1, Version::V1, Version::V1);
    Execute(Version::None, false, false, Version::V2, Version::None, Version::V2);
    Execute(Version::None, false, false, Version::V2, Version::V1, Version::V2);
}

void Cases::InitialCreateInLowerVersionAndNodeHasProcessedUpgrade()
{
    // Node does not have FT but has previously processed upgrade message from v1 -> v2
    // Upgrade table is empty and ft is just created
    // Expect the version to be version in upgrade table: V2
    Execute(Version::None, false, false, Version::V1, Version::V2, Version::V2);
    Execute(Version::None, false, false, Version::V2, Version::V2, Version::V2);
}

void Cases::CreateReplica()
{
    // App Host went down. Retry of create replica
    Execute(Version::V1, false, false, Version::V1, Version::None, Version::V1);
    Execute(Version::V1, false, false, Version::V1, Version::V1, Version::V1);

    // Replica hasn't been opened yet i.e. Find has returned an error but replica is Up
    Execute(Version::V1, true, false, Version::V1, Version::None, Version::V1);
    Execute(Version::V1, true, false, Version::V1, Version::V1, Version::V1);

    // Misc. retry
    Execute(Version::V1, true, true, Version::V1, Version::None, Version::V1);
    Execute(Version::V1, true, true, Version::V1, Version::V1, Version::V1);
}

void Cases::CreateReplicaAndNodeHasProcessedUpgrade()
{
    Execute(Version::V1, false, false, Version::V1, Version::V2, Version::V2);

    Execute(Version::V1, true, false, Version::V1, Version::V2, Version::V2);

    Execute(Version::V1, true, true, Version::V1, Version::V2, Version::V1);
}

void Cases::CreateReplicaWithHigherInstance()
{
    Execute(Version::V1, false, false, Version::V2, Version::None, Version::V2); // App Host is down, retry of create replica
    Execute(Version::V1, false, false, Version::V2, Version::V1, Version::V2);

    Execute(Version::V1, true, false, Version::V2, Version::None, Version::V2); // Reopen is happening but service type registration is not present
    Execute(Version::V1, true, false, Version::V2, Version::V1, Version::V2);

    Execute(Version::V1, true, true, Version::V2, Version::None, Version::V1); // FT is up and ready - do not overwrite - an upgrade will come and update this
    Execute(Version::V1, true, true, Version::V2, Version::V1, Version::V1);
}

void Cases::CreateReplicaWithHigherInstanceAndNodeHasProcessedUpgrade()
{
    Execute(Version::V1, false, false, Version::V2, Version::V2, Version::V2);

    Execute(Version::V1, true, false, Version::V2, Version::V2, Version::V2);

    Execute(Version::V1, true, true, Version::V2, Version::V2, Version::V1);
}

void Cases::FTHasHigherInstance()
{
    Execute(Version::V2, false, false, Version::V1, Version::None, Version::V2);
    Execute(Version::V2, false, false, Version::V1, Version::V1, Version::V2);
    Execute(Version::V2, false, false, Version::V1, Version::V2, Version::V2);

    Execute(Version::V2, true, false, Version::V1, Version::None, Version::V2);
    Execute(Version::V2, true, false, Version::V1, Version::V1, Version::V2);
    Execute(Version::V2, true, false, Version::V1, Version::V2, Version::V2);

    Execute(Version::V2, true, true, Version::V1, Version::None, Version::V2);
    Execute(Version::V2, true, true, Version::V1, Version::V1, Version::V2);
    Execute(Version::V2, true, true, Version::V1, Version::V2, Version::V2);

    Execute(Version::V2, false, false, Version::V2, Version::None, Version::V2);
    Execute(Version::V2, false, false, Version::V2, Version::V1, Version::V2);
    Execute(Version::V2, false, false, Version::V2, Version::V2, Version::V2);

    Execute(Version::V2, true, false, Version::V2, Version::None, Version::V2);
    Execute(Version::V2, true, false, Version::V2, Version::V1, Version::V2);
    Execute(Version::V2, true, false, Version::V2, Version::V2, Version::V2);

    Execute(Version::V2, true, true, Version::V2, Version::None, Version::V2);
    Execute(Version::V2, true, true, Version::V2, Version::V1, Version::V2);
    Execute(Version::V2, true, true, Version::V2, Version::V2, Version::V2);
}

void Cases::IntegrationTest()
{
    holder_ = ScenarioTestHolder::Create();

    holder_->Recreate();

    UpgradeToV2();

    ProcessAddPrimary(L"SP1");

    VerifyPackageVersionInstance(L"SP1", Version::V2);
}

void Cases::FindServiceTypeRegistration_VersionMismatch_Uses_VersionReturnedByFind()
{
    holder_ = ScenarioTestHolder::Create();

    holder_->Recreate();

    AddServicePackage(L"SP1.2", Version::V3);

    // Set find service type registration to return v2
    AddFindServiceTypeRegistrationVersionMismatch(L"SP1.2", Version::V2);

    ProcessAddPrimary(L"SP1.2");

    VerifyPackageVersionInstance(L"SP1.2", Version::V2);
}

void Cases::FindServiceTypeRegistration_VersionMismatchHigherThanUpgrade_Uses_VersionReturnedByFind()
{
    holder_ = ScenarioTestHolder::Create();

    holder_->Recreate();

    UpgradeToV2();

    // Set find service type registration to return v3
    AddFindServiceTypeRegistrationVersionMismatch(L"SP1.2", Version::V3);

    // Add primary in v1
    ProcessAddPrimary(L"SP1");

    VerifyPackageVersionInstance(L"SP1", Version::V3);
}

void Cases::FindServiceTypeRegistration_VersionMismatchLowerThanUpgrade_NoChange()
{
    holder_ = ScenarioTestHolder::Create();

    holder_->Recreate();

    UpgradeToV2();

    AddServicePackage(L"SP1.2", Version::V3);

    // Set find service type registration to return v1
    AddFindServiceTypeRegistrationVersionMismatch(L"SP1.2", Version::V1);

    // Process AddPrimary in V3
    ProcessAddPrimary(L"SP1.2");

    VerifyPackageVersionInstance(L"SP1.2", Version::V3);
}

void Cases::UpdateServiceSetsPackageVersionInstanceOnServiceDescription()
{
    holder_ = ScenarioTestHolder::Create();

    auto & test = holder_->Recreate();

    AddServicePackage(L"SP1.2", Version::V3);

    ProcessAddPrimary(L"SP1.2");

    test.ProcessFMMessageAndDrain<MessageType::NodeUpdateServiceRequest>(L"SP1 2 1");

    VerifyPackageVersionInstance(L"SP1.2", Version::V3);
    auto & ft = test.GetFT(L"SP1.2");
    Verify::AreEqualLogOnError(ft.ServiceDescription.UpdateVersion, 2, L"SD must be updated as well");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_PackageVersionInstanceSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/InitialCreate"_test = [] { Cases().InitialCreate(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/InitialCreateInLowerVersionAndNodeHasProcessedUpgrade"_test = [] { Cases().InitialCreateInLowerVersionAndNodeHasProcessedUpgrade(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/CreateReplica"_test = [] { Cases().CreateReplica(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/CreateReplicaAndNodeHasProcessedUpgrade"_test = [] { Cases().CreateReplicaAndNodeHasProcessedUpgrade(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/CreateReplicaWithHigherInstance"_test = [] { Cases().CreateReplicaWithHigherInstance(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/CreateReplicaWithHigherInstanceAndNodeHasProcessedUpgrade"_test = [] { Cases().CreateReplicaWithHigherInstanceAndNodeHasProcessedUpgrade(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/FTHasHigherInstance"_test = [] { Cases().FTHasHigherInstance(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/IntegrationTest"_test = [] { Cases().IntegrationTest(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/FindServiceTypeRegistration_VersionMismatch_Uses_VersionReturnedByFind"_test = [] { Cases().FindServiceTypeRegistration_VersionMismatch_Uses_VersionReturnedByFind(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/FindServiceTypeRegistration_VersionMismatchHigherThanUpgrade_Uses_VersionReturnedByFind"_test = [] { Cases().FindServiceTypeRegistration_VersionMismatchHigherThanUpgrade_Uses_VersionReturnedByFind(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/FindServiceTypeRegistration_VersionMismatchLowerThanUpgrade_NoChange"_test = [] { Cases().FindServiceTypeRegistration_VersionMismatchLowerThanUpgrade_NoChange(); };
    "StateMachine/TestStateMachine_PackageVersionInstanceSuite/UpdateServiceSetsPackageVersionInstanceOnServiceDescription"_test = [] { Cases().UpdateServiceSetsPackageVersionInstanceOnServiceDescription(); };
};
}

}

#pragma endregion

#pragma region Create Replica
namespace CreateReplicaTest
{
    class ScenarioName
    {
    public:
        enum Enum
        {
            Stateless,
            StatefulVolatileAddPrimary,
            StatefulVolatileCreateIdleReplica,
            StatefulPersistedAddPrimary,
            StatefulPersistedCreateIdleReplica,
            StatefulPersistedRestart
        };
    };

    void WriteToTextWriter(TextWriter & w, ScenarioName::Enum e)
    {
        switch (e)
        {
        case ScenarioName::Stateless:
            w << "Stateless";
            return;

        case ScenarioName::StatefulVolatileAddPrimary:
            w << "StatefulVolatileAddPrimary";
            return;

        case ScenarioName::StatefulPersistedAddPrimary:
            w << "StatefulPersistedAddPrimary";
            return;

        case ScenarioName::StatefulVolatileCreateIdleReplica:
            w << "StatefulVolatileCreateIdleReplica";
            return;

        case ScenarioName::StatefulPersistedCreateIdleReplica:
            w << "StatefulPersistedCreateIdleReplica";
            return;

        case ScenarioName::StatefulPersistedRestart:
            w << "StatefulPersistedRestart";
            return;

        default:
            Assert::CodingError("cannot come here {0}", static_cast<int>(e));
        };
    }

    class StateName
    {
    public:
        enum Enum
        {
            NonExistant,
            Closed,
            ClosedWithLowerInstanceId,
            ICWithoutServiceTypeRegistration,
            ICWithServiceTypeRegistration,
            Open,
            Closing,
            StandByWithoutServiceTypeRegistration,
            StandByWithServiceTypeRegistration,
            Dropped,
            Deleting
        };
    };

    void WriteToTextWriter(TextWriter & w, StateName::Enum e)
    {
        switch (e)
        {
        case StateName::Closed:
            w << "Closed";
            return;

        case StateName::ClosedWithLowerInstanceId:
            w << "ClosedWithLowerInstanceId";
            return;

        case StateName::ICWithoutServiceTypeRegistration:
            w << "ICWithoutServiceTypeRegistration";
            return;

        case StateName::ICWithServiceTypeRegistration:
            w << "ICWithServiceTypeRegistration";
            return;

        case StateName::Open:
            w << "Open";
            return;

        case StateName::Closing:
            w << "Closing";
            return;

        case StateName::Dropped:
            w << "Dropped";
            return;

        case StateName::Deleting:
            w << "Deleting";
            return;

        case StateName::NonExistant:
            w << "NonExistant";
            return;

        case StateName::StandByWithoutServiceTypeRegistration:
            w << "StandByWithoutServiceTypeRegistration";
            return;

        case StateName::StandByWithServiceTypeRegistration:
            w << "StandByWithServiceTypeRegistration";
            return;

        default:
            Assert::CodingError("cannot come here, check verify logic");
        };
    }

    class ReplicaReopenReplyType
    {
    public:
        enum Enum
        {
            Success,
            Failure,
            FailureWithAbort
        };
    };

    class ReplicaOpenReplyType
    {
    public:
        enum Enum
        {
            Success,
            StateChangedOnDataLoss,
            Failure,
            FailureWithAbort
        };
    };

    class ReplicaOpenType
    {
    public:
        enum Enum
        {
            NormalRetry,

            // Final retry is the replica open sent with abort
            FinalRetry
        };
    };

    class ReplicaReopenType
    {
    public:
        enum Enum
        {
            NormalRetry,
            FinalRetry
        };
    };

    class TestStateMachine_ReplicaCreation
    {
        class ScenarioDescription
        {
        public:
            ScenarioDescription(ScenarioName::Enum name, std::wstring const & ftShortName)
                : ftShortName_(ftShortName),
                name_(name)
            {
            }

            __declspec(property(get = get_FTShortName)) std::wstring const & FTShortName;
            std::wstring const & get_FTShortName() const { return ftShortName_; }

            __declspec(property(get = get_Name)) ScenarioName::Enum Name;
            ScenarioName::Enum get_Name() const { return name_; }

            __declspec(property(get = get_ReplicaId)) std::int64_t ReplicaId;
            std::int64_t get_ReplicaId() const { return 1; }

            __declspec(property(get = get_ReplicaInstanceId)) std::int64_t ReplicaInstanceId;
            std::int64_t get_ReplicaInstanceId() const { return 1; }

            void PerformExternalTrigger(ScenarioTest & test) const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    test.ProcessFMMessageAndDrain<MessageType::AddInstance>(ftShortName_, L"000/422 [N/N RD U 1:1]");
                    return;

                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                    test.ProcessFMMessageAndDrain<MessageType::AddPrimary>(ftShortName_, L"311/422 [N/P RD U 1:1]");
                    return;

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    test.ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, ftShortName_, L"000/422 [N/I RD U 1:1]");
                    return;

                default:
                    Assert::CodingError("cannot come here {0}", static_cast<int>(name_));
                }
            }

            void PerformLocalRetry(ScenarioTest & test) const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                case ScenarioName::StatefulPersistedRestart:
                    test.RequestWorkAndDrain(test.StateItemHelpers.ReplicaOpenRetryHelper);
                    return;

                default:
                    Assert::CodingError("cannot come here {0}", static_cast<int>(name_));
                }
            }

            std::wstring GetReplicaOpenMessage(ReplicaOpenType::Enum type) const
            {
                std::wstring flags;
                flags = type == ReplicaOpenType::NormalRetry ? L"-" : L"A";
                std::wstring replicaFragment;

                switch (name_)
                {
                case ScenarioName::Stateless:
                    replicaFragment = L"000/422 [N/N IB U 1:1]";
                    break;

                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                    replicaFragment = L"311/422 [N/P IB U 1:1]";
                    break;

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    replicaFragment = L"000/422 [N/I IB U 1:1]";
                    break;

                default:
                    Assert::CodingError("cannot come here {0}", static_cast<int>(name_));
                }

                return wformatString("{0} {1} s", replicaFragment, flags);
            }

            std::wstring GetReplicaReopenMessage(ReplicaReopenType::Enum type) const
            {
                ASSERT_IF(name_ != ScenarioName::StatefulPersistedRestart, "Must be restart");

                if (type == ReplicaReopenType::NormalRetry)
                {
                    return L"000/422 [N/P SB U 1:1] - s";
                }
                else
                {
                    return L"000/422 [N/P SB U 1:1] A s";
                }
            }

            std::wstring GetReplicaReopenReply(ReplicaReopenReplyType::Enum type) const
            {
                std::wstring error = type == ReplicaReopenReplyType::Success ? L"Success" : L"GlobalLeaseLost";
                std::wstring flags = type == ReplicaReopenReplyType::FailureWithAbort ? L"A" : L"-";
                return L"000/422 [N/P SB U 1:1] " + error + L" " + flags;
            }

            std::wstring GetReplicaOpenReply(ReplicaOpenReplyType::Enum type) const
            {
                std::wstring flags = type == ReplicaOpenReplyType::FailureWithAbort ? L"A" : L"-";
                std::wstring prefix;

                switch (name_)
                {
                case ScenarioName::Stateless:
                    prefix = GetReplicaOpenReplyForStateless(type);
                    break;

                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                    prefix = GetReplicaOpenReplyForStatefulPrimary(type);
                    break;

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    prefix = GetReplicaOpenReplyForStatefulIdle(type);
                    break;

                default:
                    Assert::CodingError("cannot come here {0}", static_cast<int>(name_));
                }

                return prefix + L" " + flags;
            }

            std::wstring GetStateString(StateName::Enum name) const
            {
                switch (name)
                {
                case StateName::Closed:
                    return GetStateStringForClosed();

                case StateName::ClosedWithLowerInstanceId:
                    return GetStateStringForClosedWithLowerInstanceId();

                case StateName::ICWithoutServiceTypeRegistration:
                    return GetStateStringForICWithoutServiceTypeRegistration();

                case StateName::ICWithServiceTypeRegistration:
                    return GetStateStringForICWithServiceTypeRegistration();

                case StateName::Open:
                    return GetStateStringForOpen();

                case StateName::Closing:
                    return GetStateStringForClosing();

                case StateName::StandByWithoutServiceTypeRegistration:
                    return GetStateStringForStandByWithoutServiceTypeRegistration();

                case StateName::StandByWithServiceTypeRegistration:
                    return GetStateStringForStandByWithServiceTypeRegistration();

                case StateName::Deleting:
                    return GetStateStringForDeleting();

                case StateName::Dropped:
                    return GetStateStringForDropped();

                case StateName::NonExistant:
                default:
                    Assert::CodingError("cannot come here, check verify logic");
                };
            }

            void ValidateFailureMessageOnFSRFailure(ScenarioTest & test, FindServiceTypeRegistrationError::CategoryName::Enum category) const
            {
                ASSERT_IF(category == FindServiceTypeRegistrationError::CategoryName::Success, "Cannot be success");
                ValidateFailureMessageSent(test, FindServiceTypeRegistrationError::Create(category).Error.ReadValue());
            }

            void ValidateFailureMessageOnReplicaOpenFailure(ScenarioTest & test, ReplicaOpenReplyType::Enum replyType) const
            {
                ASSERT_IF(replyType != ReplicaOpenReplyType::Failure && replyType != ReplicaOpenReplyType::FailureWithAbort, "must be failure");
                ValidateFailureMessageSent(test, ErrorCodeValue::GlobalLeaseLost);
            }

            void ValidateFailureMessageOnReplicaReopenFailure(ScenarioTest & test) const
            {
                // Error is not applicable because this is not surfaced to FM
                ValidateFailureMessageSent(test, ErrorCodeValue::CorruptedImageStoreObjectFound);
            }

            void ValidateSuccessMessageSent(ScenarioTest & test) const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    test.ValidateFMMessage<MessageType::AddInstanceReply>(ftShortName_, L"000/422 [N/N RD U 1:1] Success");
                    return;

                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                    test.ValidateFMMessage<MessageType::AddPrimaryReply>(ftShortName_, L"000/422 [N/P RD U 1:1] Success");
                    return;

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    test.ValidateNoFMMessages();
                    test.ValidateRAMessage<MessageType::CreateReplicaReply>(2, ftShortName_, L"000/422 [N/I IB U 1:1] Success");
                    return;

                case ScenarioName::StatefulPersistedRestart:
                    test.ValidateFMMessage<MessageType::ReplicaUp>(L"false false {" + ftShortName_ + L" 000/000/422 [N/N/P SB U 1:1 -1 -1 (1.0:1.0:1)]} |");
                    return;

                default:
                    Assert::CodingError("cannot come here {0}", static_cast<int>(name_));
                }
            }

            static ScenarioDescription Create(ScenarioName::Enum name)
            {
                switch (name)
                {
                case ScenarioName::Stateless:
                    return ScenarioDescription(name, L"SL1");

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulVolatileAddPrimary:
                    return ScenarioDescription(name, L"SV1");

                case ScenarioName::StatefulPersistedAddPrimary:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                case ScenarioName::StatefulPersistedRestart:
                    return ScenarioDescription(name, L"SP1");

                default:
                    Assert::CodingError("cannot come here {0}", static_cast<int>(name));
                }
            }

            ErrorCodeValue::Enum GetErrorCode(ReplicaOpenReplyType::Enum) const
            {
                return ErrorCodeValue::GlobalLeaseLost;
            }

            ErrorCodeValue::Enum GetErrorCode(ReplicaReopenReplyType::Enum) const
            {
                return ErrorCodeValue::GlobalLeaseLost;
            }

        private:
            void ValidateReplicaDroppedSent(ScenarioTest & test) const
            {
                std::wstring message = GetReplicaDroppedMessageText();

                test.ValidateFMMessage<MessageType::ReplicaUp>(L"false false | {" + ftShortName_ + L" " + GetReplicaDroppedMessageText() + L"}");
            }

            std::wstring GetReplicaDroppedMessageText() const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    return L"000/000/422 [N/N/N DD D 1:1 n]";

                case ScenarioName::StatefulVolatileAddPrimary:
                    return L"311/000/422 [N/N/N DD D 1:1 n]";

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                    return L"000/000/422 [N/N/N DD D 1:1 n]";

                case ScenarioName::StatefulPersistedAddPrimary:
                    return L"311/000/422 [N/N/N DD D 1:1 n]";

                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    return L"000/000/422 [N/N/N DD D 1:1 n]";

                case ScenarioName::StatefulPersistedRestart:
                    return L"000/000/422 [N/N/N DD D 1:1 n]";

                default:
                    Assert::CodingError("unknown {0}", static_cast<int>(name_));
                }
            }

            void ValidateFailureMessageSent(ScenarioTest & test, Common::ErrorCodeValue::Enum value) const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    test.ValidateFMMessage<MessageType::AddInstanceReply>(ftShortName_, L"000/422 [N/N IB U 1:1] " + wformatString(value));
                    return;

                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                    test.ValidateFMMessage<MessageType::AddPrimaryReply>(ftShortName_, L"311/422 [N/P IB U 1:1] " + wformatString(value));
                    return;

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    ValidateReplicaDroppedSent(test);
                    test.ValidateRAMessage<MessageType::CreateReplicaReply>(2, ftShortName_, L"000/422 [N/I IB U 1:1] " + wformatString(value));
                    return;

                case ScenarioName::StatefulPersistedRestart:
                    ValidateReplicaDroppedSent(test);
                    return;

                default:
                    Assert::CodingError("cannot come here {0}", static_cast<int>(name_));
                }
            }

            std::wstring GetStateStringForStandByWithoutServiceTypeRegistration() const
            {
                ASSERT_IF(name_ != ScenarioName::StatefulPersistedRestart, "Must be restart");

                return L"O None 000/000/422 1:1 1 S [N/N/P SB U N F 1:1]";
            }

            std::wstring GetStateStringForStandByWithServiceTypeRegistration() const
            {
                ASSERT_IF(name_ != ScenarioName::StatefulPersistedRestart, "Must be restart");

                return L"O None 000/000/422 1:1 1 MS [N/N/P SB U N F 1:1]";
            }

            std::wstring GetStateStringForDeleting() const
            {
                ASSERT_IF(name_ != ScenarioName::StatefulPersistedRestart, "Must be restart");

                return L"O None 000/000/422 1:1 CMLHF [N/N/P ID U N F 1:1]";
            }

            std::wstring GetStateStringForDropped() const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    return L"C None 000/000/422 1:1 G";

                case ScenarioName::StatefulVolatileAddPrimary:
                    return L"C None 311/000/422 1:1 G";

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                    return L"C None 000/000/422 1:1 G";

                case ScenarioName::StatefulPersistedAddPrimary:
                    return L"C None 311/000/422 1:1 G";

                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    return L"C None 000/000/422 1:1 G";

                case ScenarioName::StatefulPersistedRestart:
                    return L"C None 000/000/422 1:1 G";

                default:
                    Assert::CodingError("unknown {0}", static_cast<int>(name_));
                }
            }

            std::wstring GetStateStringForOpen() const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    return L"O None 000/000/422 {000:-1} 1:1 CM [N/N/N RD U N F 1:1]";

                case ScenarioName::StatefulVolatileAddPrimary:
                    return L"O None 000/000/422 1:1 CM [N/N/P RD U N F 1:1]";

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                    return L"O None 000/000/422 1:1 CM [N/N/I IB U N F 1:1]";

                case ScenarioName::StatefulPersistedAddPrimary:
                    return L"O None 000/000/422 1:1 CM [N/N/P RD U N F 1:1]";

                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    return L"O None 000/000/422 1:1 CM [N/N/I IB U N F 1:1]";

                case ScenarioName::StatefulPersistedRestart:
                    return L"O None 000/000/422 1:1 CMK [N/N/P SB U N F 1:1]";

                default:
                    Assert::CodingError("unknown {0}", static_cast<int>(name_));
                }
            }

            std::wstring GetStateStringForICWithServiceTypeRegistration() const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    return L"O None 000/000/422 {000:-1} 1:1 SM [N/N/N IC U N F 1:1]";

                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                    return L"O None 311/000/422 1:1 SM [N/N/P IC U N F 1:1]";

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    return L"O None 000/000/422 1:1 SM (sender:2) [N/N/I IC U N F 1:1]";

                default:
                    Assert::CodingError("unknown {0}", static_cast<int>(name_));
                }
            }

            std::wstring GetStateStringForClosed() const
            {
                switch (name_)
                {
                case ScenarioName::StatefulVolatileAddPrimary:
                case ScenarioName::StatefulPersistedAddPrimary:
                    return L"C None 311/000/422 1:1 -";

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    return L"C None 000/000/422 1:1 -";

                case ScenarioName::Stateless:
                default:
                    return L"C None 000/000/422 1:1 -";
                };
            }

            std::wstring GetStateStringForClosedWithLowerInstanceId() const
            {
                return L"C None 000/000/422 1:0 -";
            }

            std::wstring GetStateStringForICWithoutServiceTypeRegistration() const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    return L"O None 000/000/422 {000:-1} 1:1 S [N/N/N IC U N F 1:1]";

                case ScenarioName::StatefulPersistedAddPrimary:
                case ScenarioName::StatefulVolatileAddPrimary:
                    return L"O None 311/000/422 1:1 S [N/N/P IC U N F 1:1]";

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    return L"O None 000/000/422 1:1 S (sender:2) [N/N/I IC U N F 1:1]";

                default:
                    Assert::CodingError("unknown {0}", static_cast<int>(name_));
                }
            }

            std::wstring GetStateStringForClosing() const
            {
                switch (name_)
                {
                case ScenarioName::Stateless:
                    return L"O None 000/000/422 {000:-1} 1:1 CMHn [N/N/N IC U N F 1:1]";

                case ScenarioName::StatefulPersistedAddPrimary:
                case ScenarioName::StatefulVolatileAddPrimary:
                    return L"O None 000/000/422 1:1 CMHn [N/N/P IC U N F 1:1]";

                case ScenarioName::StatefulVolatileCreateIdleReplica:
                case ScenarioName::StatefulPersistedCreateIdleReplica:
                    return L"O None 000/000/422 1:1 CMHn [N/N/I IC U N F 1:1]";

                case ScenarioName::StatefulPersistedRestart:
                    return L"O None 000/000/422 1:1 CMHn [N/N/P SB U N F 1:1]";

                default:
                    Assert::CodingError("unknown {0}", static_cast<int>(name_));
                }
            }

            std::wstring GetReplicaOpenReplyForStateless(ReplicaOpenReplyType::Enum type) const
            {
                ASSERT_IF(name_ != ScenarioName::Stateless, "Can only be called for stateless");

                switch (type)
                {
                case ReplicaOpenReplyType::Failure:
                case ReplicaOpenReplyType::FailureWithAbort:
                    return L"000/422 [N/N RD U 1:1] GlobalLeaseLost";

                case ReplicaOpenReplyType::Success:
                    return L"000/422 [N/N RD U 1:1] Success";

                case ReplicaOpenReplyType::StateChangedOnDataLoss:
                default:
                    Assert::CodingError("unexpected {0}", static_cast<int>(type));
                }
            }

            std::wstring GetReplicaOpenReplyForStatefulPrimary(ReplicaOpenReplyType::Enum type) const
            {
                ASSERT_IF(name_ != ScenarioName::StatefulVolatileAddPrimary && name_ != ScenarioName::StatefulPersistedAddPrimary, "Can only be called for add primary");

                switch (type)
                {
                case ReplicaOpenReplyType::Failure:
                case ReplicaOpenReplyType::FailureWithAbort:
                    return L"000/422 [N/P RD U 1:1] GlobalLeaseLost";

                case ReplicaOpenReplyType::Success:
                    return L"000/422 [N/P RD U 1:1] Success";

                case ReplicaOpenReplyType::StateChangedOnDataLoss:
                    return L"000/422 [N/P RD U 1:1 2 2] RAProxyStateChangedOnDataLoss";

                default:
                    Assert::CodingError("unexpected {0}", static_cast<int>(type));
                }
            }

            std::wstring GetReplicaOpenReplyForStatefulIdle(ReplicaOpenReplyType::Enum type) const
            {
                ASSERT_IF(name_ != ScenarioName::StatefulPersistedCreateIdleReplica && name_ != ScenarioName::StatefulVolatileCreateIdleReplica, "Can only be called for add primary");

                switch (type)
                {
                case ReplicaOpenReplyType::Failure:
                case ReplicaOpenReplyType::FailureWithAbort:
                    return L"000/422 [N/I RD U 1:1] GlobalLeaseLost";

                case ReplicaOpenReplyType::Success:
                    return L"000/422 [N/I RD U 1:1] Success";

                case ReplicaOpenReplyType::StateChangedOnDataLoss:
                default:
                    Assert::CodingError("unexpected {0}", static_cast<int>(type));
                }
            }

            std::wstring ftShortName_;
            ScenarioName::Enum name_;
        };

        class StateDescription
        {
        public:
            StateDescription(StateName::Enum name)
                : expectedFailureCount_(0),
                expectedFailureCountSTR_(0),
                name_(name)
            {
            }

            StateDescription(StateName::Enum name, int expectedFailureCount)
                : name_(name),
                expectedFailureCount_(expectedFailureCount),
                expectedFailureCountSTR_(0)
            {
            }

            StateDescription(StateName::Enum name, int expectedFailureCount, int expectedFailureCountSTR)
                : name_(name),
                expectedFailureCount_(expectedFailureCount),
                expectedFailureCountSTR_(expectedFailureCountSTR)
            {
            }

            __declspec(property(get = get_Name)) StateName::Enum Name;
            StateName::Enum get_Name() const { return name_; }

            __declspec(property(get = get_ExpectedFailureCount)) int ExpectedFailureCount;
            int get_ExpectedFailureCount() const { return expectedFailureCount_; }

            __declspec(property(get = get_ExpectedFailureCountSTR)) int ExpectedFailureCountSTR;
            int get_ExpectedFailureCountSTR() const { return expectedFailureCountSTR_; }

            __declspec(property(get = get_FTExists)) bool FTExists;
            bool get_FTExists() const { return name_ != StateName::NonExistant; }

            RetryableErrorStateName::Enum GetRetryableErrorStateValue() const
            {
                switch (name_)
                {
                case StateName::NonExistant:
                case StateName::Closed:
                case StateName::ClosedWithLowerInstanceId:
                case StateName::Open:
                case StateName::Deleting:
                case StateName::Dropped:
                    return RetryableErrorStateName::None;

                case StateName::ICWithoutServiceTypeRegistration:
                    return RetryableErrorStateName::ReplicaOpen;

                case StateName::ICWithServiceTypeRegistration:
                    return RetryableErrorStateName::ReplicaOpen;

                case StateName::StandByWithoutServiceTypeRegistration:
                    return RetryableErrorStateName::ReplicaReopen;

                case StateName::StandByWithServiceTypeRegistration:
                    return RetryableErrorStateName::ReplicaReopen;

                case StateName::Closing:
                    return RetryableErrorStateName::ReplicaClose;

                default:
                    Assert::CodingError("Unknown {0}", static_cast<int>(name_));
                }
            }

            RetryableErrorStateName::Enum GetSTRRetryableErrorStateValue() const
            {
                switch (name_)
                {
                case StateName::NonExistant:
                case StateName::Closed:
                case StateName::ClosedWithLowerInstanceId:
                case StateName::Open:
                case StateName::Closing:
                case StateName::Deleting:
                case StateName::Dropped:
                    return RetryableErrorStateName::None;

                case StateName::ICWithoutServiceTypeRegistration:
                    return RetryableErrorStateName::FindServiceRegistrationAtOpen;

                case StateName::ICWithServiceTypeRegistration:
                    return RetryableErrorStateName::None;

                case StateName::StandByWithoutServiceTypeRegistration:
                    return RetryableErrorStateName::FindServiceRegistrationAtReopen;

                case StateName::StandByWithServiceTypeRegistration:
                    return RetryableErrorStateName::None;

                default:
                    Assert::CodingError("Unknown {0}", static_cast<int>(name_));
                }
            }

        private:
            StateName::Enum name_;
            int expectedFailureCount_;
            int expectedFailureCountSTR_;
        };

        class Harness
        {
        public:
            Harness(ScenarioDescription const & scenario)
                : scenario_(scenario)
            {
                test_ = ScenarioTest::Create();
            }

            ~Harness()
            {
                test_->Cleanup();
            }

            void SetFTState(StateDescription const & state)
            {
                TestLog::WriteInfo(wformatString("{0}: Setting FT state {1}", scenario_.Name, state.Name));
                if (!state.FTExists)
                {
                    return;
                }

                auto entry = test_->AddFT(scenario_.FTShortName, scenario_.GetStateString(state.Name));
                entry->State.Test_Data.Data->RetryableErrorStateObj.Test_Set(state.GetRetryableErrorStateValue(), state.ExpectedFailureCount);
                entry->State.Test_Data.Data->ServiceTypeRegistrationRetryableErrorStateObj.Test_Set(state.GetSTRRetryableErrorStateValue(), state.ExpectedFailureCountSTR);
            }

            void Verify(StateDescription const & state)
            {
                TestLog::WriteInfo(wformatString("{0}: Verify FT {1}", scenario_.Name, state.Name));

                if (!state.FTExists)
                {
                    test_->ValidateFTNotPresent(scenario_.FTShortName);
                    return;
                }

                // Validate the FT
                test_->ValidateFT(scenario_.FTShortName, scenario_.GetStateString(state.Name));
                test_->ValidateFTRetryableErrorState(scenario_.FTShortName, state.GetRetryableErrorStateValue(), state.ExpectedFailureCount);
            }

            void VerifySTR(StateDescription const & state)
            {
                TestLog::WriteInfo(wformatString("{0}: Verify FT {1}", scenario_.Name, state.Name));

                if (!state.FTExists)
                {
                    test_->ValidateFTNotPresent(scenario_.FTShortName);
                    return;
                }

                // Validate the FT
                test_->ValidateFT(scenario_.FTShortName, scenario_.GetStateString(state.Name));
                test_->ValidateFTSTRRetryableErrorState(scenario_.FTShortName, state.GetSTRRetryableErrorStateValue(), state.ExpectedFailureCountSTR);
            }

            void VerifyReplicaReopenMessage(ReplicaReopenType::Enum type)
            {
                std::wstring message = scenario_.GetReplicaReopenMessage(type);
                test_->ValidateRAPMessage<MessageType::StatefulServiceReopen>(scenario_.FTShortName, message);
            }

            void VerifyReplicaOpenMessage(ReplicaOpenType::Enum type)
            {
                std::wstring message = scenario_.GetReplicaOpenMessage(type);
                test_->ValidateRAPMessage<MessageType::ReplicaOpen>(scenario_.FTShortName, message);
            }

            void VerifyNoRAPMessage()
            {
                test_->ValidateNoRAPMessages();
            }

            void VerifyNoHealthEvent()
            {
                test_->ValidateNoReplicaHealthEvent();
            }

            void VerifyClosedHealthEvent()
            {
                test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Close, scenario_.FTShortName, scenario_.ReplicaId, scenario_.ReplicaInstanceId);
            }

            void VerifyWarningHealthEvent(ReplicaOpenReplyType::Enum replyType)
            {
                auto error = scenario_.GetErrorCode(replyType);
                VerifyWarningHealthEvent(error);
            }

            void VerifyWarningHealthEvent(ReplicaReopenReplyType::Enum replyType)
            {
                auto error = scenario_.GetErrorCode(replyType);
                VerifyWarningHealthEvent(error);
            }

            void VerifyWarningHealthEvent(FindServiceTypeRegistrationError::CategoryName::Enum category)
            {
                auto error = FindServiceTypeRegistrationError::Create(category).Error.ReadValue();
                VerifyWarningHealthEvent(error);
            }

            void VerifyFSTWarningHealthEvent(FindServiceTypeRegistrationError::CategoryName::Enum category)
            {
                auto error = FindServiceTypeRegistrationError::Create(category).Error.ReadValue();
                VerifyFSTWarningHealthEvent(error);
            }

            void VerifyWarningHealthEvent(ErrorCodeValue::Enum error)
            {
                test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::OpenWarning, scenario_.FTShortName, scenario_.ReplicaId, scenario_.ReplicaInstanceId, error);
            }

            void VerifyFSTWarningHealthEvent(ErrorCodeValue::Enum error)
            {
                test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::ServiceTypeRegistrationWarning, scenario_.FTShortName, scenario_.ReplicaId, scenario_.ReplicaInstanceId, error);
            }

            void VerifyOKHealthEvent()
            {
                test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::OK, scenario_.FTShortName, scenario_.ReplicaId, scenario_.ReplicaInstanceId, ErrorCodeValue::Success);
            }

            void VerifyClearWarningHealthEvent()
            {
                test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::ClearOpenWarning, scenario_.FTShortName, scenario_.ReplicaId, scenario_.ReplicaInstanceId, ErrorCodeValue::Success);
            }

            void VerifyFSTClearWarningHealthEvent()
            {
                test_->ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::ClearServiceTypeRegistrationWarning, scenario_.FTShortName, scenario_.ReplicaId, scenario_.ReplicaInstanceId, ErrorCodeValue::Success);
            }

            void VerifyNoRAMessage()
            {
                test_->ValidateNoRAMessage();
            }

            void VerifyNoFMMessage()
            {
                test_->ValidateNoFMMessages();
                test_->ValidateNoFmmMessages();
            }

            void VerifyNoFindServiceTypeRegistrationCall()
            {
                test_->HostingHelper.HostingObj.FindServiceTypeApi.VerifyNoCalls();
            }

            void VerifyFailureMessageOnFSRFailure(FindServiceTypeRegistrationError::CategoryName::Enum category)
            {
                // request fm work
                test_->StateItemHelpers.FMMessageRetryHelperObj.Request(*FailoverManagerId::Fm);
                test_->DrainJobQueues();
                scenario_.ValidateFailureMessageOnFSRFailure(*test_, category);
            }

            void VerifyFailureMessageAfterReplicaReopenFailure()
            {
                scenario_.ValidateFailureMessageOnReplicaReopenFailure(*test_);
            }

            void VerifyFailureMessageAfterReplicaOpenFailure(ReplicaOpenReplyType::Enum type)
            {
                scenario_.ValidateFailureMessageOnReplicaOpenFailure(*test_, type);
            }

            void VerifySuccessMessageSent()
            {
                scenario_.ValidateSuccessMessageSent(*test_);
            }

            void PerformReplicaReopenReply(ReplicaReopenReplyType::Enum type)
            {
                std::wstring message = scenario_.GetReplicaReopenReply(type);
                test_->ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(scenario_.FTShortName, message);
            }

            void MarkDeleted()
            {
                auto & ft = test_->GetFT(scenario_.FTShortName);
                ft.Test_SetLocalReplicaDeleted(true);
            }

            void PerformReplicaOpenReply(ReplicaOpenReplyType::Enum type)
            {
                std::wstring message = scenario_.GetReplicaOpenReply(type);
                test_->ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(scenario_.FTShortName, message);
            }

            void PerformExternalTrigger()
            {
                TestLog::WriteInfo(wformatString("{0}: External Trigger", scenario_.Name));

                scenario_.PerformExternalTrigger(*test_);
            }

            void PerformLocalRetry()
            {
                TestLog::WriteInfo(wformatString("{0}: Local Retry", scenario_.Name));
                scenario_.PerformLocalRetry(*test_);
            }

            void SetFindServiceTypeRegistrationState(FindServiceTypeRegistrationError::CategoryName::Enum category)
            {
                test_->SetFindServiceTypeRegistrationState(scenario_.FTShortName, category);
            }

            void SetIncrementUsageCountError()
            {
                test_->UTContext.Hosting.IncrementApi.SetCompleteSynchronouslyWithError(ErrorCodeValue::FabricAlreadyInTargetVersion);
            }

            void SetRetryableErrorStateThreshold(RetryableErrorStateName::Enum e, int warningThreshold, int dropThreshold)
            {
                auto & ft = test_->GetFT(scenario_.FTShortName);

                ft.RetryableErrorStateObj.Test_SetThresholds(e, warningThreshold, dropThreshold, INT_MAX, INT_MAX);
            }

            void SetSTRRetryableErrorStateThreshold(RetryableErrorStateName::Enum e, int warningThreshold, int dropThreshold)
            {
                auto & ft = test_->GetFT(scenario_.FTShortName);

                ft.ServiceTypeRegistrationRetryableErrorStateObj.Test_SetThresholds(e, warningThreshold, dropThreshold, INT_MAX, INT_MAX);
            }

            void InvokeServiceTypeRegistered()
            {
                test_->ProcessServiceTypeRegisteredAndDrain(scenario_.FTShortName);
            }

            void DeactivateNode()
            {
                test_->DeactivateNode(2);
            }

            void VerifyClosing()
            {
                Verify(StateDescription(StateName::Closing));
                VerifyNoRAMessage();
                VerifyNoHealthEvent();
                VerifyNoFindServiceTypeRegistrationCall();
            }

            void VerifyClosed()
            {
                Verify(StateDescription(StateName::Closed));
            }
        private:

            ScenarioDescription const scenario_;
            ScenarioTestUPtr test_;
        };

    public:
        void FTCreationTestHelper(StateName::Enum initial, ScenarioName::Enum name);

        void ExternalRetryInICTestHelper(StateName::Enum initial, ScenarioName::Enum name);
        void RetryInICWithoutRegistrationIsNoOpTestHelper(ScenarioName::Enum name);

        void RetryInICWithRegistrationDoesNotRetryMessageToRAPTestHelper(ScenarioName::Enum name);

        void ErrorFromFSRReturnsErrorToSenderAndClosesFTTestHelper(ScenarioName::Enum name, FindServiceTypeRegistrationError::CategoryName::Enum category);

        void FailureToIncrementUsageCountCausesRetryTestHelper(ScenarioName::Enum name);

        void RetryableErrorInFSRIncrementsCountIfBelowThresholdTestHelper(ScenarioName::Enum name);

        void RetryableErrorInFSRIncrementsCountAndReportsWarningIfAtWarningThresholdTestHelper(ScenarioName::Enum name);

        void RetryableErrorInFSRDoesNotReportMultipleWarningsTestHelper(ScenarioName::Enum name);

        void SuccessAfterHealthReportWarningClearsHealthReportTestHelper(ScenarioName::Enum name);

        void ServiceTypeRegisteredSendsReplicaOpenMessageTestHelper(ScenarioName::Enum name);

        void SuccessAtFSRSendsMessageToRAPTestHelper(ScenarioName::Enum name);

        void ExceedThresholdAtFSRDropsReplicaTestHelper(ScenarioName::Enum name);

        void RetryWithServiceTypeRegistrationSendsReplicaOpenMessageTestHelper(ScenarioName::Enum name);

        void FinalRetryWithServiceTypeRegistrationSendsReplicaOpenMessageWithAbortTestHelper(ScenarioName::Enum name);

        void SuccessFromOpenSendsReplyBackToSourceTestHelper(ScenarioName::Enum name);

        void StateChangedOnDataLossFromAddPrimarySendsReplyBackTestHelper(ScenarioName::Enum name);

        void SuccessFromOpenReplyClearsWarningHealthReportTestHelper(ScenarioName::Enum name);

        void ExceedWarningThresholdReportsWarningTestHelper(ScenarioName::Enum name);

        void MultipleWarningsAreNotReportedAtOpenTestHelper(ScenarioName::Enum name);

        void ErrorInOpenIncrementsCountIfBelowThresholdTestHelper(ScenarioName::Enum name);

        void ErrorInOpenDropsReplicaIfAtThresholdTestHelper(ScenarioName::Enum name);

        void DeactivatedNodeAtOpenReplyClosesTheReplicaImmediatelyOnFailureTestHelper(ScenarioName::Enum name);

        void DeactivatedNodeAtOpenReplyClosesTheReplicaOnSuccessTestHelper(ScenarioName::Enum name);

        void RetryableOrUnknownErrorIsNoOpForSBTestHelper(ScenarioName::Enum name, FindServiceTypeRegistrationError::CategoryName::Enum);

        void FatalErrorWithoutRegistrationDropsReplicaForSBTestHelper(ScenarioName::Enum name);

        void ErrorCountExceedingThresholdReportsHealthForSBTestHelper(ScenarioName::Enum name);

        void MultipleWarningHealthReportsAreNotSentForSBTestHelper(ScenarioName::Enum name);

        void ServiceTypeRegisteredSendsReopenMessageTestHelper(ScenarioName::Enum name);

        void SuccessFSRSendsReopenMessageAndUpdatesStateForSBTestHelper(ScenarioName::Enum name);

        void SuccessFSRClearsHealthReportAndSendsReopenIfHealthWasReportedForSBTestHelper(ScenarioName::Enum name);

        void ReopenMessageRetrySendsMessageWithoutAbortFlagTestHelper(ScenarioName::Enum name);

        void FinalReopenMessageRetrySendsMessageWithAbortFlagTestHelper(ScenarioName::Enum name);

        void FailureToIncrementUsageCountCausesRetryAtReopenTestHelper(ScenarioName::Enum name);

        void FailureInFSRForSBAfterThresholdDropsReplicaTestHelper(ScenarioName::Enum name);

        void FailureInReopenIncrementsCountTestHelper(ScenarioName::Enum name);

        void FailureInReopenReportsHealthTestHelper(ScenarioName::Enum name);

        void FailureInReopenDropsReplicaTestHelper(ScenarioName::Enum name);

        void SuccessfulReopenAfterHealthClearsHealthReportTestHelper(ScenarioName::Enum name);

        void SuccessfulReopenSendsResponseTestHelper(ScenarioName::Enum name);

        void DeactivatedNodeStartsCloseAfterSuccessfulReopenTestHelper(ScenarioName::Enum name);

    protected:
        void ExecuteAllReopenScenarios(std::function<void(ScenarioName::Enum)> func);
        void ExecuteAllOpenScenarios(std::function<void(ScenarioName::Enum)> func);
        void ExecuteScenarios(ScenarioName::Enum arr[], std::function<void(ScenarioName::Enum)> func);

        void ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            Harness & h,
            FindServiceTypeRegistrationError::CategoryName::Enum error,
            int initialErrorCount,
            int warningThreshold,
            int dropThreshold);

        void ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(
            Harness & h,
            FindServiceTypeRegistrationError::CategoryName::Enum error,
            int initialErrorCount,
            int warningThreshold,
            int dropThreshold);

        void ExecuteFindServiceTypeRegistrationWithErrorTest(
            Harness & h,
            StateName::Enum initial,
            FindServiceTypeRegistrationError::CategoryName::Enum error,
            int initialErrorCount,
            int warningThreshold,
            int dropThreshold);

        void ExecuteOpenWithErrortest(
            Harness & h,
            ReplicaOpenReplyType::Enum type,
            int initialErrorCount,
            int warningThreshold,
            int dropThreshold);

        void ExecuteReopenWithErrorTest(
            Harness & h,
            ReplicaReopenReplyType::Enum type,
            int initialErrorCount,
            int warningThreshold,
            int dropThreshold);
    };

    void TestStateMachine_ReplicaCreation::ExecuteAllOpenScenarios(std::function<void(ScenarioName::Enum)> func)
    {
        func(ScenarioName::Stateless);
        func(ScenarioName::StatefulPersistedAddPrimary);
        func(ScenarioName::StatefulPersistedCreateIdleReplica);
        func(ScenarioName::StatefulVolatileAddPrimary);
        func(ScenarioName::StatefulVolatileCreateIdleReplica);
    }

    void TestStateMachine_ReplicaCreation::ExecuteAllReopenScenarios(std::function<void(ScenarioName::Enum)> func)
    {
        func(ScenarioName::StatefulPersistedRestart);
    }

    void TestStateMachine_ReplicaCreation::ExecuteFindServiceTypeRegistrationWithErrorTest(
        Harness & harness,
        StateName::Enum initial,
        FindServiceTypeRegistrationError::CategoryName::Enum error,
        int initialErrorCount,
        int warningThreshold,
        int dropThreshold)
    {
        auto initState = StateDescription(initial, initialErrorCount, initialErrorCount);
        harness.SetFTState(initState);
        harness.SetRetryableErrorStateThreshold(initState.GetRetryableErrorStateValue(), INT_MAX, INT_MAX);
        harness.SetSTRRetryableErrorStateThreshold(initState.GetSTRRetryableErrorStateValue(), warningThreshold, dropThreshold);
        harness.SetFindServiceTypeRegistrationState(error);

        harness.PerformLocalRetry();
    }

    void TestStateMachine_ReplicaCreation::ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(
        Harness & harness,
        FindServiceTypeRegistrationError::CategoryName::Enum error,
        int initialErrorCount,
        int warningThreshold,
        int dropThreshold)
    {
        ExecuteFindServiceTypeRegistrationWithErrorTest(harness, StateName::StandByWithoutServiceTypeRegistration, error, initialErrorCount, warningThreshold, dropThreshold);
    }

    void TestStateMachine_ReplicaCreation::ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
        Harness & harness,
        FindServiceTypeRegistrationError::CategoryName::Enum error,
        int initialErrorCount,
        int warningThreshold,
        int dropThreshold)
    {
        ExecuteFindServiceTypeRegistrationWithErrorTest(harness, StateName::ICWithoutServiceTypeRegistration, error, initialErrorCount, warningThreshold, dropThreshold);
    }

    void TestStateMachine_ReplicaCreation::ExecuteOpenWithErrortest(
        Harness & harness,
        ReplicaOpenReplyType::Enum type,
        int initialErrorCount,
        int warningThreshold,
        int dropThreshold)
    {
        harness.SetFTState(StateDescription(StateName::ICWithServiceTypeRegistration, initialErrorCount));
        harness.SetRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaOpen, warningThreshold, dropThreshold);
        harness.PerformReplicaOpenReply(type);
    }

    void TestStateMachine_ReplicaCreation::ExecuteReopenWithErrorTest(
        Harness & harness,
        ReplicaReopenReplyType::Enum type,
        int initialErrorCount,
        int warningThreshold,
        int dropThreshold)
    {
        harness.SetFTState(StateDescription(StateName::StandByWithServiceTypeRegistration, initialErrorCount));
        harness.SetRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaReopen, warningThreshold, dropThreshold);
        harness.PerformReplicaReopenReply(type);
    }

    void TestStateMachine_ReplicaCreation::FTCreationTestHelper(StateName::Enum initial, ScenarioName::Enum name)
    {
        // Verify that from an initial state the FT goes into the created state and FSR is called
        Harness harness(ScenarioDescription::Create(name));

        harness.SetFTState(StateDescription(initial));
        harness.SetFindServiceTypeRegistrationState(FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen);
        harness.PerformExternalTrigger();

        harness.VerifySTR(StateDescription(StateName::ICWithoutServiceTypeRegistration, 0, 1));
        harness.VerifyOKHealthEvent();
        harness.VerifyNoRAMessage();
        harness.VerifyNoFMMessage();
        harness.VerifyNoRAPMessage();
    }

    void TestStateMachine_ReplicaCreation::ExternalRetryInICTestHelper(StateName::Enum initial, ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        harness.SetFTState(StateDescription(initial));
        harness.PerformExternalTrigger();

        harness.Verify(StateDescription(initial));
        harness.VerifyNoRAPMessage();
        harness.VerifyNoRAMessage();
        harness.VerifyNoHealthEvent();
        harness.VerifyNoFindServiceTypeRegistrationCall();
    }

    void TestStateMachine_ReplicaCreation::ErrorFromFSRReturnsErrorToSenderAndClosesFTTestHelper(ScenarioName::Enum name, FindServiceTypeRegistrationError::CategoryName::Enum category)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            harness,
            category,
            1,
            INT_MAX,
            INT_MAX);

        harness.Verify(StateDescription(StateName::Closed));
        harness.VerifyClosedHealthEvent();
        harness.VerifyFailureMessageOnFSRFailure(category);
    }

    void TestStateMachine_ReplicaCreation::FailureToIncrementUsageCountCausesRetryTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        auto initState = StateDescription(StateName::ICWithoutServiceTypeRegistration, 1);
        harness.SetFTState(initState);
        harness.SetRetryableErrorStateThreshold(initState.GetRetryableErrorStateValue(), 5, 10);
        harness.SetFindServiceTypeRegistrationState(FindServiceTypeRegistrationError::CategoryName::Success);
        harness.SetIncrementUsageCountError();
        harness.PerformLocalRetry();

        harness.Verify(initState);
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::RetryableErrorInFSRIncrementsCountIfBelowThresholdTestHelper(ScenarioName::Enum name)
    {
        auto category = FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            harness,
            category,
            5, // initial
            7, // Warning
            8);  // Drop

        int finalErrorCountExpected = 6;

        harness.VerifySTR(StateDescription(StateName::ICWithoutServiceTypeRegistration, 0, finalErrorCountExpected));
        harness.VerifyNoHealthEvent();
        harness.VerifyNoRAPMessage();
    }

    void TestStateMachine_ReplicaCreation::ExceedThresholdAtFSRDropsReplicaTestHelper(ScenarioName::Enum name)
    {
        auto category = FindServiceTypeRegistrationError::CategoryName::FatalErrorForOpen;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            harness,
            category,
            5, // initial
            INT_MAX, // Warning
            6);  // Drop

        harness.VerifySTR(StateDescription(StateName::Closed));
        harness.VerifyFailureMessageOnFSRFailure(category);
        harness.VerifyClosedHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::RetryableErrorInFSRIncrementsCountAndReportsWarningIfAtWarningThresholdTestHelper(ScenarioName::Enum name)
    {
        auto category = FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            harness,
            category,
            5, // initial
            6, // Warning
            INT_MAX);  // Drop

        harness.VerifySTR(StateDescription(StateName::ICWithoutServiceTypeRegistration, 0, 6));
        harness.VerifyNoRAPMessage();
        harness.VerifyFSTWarningHealthEvent(category);
    }

    void TestStateMachine_ReplicaCreation::RetryableErrorInFSRDoesNotReportMultipleWarningsTestHelper(ScenarioName::Enum name)
    {
        auto category = FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpen;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            harness,
            category,
            6, // initial
            6, // Warning
            INT_MAX);  // Drop

        harness.VerifySTR(StateDescription(StateName::ICWithoutServiceTypeRegistration, 0, 7));
        harness.VerifyNoRAPMessage();
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::SuccessAfterHealthReportWarningClearsHealthReportTestHelper(ScenarioName::Enum name)
    {
        auto category = FindServiceTypeRegistrationError::CategoryName::Success;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            harness,
            category,
            7, // initial
            6, // Warning
            INT_MAX);  // Drop

        harness.VerifySTR(StateDescription(StateName::ICWithServiceTypeRegistration));
        harness.VerifyReplicaOpenMessage(ReplicaOpenType::NormalRetry);
        harness.VerifyFSTClearWarningHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::ServiceTypeRegisteredSendsReplicaOpenMessageTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        harness.SetFTState(StateDescription(StateName::ICWithoutServiceTypeRegistration));
        harness.InvokeServiceTypeRegistered();
        harness.VerifySTR(StateDescription(StateName::ICWithServiceTypeRegistration));
        harness.VerifyReplicaOpenMessage(ReplicaOpenType::NormalRetry);
    }

    void TestStateMachine_ReplicaCreation::SuccessAtFSRSendsMessageToRAPTestHelper(ScenarioName::Enum name)
    {
        auto category = FindServiceTypeRegistrationError::CategoryName::Success;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtOpenWithErrorTest(
            harness,
            category,
            5, // initial
            6, // Warning
            INT_MAX);  // Drop

        harness.VerifySTR(StateDescription(StateName::ICWithServiceTypeRegistration));
        harness.VerifyReplicaOpenMessage(ReplicaOpenType::NormalRetry);
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::RetryWithServiceTypeRegistrationSendsReplicaOpenMessageTestHelper(ScenarioName::Enum name)
    {
        StateDescription initial(StateName::ICWithServiceTypeRegistration, 1);

        Harness harness(ScenarioDescription::Create(name));
        harness.SetFTState(initial);

        harness.PerformLocalRetry();

        harness.Verify(initial);
        harness.VerifyNoFindServiceTypeRegistrationCall();
        harness.VerifyNoHealthEvent();
        harness.VerifyNoFMMessage();
        harness.VerifyNoRAMessage();
        harness.VerifyReplicaOpenMessage(ReplicaOpenType::NormalRetry);
    }

    void TestStateMachine_ReplicaCreation::FinalRetryWithServiceTypeRegistrationSendsReplicaOpenMessageWithAbortTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        harness.SetFTState(StateDescription(StateName::ICWithServiceTypeRegistration, 1));
        harness.SetRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaOpen, 100, 2);
        harness.PerformLocalRetry();

        harness.Verify(StateDescription(StateName::ICWithServiceTypeRegistration, 1));
        harness.VerifyNoFindServiceTypeRegistrationCall();
        harness.VerifyNoHealthEvent();
        harness.VerifyNoFMMessage();
        harness.VerifyNoRAMessage();
        harness.VerifyReplicaOpenMessage(ReplicaOpenType::FinalRetry);
    }

    void TestStateMachine_ReplicaCreation::SuccessFromOpenSendsReplyBackToSourceTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        ExecuteOpenWithErrortest(harness, ReplicaOpenReplyType::Success, 0, INT_MAX, INT_MAX);
        harness.Verify(StateDescription(StateName::Open));
        harness.VerifyNoRAPMessage();
        harness.VerifyNoHealthEvent();
        harness.VerifySuccessMessageSent();
    }

    void TestStateMachine_ReplicaCreation::StateChangedOnDataLossFromAddPrimarySendsReplyBackTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        ExecuteOpenWithErrortest(harness, ReplicaOpenReplyType::StateChangedOnDataLoss, 0, INT_MAX, INT_MAX);
        harness.Verify(StateDescription(StateName::Open));
        harness.VerifyNoRAPMessage();
        harness.VerifyNoHealthEvent();
        harness.VerifySuccessMessageSent();
    }

    void TestStateMachine_ReplicaCreation::ErrorInOpenIncrementsCountIfBelowThresholdTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        ExecuteOpenWithErrortest(harness, ReplicaOpenReplyType::Failure, 5, 10, 20);

        harness.Verify(StateDescription(StateName::ICWithServiceTypeRegistration, 6));
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::ErrorInOpenDropsReplicaIfAtThresholdTestHelper(ScenarioName::Enum name)
    {
        auto replicaOpenReplyType = ReplicaOpenReplyType::FailureWithAbort;

        Harness harness(ScenarioDescription::Create(name));
        ExecuteOpenWithErrortest(harness, replicaOpenReplyType, 5, INT_MAX, 6);

        harness.Verify(StateDescription(StateName::Closed));
        harness.VerifyClosedHealthEvent();
        harness.VerifyFailureMessageAfterReplicaOpenFailure(replicaOpenReplyType);
    }

    void TestStateMachine_ReplicaCreation::SuccessFromOpenReplyClearsWarningHealthReportTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        ExecuteOpenWithErrortest(harness, ReplicaOpenReplyType::Success, 6, 6, INT_MAX);

        harness.Verify(StateDescription(StateName::Open));
        harness.VerifyClearWarningHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::ExceedWarningThresholdReportsWarningTestHelper(ScenarioName::Enum name)
    {
        auto replicaOpenReplyType = ReplicaOpenReplyType::Failure;
        Harness harness(ScenarioDescription::Create(name));
        ExecuteOpenWithErrortest(harness, replicaOpenReplyType, 5, 6, INT_MAX);

        harness.Verify(StateDescription(StateName::ICWithServiceTypeRegistration, 6));
        harness.VerifyWarningHealthEvent(replicaOpenReplyType);
        harness.VerifyNoFMMessage();
        harness.VerifyNoRAMessage();
        harness.VerifyNoRAPMessage();
    }

    void TestStateMachine_ReplicaCreation::MultipleWarningsAreNotReportedAtOpenTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        ExecuteOpenWithErrortest(harness, ReplicaOpenReplyType::Failure, 6, 6, INT_MAX);

        harness.Verify(StateDescription(StateName::ICWithServiceTypeRegistration, 7));
        harness.VerifyNoHealthEvent();
        harness.VerifyNoFMMessage();
        harness.VerifyNoRAMessage();
        harness.VerifyNoRAPMessage();
    }

    void TestStateMachine_ReplicaCreation::DeactivatedNodeAtOpenReplyClosesTheReplicaImmediatelyOnFailureTestHelper(ScenarioName::Enum name)
    {
        // NOTE: This also verifies no health event
        Harness harness(ScenarioDescription::Create(name));
        harness.DeactivateNode();
        ExecuteOpenWithErrortest(harness, ReplicaOpenReplyType::Failure, 5, 6, 7);

        harness.VerifyClosing();
        harness.VerifyFailureMessageAfterReplicaOpenFailure(ReplicaOpenReplyType::Failure);
    }

    void TestStateMachine_ReplicaCreation::DeactivatedNodeAtOpenReplyClosesTheReplicaOnSuccessTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));
        harness.DeactivateNode();
        ExecuteOpenWithErrortest(harness, ReplicaOpenReplyType::Success, 5, 6, 7);
        harness.PerformReplicaOpenReply(ReplicaOpenReplyType::Success);

        harness.VerifyClosing();
    }

    void TestStateMachine_ReplicaCreation::RetryableOrUnknownErrorIsNoOpForSBTestHelper(ScenarioName::Enum name, FindServiceTypeRegistrationError::CategoryName::Enum e)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(harness, e, 5, 8, 10);

        harness.VerifySTR(StateDescription(StateName::StandByWithoutServiceTypeRegistration, 0, 6));
        harness.VerifyNoRAPMessage();
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::FatalErrorWithoutRegistrationDropsReplicaForSBTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(harness, FindServiceTypeRegistrationError::CategoryName::FatalErrorForReopen, 5, 8, 10);

        harness.Verify(StateDescription(StateName::Dropped));
        harness.VerifyNoRAPMessage();
        harness.VerifyFailureMessageOnFSRFailure(FindServiceTypeRegistrationError::CategoryName::RetryableErrorForReopen);
        harness.VerifyClosedHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::ErrorCountExceedingThresholdReportsHealthForSBTestHelper(ScenarioName::Enum name)
    {
        auto category = FindServiceTypeRegistrationError::CategoryName::RetryableErrorForReopen;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(harness, category, 5, 6, 10);

        harness.VerifySTR(StateDescription(StateName::StandByWithoutServiceTypeRegistration, 0, 6));
        harness.VerifyFSTWarningHealthEvent(category);
    }

    void TestStateMachine_ReplicaCreation::MultipleWarningHealthReportsAreNotSentForSBTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(harness, FindServiceTypeRegistrationError::CategoryName::RetryableErrorForReopen, 6, 6, 10);

        harness.VerifySTR(StateDescription(StateName::StandByWithoutServiceTypeRegistration, 0, 7));
        harness.VerifyNoRAPMessage();
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::ServiceTypeRegisteredSendsReopenMessageTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        harness.SetFTState(StateDescription(StateName::StandByWithoutServiceTypeRegistration));
        harness.InvokeServiceTypeRegistered();

        harness.VerifySTR(StateDescription(StateName::StandByWithServiceTypeRegistration));
        harness.VerifyReplicaReopenMessage(ReplicaReopenType::NormalRetry);
    }

    void TestStateMachine_ReplicaCreation::SuccessFSRSendsReopenMessageAndUpdatesStateForSBTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(harness, FindServiceTypeRegistrationError::CategoryName::Success, 5, 6, 10);

        harness.VerifySTR(StateDescription(StateName::StandByWithServiceTypeRegistration));
        harness.VerifyReplicaReopenMessage(ReplicaReopenType::NormalRetry);
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::SuccessFSRClearsHealthReportAndSendsReopenIfHealthWasReportedForSBTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(harness, FindServiceTypeRegistrationError::CategoryName::Success, 6, 6, 10);

        harness.VerifySTR(StateDescription(StateName::StandByWithServiceTypeRegistration));
        harness.VerifyReplicaReopenMessage(ReplicaReopenType::NormalRetry);
        harness.VerifyFSTClearWarningHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::FailureInFSRForSBAfterThresholdDropsReplicaTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteFindServiceTypeRegistrationAtReopenWithErrorTest(harness, FindServiceTypeRegistrationError::CategoryName::RetryableErrorForReopen, 6, 6, 7);

        harness.VerifySTR(StateDescription(StateName::Dropped));
        harness.VerifyNoRAPMessage();
        harness.VerifyFailureMessageOnFSRFailure(FindServiceTypeRegistrationError::CategoryName::RetryableErrorForReopen);
        harness.VerifyClosedHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::ReopenMessageRetrySendsMessageWithoutAbortFlagTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        harness.SetFTState(StateDescription(StateName::StandByWithServiceTypeRegistration, 1));
        harness.SetRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaReopen, 100, 3);

        harness.PerformLocalRetry();

        harness.Verify(StateDescription(StateName::StandByWithServiceTypeRegistration, 1));
        harness.VerifyReplicaReopenMessage(ReplicaReopenType::NormalRetry);
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::FinalReopenMessageRetrySendsMessageWithAbortFlagTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        harness.SetFTState(StateDescription(StateName::StandByWithServiceTypeRegistration, 1));
        harness.SetRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaReopen, 100, 2);

        harness.PerformLocalRetry();

        harness.Verify(StateDescription(StateName::StandByWithServiceTypeRegistration, 1));
        harness.VerifyReplicaReopenMessage(ReplicaReopenType::FinalRetry);
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::FailureToIncrementUsageCountCausesRetryAtReopenTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        auto initState = StateDescription(StateName::StandByWithoutServiceTypeRegistration, 1);
        harness.SetFTState(initState);
        harness.SetRetryableErrorStateThreshold(initState.GetRetryableErrorStateValue(), 5, 10);
        harness.SetFindServiceTypeRegistrationState(FindServiceTypeRegistrationError::CategoryName::Success);
        harness.SetIncrementUsageCountError();
        harness.PerformLocalRetry();

        harness.Verify(initState);
        harness.VerifyNoHealthEvent();
    }

    void TestStateMachine_ReplicaCreation::FailureInReopenIncrementsCountTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteReopenWithErrorTest(harness, ReplicaReopenReplyType::Failure, 5, 8, 8);

        harness.Verify(StateDescription(StateName::StandByWithServiceTypeRegistration, 6));
        harness.VerifyNoHealthEvent();
        harness.VerifyNoFMMessage();
    }

    void TestStateMachine_ReplicaCreation::FailureInReopenReportsHealthTestHelper(ScenarioName::Enum name)
    {
        auto msgType = ReplicaReopenReplyType::Failure;
        Harness harness(ScenarioDescription::Create(name));

        ExecuteReopenWithErrorTest(harness, msgType, 7, 8, 9);

        harness.Verify(StateDescription(StateName::StandByWithServiceTypeRegistration, 8));
        harness.VerifyWarningHealthEvent(msgType);
        harness.VerifyNoFMMessage();
    }

    void TestStateMachine_ReplicaCreation::FailureInReopenDropsReplicaTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteReopenWithErrorTest(harness, ReplicaReopenReplyType::FailureWithAbort, 8, 8, 9);

        harness.Verify(StateDescription(StateName::Dropped));
        harness.VerifyClosedHealthEvent();
        harness.VerifyFailureMessageAfterReplicaReopenFailure();
    }

    void TestStateMachine_ReplicaCreation::SuccessfulReopenAfterHealthClearsHealthReportTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteReopenWithErrorTest(harness, ReplicaReopenReplyType::Success, 8, 8, 10);

        harness.Verify(StateDescription(StateName::Open));
        harness.VerifyClearWarningHealthEvent();
        harness.VerifySuccessMessageSent();
    }

    void TestStateMachine_ReplicaCreation::SuccessfulReopenSendsResponseTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        ExecuteReopenWithErrorTest(harness, ReplicaReopenReplyType::Success, 4, 8, 9);

        harness.Verify(StateDescription(StateName::Open));
        harness.VerifyNoHealthEvent();
        harness.VerifySuccessMessageSent();
    }

    void TestStateMachine_ReplicaCreation::DeactivatedNodeStartsCloseAfterSuccessfulReopenTestHelper(ScenarioName::Enum name)
    {
        Harness harness(ScenarioDescription::Create(name));

        harness.SetFTState(StateDescription(StateName::StandByWithServiceTypeRegistration));
        harness.DeactivateNode();

        harness.PerformReplicaReopenReply(ReplicaReopenReplyType::Success);

        harness.Verify(StateDescription(StateName::Closing));
        harness.VerifyNoHealthEvent();
        harness.VerifyNoFMMessage();
    }

    namespace StateMachine
    {

namespace TestStateMachine_ReplicaCreationSuite
{
struct Cases : TestStateMachine_ReplicaCreation
{
    void InitialFTCreationFromNullTest();
    void FTCreationFromEarlierClosedTest();
    void RetryInICWithoutRegistrationIsNoOpTest();
    void RetryInICWithRegistrationIsNoOpTest();
    void FatalErrorFromFSRReturnsErrorToSenderAndClosesFTTest();
    void UnknownErrorFromFSRReturnsErrorToSenderAndClosesFTTest();
    void FailureToIncrementUsageCountCausesRetryTest();
    void RetryableErrorInFSRIncrementsCountIfBelowThresholdTest();
    void ExceedThresholdAtFSRDropsReplicaTest();
    void RetryableErrorInFSRIncrementsCountAndReportsWarningIfAtWarningThresholdTest();
    void RetryableErrorInFSRDoesNotReportMultipleWarningsTest();
    void SuccessAfterHealthReportWarningClearsHealthReportTest();
    void ServiceTypeRegisteredSendsReplicaOpenMessageTest();
    void SuccessAtFSRSendsMessageToRAPTest();
    void RetryWithServiceTypeRegistrationSendsReplicaOpenMessage();
    void FinalRetryWithServiceTypeRegistrationSendsReplicaOpenMessageWithAbortTest();
    void SuccessFromOpenSendsReplyBackToSourceTest();
    void StateChangedOnDataLossFromAddPrimarySendsReplyBackTest();
    void ErrorInOpenIncrementsCountIfBelowThresholdTest();
    void ErrorInOpenDropsReplicaIfAtThresholdTest();
    void SuccessFromOpenReplyClearsWarningHealthReportTest();
    void ExceedWarningThresholdReportsWarningTest();
    void MultipleWarningsAreNotReportedAtOpenTest();
    void DeactivatedNodeAtOpenReplyClosesTheReplicaImmediatelyOnFailureTest();
    void DeactivatedNodeAtOpenReplyClosesTheReplicaOnSuccessTest();
    void RetryWithoutRegistrationIsNoOpForSBTest();
    void UnknownErrorWithoutRegistrationIsNoOpForSBTest();
    void FatalErrorWithoutRegistrationDropsReplicaForSBTest();
    void ErrorCountExceedingThresholdReportsHealthForSBTest();
    void MultipleWarningHealthReportsAreNotSentForSBTest();
    void ServiceTypeRegisteredSendsReopenMessageTest();
    void SuccessFSRSendsReopenMessageAndUpdatesStateForSBTest();
    void SuccessFSRClearsHealthReportAndSendsReopenIfHealthWasReportedForSBTest();
    void FailureInFSRForSBAfterThresholdDropsReplicaTest();
    void ReopenMessageRetrySendsMessageWithoutAbortFlagTestHelper1();
    void FinalReopenMessageRetrySendsMessageWithAbortFlagTest();
    void FailureToIncrementUsageCountCausesRetryAtReopenTest();
    void FailureInReopenIncrementsCountTest();
    void FailureInReopenReportsHealthTest();
    void FailureInReopenDropsReplicaTest();
    void SuccessfulReopenAfterHealthClearsHealthReportTest();
    void SuccessfulReopenSendsResponseTest();
    void DeactivatedNodeStartsCloseAfterSuccessfulReopenTest();
};

    void Cases::InitialFTCreationFromNullTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { FTCreationTestHelper(StateName::NonExistant, e); });
    }

    void Cases::FTCreationFromEarlierClosedTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { FTCreationTestHelper(StateName::ClosedWithLowerInstanceId, e); });
    }

    void Cases::RetryInICWithoutRegistrationIsNoOpTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ExternalRetryInICTestHelper(StateName::ICWithoutServiceTypeRegistration, e); });
    }

    void Cases::RetryInICWithRegistrationIsNoOpTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ExternalRetryInICTestHelper(StateName::ICWithServiceTypeRegistration, e); });
    }

    void Cases::FatalErrorFromFSRReturnsErrorToSenderAndClosesFTTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ErrorFromFSRReturnsErrorToSenderAndClosesFTTestHelper(e, FindServiceTypeRegistrationError::CategoryName::FatalErrorForOpen); });
    }

    void Cases::UnknownErrorFromFSRReturnsErrorToSenderAndClosesFTTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ErrorFromFSRReturnsErrorToSenderAndClosesFTTestHelper(e, FindServiceTypeRegistrationError::CategoryName::UnknownErrorForOpen); });
    }

    void Cases::FailureToIncrementUsageCountCausesRetryTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { FailureToIncrementUsageCountCausesRetryTestHelper(e); });
    }

    void Cases::RetryableErrorInFSRIncrementsCountIfBelowThresholdTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { RetryableErrorInFSRIncrementsCountIfBelowThresholdTestHelper(e); });
    }

    void Cases::ExceedThresholdAtFSRDropsReplicaTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ExceedThresholdAtFSRDropsReplicaTestHelper(e); });
    }

    void Cases::RetryableErrorInFSRIncrementsCountAndReportsWarningIfAtWarningThresholdTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { RetryableErrorInFSRIncrementsCountAndReportsWarningIfAtWarningThresholdTestHelper(e); });
    }

    void Cases::RetryableErrorInFSRDoesNotReportMultipleWarningsTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { RetryableErrorInFSRDoesNotReportMultipleWarningsTestHelper(e); });
    }
    void Cases::SuccessAfterHealthReportWarningClearsHealthReportTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { SuccessAfterHealthReportWarningClearsHealthReportTestHelper(e); });
    }

    void Cases::ServiceTypeRegisteredSendsReplicaOpenMessageTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ServiceTypeRegisteredSendsReplicaOpenMessageTestHelper(e); });
    }

    void Cases::SuccessAtFSRSendsMessageToRAPTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { SuccessAtFSRSendsMessageToRAPTestHelper(e); });
    }

    void Cases::RetryWithServiceTypeRegistrationSendsReplicaOpenMessage()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { RetryWithServiceTypeRegistrationSendsReplicaOpenMessageTestHelper(e); });
    }
    void Cases::FinalRetryWithServiceTypeRegistrationSendsReplicaOpenMessageWithAbortTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { FinalRetryWithServiceTypeRegistrationSendsReplicaOpenMessageWithAbortTestHelper(e); });
    }

    void Cases::SuccessFromOpenSendsReplyBackToSourceTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { SuccessFromOpenSendsReplyBackToSourceTestHelper(e); });
    }

    void Cases::StateChangedOnDataLossFromAddPrimarySendsReplyBackTest()
    {
        StateChangedOnDataLossFromAddPrimarySendsReplyBackTestHelper(ScenarioName::StatefulPersistedAddPrimary);
        StateChangedOnDataLossFromAddPrimarySendsReplyBackTestHelper(ScenarioName::StatefulVolatileAddPrimary);
    }

    void Cases::ErrorInOpenIncrementsCountIfBelowThresholdTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ErrorInOpenIncrementsCountIfBelowThresholdTestHelper(e); });
    }

    void Cases::ErrorInOpenDropsReplicaIfAtThresholdTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ErrorInOpenDropsReplicaIfAtThresholdTestHelper(e); });
    }

    void Cases::SuccessFromOpenReplyClearsWarningHealthReportTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { SuccessFromOpenReplyClearsWarningHealthReportTestHelper(e); });
    }

    void Cases::ExceedWarningThresholdReportsWarningTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { ExceedWarningThresholdReportsWarningTestHelper(e); });
    }

    void Cases::MultipleWarningsAreNotReportedAtOpenTest()
    {
        ExecuteAllOpenScenarios([this](ScenarioName::Enum e) { MultipleWarningsAreNotReportedAtOpenTestHelper(e); });
    }

    void Cases::DeactivatedNodeAtOpenReplyClosesTheReplicaImmediatelyOnFailureTest()
    {
        // TODO: Enable this later
        // ExecuteAllOpenScenarios([this] (ScenarioName::Enum e) { DeactivatedNodeAtOpenReplyClosesTheReplicaImmediatelyOnFailureTestHelper(e); });
    }

    void Cases::DeactivatedNodeAtOpenReplyClosesTheReplicaOnSuccessTest()
    {
        // TODO: Enable this later
        // ExecuteAllOpenScenarios([this] (ScenarioName::Enum e) { DeactivatedNodeAtOpenReplyClosesTheReplicaOnSuccessTestHelper(e); });
    }

    void Cases::RetryWithoutRegistrationIsNoOpForSBTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { RetryableOrUnknownErrorIsNoOpForSBTestHelper(e, FindServiceTypeRegistrationError::CategoryName::RetryableErrorForReopen); });
    }

    void Cases::UnknownErrorWithoutRegistrationIsNoOpForSBTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { RetryableOrUnknownErrorIsNoOpForSBTestHelper(e, FindServiceTypeRegistrationError::CategoryName::UnknownErrorForReopen); });
    }

    void Cases::FatalErrorWithoutRegistrationDropsReplicaForSBTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { FatalErrorWithoutRegistrationDropsReplicaForSBTestHelper(e); });
    }

    void Cases::ErrorCountExceedingThresholdReportsHealthForSBTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { ErrorCountExceedingThresholdReportsHealthForSBTestHelper(e); });
    }

    void Cases::MultipleWarningHealthReportsAreNotSentForSBTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { MultipleWarningHealthReportsAreNotSentForSBTestHelper(e); });
    }

    void Cases::ServiceTypeRegisteredSendsReopenMessageTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { ServiceTypeRegisteredSendsReopenMessageTestHelper(e); });
    }

    void Cases::SuccessFSRSendsReopenMessageAndUpdatesStateForSBTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { SuccessFSRSendsReopenMessageAndUpdatesStateForSBTestHelper(e); });
    }

    void Cases::SuccessFSRClearsHealthReportAndSendsReopenIfHealthWasReportedForSBTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { SuccessFSRClearsHealthReportAndSendsReopenIfHealthWasReportedForSBTestHelper(e); });
    }

    void Cases::FailureInFSRForSBAfterThresholdDropsReplicaTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { FailureInFSRForSBAfterThresholdDropsReplicaTestHelper(e); });
    }

    void Cases::ReopenMessageRetrySendsMessageWithoutAbortFlagTestHelper1()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { ReopenMessageRetrySendsMessageWithoutAbortFlagTestHelper(e); });
    }

    void Cases::FinalReopenMessageRetrySendsMessageWithAbortFlagTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { FinalReopenMessageRetrySendsMessageWithAbortFlagTestHelper(e); });
    }

    void Cases::FailureToIncrementUsageCountCausesRetryAtReopenTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { FailureToIncrementUsageCountCausesRetryAtReopenTestHelper(e); });
    }

    void Cases::FailureInReopenIncrementsCountTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { FailureInReopenIncrementsCountTestHelper(e); });
    }

    void Cases::FailureInReopenReportsHealthTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { FailureInReopenReportsHealthTestHelper(e); });
    }
    void Cases::FailureInReopenDropsReplicaTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { FailureInReopenDropsReplicaTestHelper(e); });
    }

    void Cases::SuccessfulReopenAfterHealthClearsHealthReportTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { SuccessfulReopenAfterHealthClearsHealthReportTestHelper(e); });
    }

    void Cases::SuccessfulReopenSendsResponseTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { SuccessfulReopenSendsResponseTestHelper(e); });
    }

    void Cases::DeactivatedNodeStartsCloseAfterSuccessfulReopenTest()
    {
        ExecuteAllReopenScenarios([this](ScenarioName::Enum e) { DeactivatedNodeStartsCloseAfterSuccessfulReopenTestHelper(e); });
    }

static const boost::ut::suite<"StateMachine/TestStateMachine_ReplicaCreationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReplicaCreationSuite/InitialFTCreationFromNullTest"_test = [] { Cases().InitialFTCreationFromNullTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FTCreationFromEarlierClosedTest"_test = [] { Cases().FTCreationFromEarlierClosedTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/RetryInICWithoutRegistrationIsNoOpTest"_test = [] { Cases().RetryInICWithoutRegistrationIsNoOpTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/RetryInICWithRegistrationIsNoOpTest"_test = [] { Cases().RetryInICWithRegistrationIsNoOpTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FatalErrorFromFSRReturnsErrorToSenderAndClosesFTTest"_test = [] { Cases().FatalErrorFromFSRReturnsErrorToSenderAndClosesFTTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/UnknownErrorFromFSRReturnsErrorToSenderAndClosesFTTest"_test = [] { Cases().UnknownErrorFromFSRReturnsErrorToSenderAndClosesFTTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FailureToIncrementUsageCountCausesRetryTest"_test = [] { Cases().FailureToIncrementUsageCountCausesRetryTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/RetryableErrorInFSRIncrementsCountIfBelowThresholdTest"_test = [] { Cases().RetryableErrorInFSRIncrementsCountIfBelowThresholdTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ExceedThresholdAtFSRDropsReplicaTest"_test = [] { Cases().ExceedThresholdAtFSRDropsReplicaTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/RetryableErrorInFSRIncrementsCountAndReportsWarningIfAtWarningThresholdTest"_test = [] { Cases().RetryableErrorInFSRIncrementsCountAndReportsWarningIfAtWarningThresholdTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/RetryableErrorInFSRDoesNotReportMultipleWarningsTest"_test = [] { Cases().RetryableErrorInFSRDoesNotReportMultipleWarningsTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessAfterHealthReportWarningClearsHealthReportTest"_test = [] { Cases().SuccessAfterHealthReportWarningClearsHealthReportTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ServiceTypeRegisteredSendsReplicaOpenMessageTest"_test = [] { Cases().ServiceTypeRegisteredSendsReplicaOpenMessageTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessAtFSRSendsMessageToRAPTest"_test = [] { Cases().SuccessAtFSRSendsMessageToRAPTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/RetryWithServiceTypeRegistrationSendsReplicaOpenMessage"_test = [] { Cases().RetryWithServiceTypeRegistrationSendsReplicaOpenMessage(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FinalRetryWithServiceTypeRegistrationSendsReplicaOpenMessageWithAbortTest"_test = [] { Cases().FinalRetryWithServiceTypeRegistrationSendsReplicaOpenMessageWithAbortTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessFromOpenSendsReplyBackToSourceTest"_test = [] { Cases().SuccessFromOpenSendsReplyBackToSourceTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/StateChangedOnDataLossFromAddPrimarySendsReplyBackTest"_test = [] { Cases().StateChangedOnDataLossFromAddPrimarySendsReplyBackTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ErrorInOpenIncrementsCountIfBelowThresholdTest"_test = [] { Cases().ErrorInOpenIncrementsCountIfBelowThresholdTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ErrorInOpenDropsReplicaIfAtThresholdTest"_test = [] { Cases().ErrorInOpenDropsReplicaIfAtThresholdTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessFromOpenReplyClearsWarningHealthReportTest"_test = [] { Cases().SuccessFromOpenReplyClearsWarningHealthReportTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ExceedWarningThresholdReportsWarningTest"_test = [] { Cases().ExceedWarningThresholdReportsWarningTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/MultipleWarningsAreNotReportedAtOpenTest"_test = [] { Cases().MultipleWarningsAreNotReportedAtOpenTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/DeactivatedNodeAtOpenReplyClosesTheReplicaImmediatelyOnFailureTest"_test = [] { Cases().DeactivatedNodeAtOpenReplyClosesTheReplicaImmediatelyOnFailureTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/DeactivatedNodeAtOpenReplyClosesTheReplicaOnSuccessTest"_test = [] { Cases().DeactivatedNodeAtOpenReplyClosesTheReplicaOnSuccessTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/RetryWithoutRegistrationIsNoOpForSBTest"_test = [] { Cases().RetryWithoutRegistrationIsNoOpForSBTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/UnknownErrorWithoutRegistrationIsNoOpForSBTest"_test = [] { Cases().UnknownErrorWithoutRegistrationIsNoOpForSBTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FatalErrorWithoutRegistrationDropsReplicaForSBTest"_test = [] { Cases().FatalErrorWithoutRegistrationDropsReplicaForSBTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ErrorCountExceedingThresholdReportsHealthForSBTest"_test = [] { Cases().ErrorCountExceedingThresholdReportsHealthForSBTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/MultipleWarningHealthReportsAreNotSentForSBTest"_test = [] { Cases().MultipleWarningHealthReportsAreNotSentForSBTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ServiceTypeRegisteredSendsReopenMessageTest"_test = [] { Cases().ServiceTypeRegisteredSendsReopenMessageTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessFSRSendsReopenMessageAndUpdatesStateForSBTest"_test = [] { Cases().SuccessFSRSendsReopenMessageAndUpdatesStateForSBTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessFSRClearsHealthReportAndSendsReopenIfHealthWasReportedForSBTest"_test = [] { Cases().SuccessFSRClearsHealthReportAndSendsReopenIfHealthWasReportedForSBTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FailureInFSRForSBAfterThresholdDropsReplicaTest"_test = [] { Cases().FailureInFSRForSBAfterThresholdDropsReplicaTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/ReopenMessageRetrySendsMessageWithoutAbortFlagTestHelper1"_test = [] { Cases().ReopenMessageRetrySendsMessageWithoutAbortFlagTestHelper1(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FinalReopenMessageRetrySendsMessageWithAbortFlagTest"_test = [] { Cases().FinalReopenMessageRetrySendsMessageWithAbortFlagTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FailureToIncrementUsageCountCausesRetryAtReopenTest"_test = [] { Cases().FailureToIncrementUsageCountCausesRetryAtReopenTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FailureInReopenIncrementsCountTest"_test = [] { Cases().FailureInReopenIncrementsCountTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FailureInReopenReportsHealthTest"_test = [] { Cases().FailureInReopenReportsHealthTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/FailureInReopenDropsReplicaTest"_test = [] { Cases().FailureInReopenDropsReplicaTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessfulReopenAfterHealthClearsHealthReportTest"_test = [] { Cases().SuccessfulReopenAfterHealthClearsHealthReportTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/SuccessfulReopenSendsResponseTest"_test = [] { Cases().SuccessfulReopenSendsResponseTest(); };
    "StateMachine/TestStateMachine_ReplicaCreationSuite/DeactivatedNodeStartsCloseAfterSuccessfulReopenTest"_test = [] { Cases().DeactivatedNodeStartsCloseAfterSuccessfulReopenTest(); };
};
}

    }

} // End Namespace CreateReplicaTest

#pragma endregion

#pragma region StalenessChecks
class TestStateMachine_Staleness
{
protected:
    TestStateMachine_Staleness() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_Staleness() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

#pragma region Federation

#pragma region AddInstance
    void AddInstanceLocalReplicaInstanceIdTestHelper(std::wstring const & message, std::wstring const & replyMessage);
#pragma endregion

#pragma region AddPrimary
    void AddPrimaryLocalReplicaInstanceIdTestHelper(std::wstring const & message, std::wstring const & replyMessage);
#pragma endregion

#pragma region CreateReplica
    void CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosedTestHelper(std::wstring const & input, std::wstring const & expectedReply);
#pragma endregion

#pragma endregion

#pragma region Configuration Message Body
    // In these tests the replica role etc is not really important
    // Staleness is determined based on replica instances and up/down
    void VerifyBodyIsNotStale(std::wstring const & ft, std::wstring const & messageBody);
    void VerifyBodyIsStale(std::wstring const & ft, std::wstring const & messageBody);
    void ConfigurationMessageBodyTestHelper(std::wstring const & ft, std::wstring const & messageBody, bool expected);
#pragma endregion

#pragma region Member Variables And Functions

    static const std::uint64_t SenderNodeId = 2;

    template<MessageType::Enum T>
    void RunStaleMessageTest(
        std::wstring const & tag,
        std::wstring const & ftShortName,
        std::wstring const & messageBodyStr,
        std::wstring const & failoverUnitStr,
        JobItemType::Enum jobItemType = JobItemType::Dropped)
    {
        TestLog::WriteInfo(tag);

        ScenarioTestHolder holder;
        ScenarioTest* scenarioTest = &holder.ScenarioTestObj;

        scenarioTest->AddFT(ftShortName, failoverUnitStr);

        auto message = scenarioTest->ParseMessage<T>(ftShortName, messageBodyStr);
        auto metadata = scenarioTest->RA.MessageMetadataTable.LookupMetadata(message);

        GenerationHeader header = GenerationHeader::ReadFromMessage(*message);

        EntityJobItemBaseSPtr jobItem = scenarioTest->RA.MessageHandlerObj.Test_CreateFTJobItem(
                metadata,                                        
                std::move(message),
                header, 
                Federation::NodeInstance(Federation::NodeId(LargeInteger(0, SenderNodeId)), 1));

        scenarioTest->RA.JobQueueManager.ScheduleJobItem(jobItem);

        scenarioTest->DrainJobQueues();

        if (jobItemType == JobItemType::Dropped)
        {
            expect(false == jobItem->HandlerReturnValue) << fatal;
        }
        else
        {
            expect(true == jobItem->HandlerReturnValue) << fatal;
        }

        scenarioTest->ValidateFT(ftShortName, failoverUnitStr);
    }

    template<MessageType::Enum T>
    void RunFinalReplicaOpenStaleMessageTest(
        std::wstring const & ftShortName,
        std::wstring const & messageBodyStr,
        std::wstring const & failoverUnitStr,
        RetryableErrorStateName::Enum rest)
    {
        ScenarioTestHolder holder;
        ScenarioTest* scenarioTest = &holder.ScenarioTestObj;

        scenarioTest->AddFT(ftShortName, failoverUnitStr);
        auto & ft = scenarioTest->GetFT(ftShortName);

        auto currentState = rest;
        int threshold = 5;
        ft.RetryableErrorStateObj.Test_Set(currentState, threshold - 1);
        ft.RetryableErrorStateObj.Test_SetThresholds(currentState, INT_MAX, threshold, INT_MAX, INT_MAX);

        auto message = scenarioTest->ParseMessage<T>(ftShortName, messageBodyStr);

        GenerationHeader header = GenerationHeader::ReadFromMessage(*message);

        auto jobItem = scenarioTest->RA.MessageHandlerObj.Test_CreateFTJobItem(
            scenarioTest->RA.MessageMetadataTable.LookupMetadata(message),
            std::move(message),
            GenerationHeader(),
            ReconfigurationAgent::InvalidNode);

        auto copy = jobItem;
        scenarioTest->RA.JobQueueManager.ScheduleJobItem(std::move(copy));

        scenarioTest->DrainJobQueues();

        expect(true == jobItem->HandlerReturnValue) << fatal;

        scenarioTest->ValidateFT(ftShortName, failoverUnitStr);
    }

#pragma endregion

};

bool TestStateMachine_Staleness::TestSetup()
{
    return true;
}

bool TestStateMachine_Staleness::TestCleanup()
{
    return true;
}

#pragma region Configuration Message Body

void TestStateMachine_Staleness::ConfigurationMessageBodyTestHelper(std::wstring const & ftString, std::wstring const & messageBody, bool expected)
{
    ScenarioTestHolder holder;
    ScenarioTest & scenarioTest = holder.ScenarioTestObj;

    scenarioTest.AddFT(L"SP1", ftString);

    FailoverUnit & ft = scenarioTest.GetFT(L"SP1");

    auto configBody = Reader::ReadHelper<ConfigurationMessageBody>(messageBody, Default::GetInstance().SP1_FTContext);

    bool actual = ft.IsConfigurationMessageBodyStale(configBody);

    std::wstring message = wformatString("Message: {0}\r\nFT: {1}\r\nExpected: {2}. Actual: {3}", configBody, ft, expected, actual);
    TestLog::WriteInfo(message);

    Verify::AreEqual(expected, actual);
}

void TestStateMachine_Staleness::VerifyBodyIsNotStale(std::wstring const & ft, std::wstring const & messageBody)
{
    ConfigurationMessageBodyTestHelper(ft, messageBody, false);
}

void TestStateMachine_Staleness::VerifyBodyIsStale(std::wstring const & ft, std::wstring const & messageBody)
{
    ConfigurationMessageBodyTestHelper(ft, messageBody, true);
}

#pragma endregion


void TestStateMachine_Staleness::AddInstanceLocalReplicaInstanceIdTestHelper(std::wstring const & message, std::wstring const & replyMessage)
{
    ScenarioTestHolder holder;
    ScenarioTest & context = holder.ScenarioTestObj;

    // FT with replica id 1 and instance 2
    context.AddFT(L"SL1", L"C None 000/000/411 1:2 -");

    context.ProcessFMMessageAndDrain<MessageType::AddInstance>(L"SL1", message);

    // validate that ReplicaUp is sent and addinstancereply are sent
    context.ValidateFMMessage<MessageType::ReplicaUp>(L"false false | {SL1 000/000/411 [N/N/N DD D 1:2 n]");
    context.ValidateFMMessage<MessageType::AddInstanceReply>(L"SL1", replyMessage);
}

void TestStateMachine_Staleness::AddPrimaryLocalReplicaInstanceIdTestHelper(std::wstring const & message, std::wstring const & replyMessage)
{
    ScenarioTestHolder holder;
    ScenarioTest & context = holder.ScenarioTestObj;

    // FT with replica id 1 and instance 2
    context.AddFT(L"SV1", L"C None 000/000/411 1:2 -");

    context.ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"SV1", message);

    // validate that replica dropped and addinstancereply are sent
    context.ValidateFMMessage<MessageType::ReplicaUp>(L"false false | {SV1 000/000/411 [N/N/N DD D 1:2 n]");
    context.ValidateFMMessage<MessageType::AddPrimaryReply>(L"SV1", replyMessage);
}

void TestStateMachine_Staleness::CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosedTestHelper(std::wstring const & input, std::wstring const & expectedReply)
{
    ScenarioTestHolder holder;
    ScenarioTest & context = holder.ScenarioTestObj;

    // FT with replica id 1 and instance 2
    context.AddFT(L"SV1", L"C None 000/000/411 1:2 -");

    context.ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(1, L"SV1", input);

    context.ValidateFMMessage<MessageType::ReplicaUp>(L"false false | {SV1 000/000/411 [N/N/N DD D 1:2 n]");
    context.ValidateRAMessage<MessageType::CreateReplicaReply>(1, L"SV1", expectedReply);
}

namespace StateMachine
{

namespace TestStateMachine_StalenessSuite
{
struct Cases : TestStateMachine_Staleness
{
    void MessageWithLowerGenerationNumberIsDropped_FM();
    void MessageWithLowerGenerationNumberIsDropped_FMM();
    void AddInstance_MessageEpochLessThanFTEpoch();
    void AddInstance_LocalReplicaInstanceIdGreaterThanMessage();
    void AddInstance_LocalReplicaInstanceIdGreaterThanMessageFTClosed();
    void AddInstance_LocalReplicaIsTransitioning();
    void AddPrimary_MessageEpochLessThanFTEpoch();
    void AddPrimary_LocalReplicaInstanceIdGreaterThanMessage();
    void AddPrimary_LocalReplicaIsTransitioning();
    void AddPrimary_LocalReplicaInstanceIdGreaterAndFTIsClosed();
    void AddReplica_MessageEpochMismatch();
    void AddReplica_FTIsClosed();
    void AddReplica_LocalReplicaNotOpen();
    void AddReplica_LocalReplicaIsTransitioning();
    void AddReplica_LocalReplicaStandBy();
    void RemoveReplica_MessageEpochMismatch();
    void RemoveReplica_FTIsClosed();
    void RemoveReplica_LocalReplicaNotOpen();
    void RemoveReplica_LocalReplicaIsTransitioning();
    void RemoveReplica_LocalReplicaStandBy();
    void DoReconfiguration_MessageEpochIsLessThanFTEpoch();
    void DoReconfiguration_LocalReplicaInstanceIdIsGreaterThanMessage();
    void DoReconfiguration_LocalReplicaIsNotOpen();
    void DoReconfiguration_LocalReplicaIsInTransition();
    void DoReconfiguration_AbortPhase2_Retry();
    void CreateReplica_MessageEpochLessThanFTEpoch();
    void CreateReplica_LocalReplicaInstanceIdGreaterThanMessage();
    void CreateReplica_LocalReplicaIsInTransition();
    void CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosed();
    void GetLSN_MessageEpochLessThanFTEpoch();
    void GetLSN_LocalReplicaInstanceIdGreaterThanMessage();
    void GetLSN_LocalReplicaIsInTransition();
    void GetLSN_LocalReplicaIsInCreate();
    void Deactivate_MessageEpochLessThanFTEpoch();
    void Deactivate_LocalReplicaIsInTransition();
    void Deactivate_LocalReplicaIsNotOpen();
    void Deactivate_LocalReplicaIsInCreate();
    void Deactivate_ConfigBodySanityTest();
    void Activate_MessageEpochLessThanFTEpoch();
    void Activate_LocalReplicaIsInTransition();
    void Activate_LocalReplicaIsNotOpen();
    void Activate_LocalReplicaIsInCreate();
    void GetLSNReply_MessageEpochLessThanFTEpoch();
    void GetLSNReply_FTIsInIncorrectReconfigurationStage();
    void GetLSNReply_TargetReplicaInstanceIdMismatch();
    void GetLSNReply_FTIsClosed();
    void GetLSNReply_LocalReplicaIsInTransition();
    void GetLSNReply_LocalReplicaIsNotOpen();
    void DeactivateReply_MessageEpochLessThanFTEpoch();
    void DeactivateReply_TargetReplicaInstanceIdIsGreater();
    void DeactivateReply_FTIsClosed();
    void DeactivateReply_LocalReplicaIsInClose();
    void DeactivateReply_LocalReplicaIsNotOpen();
    void ActivateReply_MessageEpochLessThanFTEpoch();
    void ActivateReply_TargetReplicaInstanceIdIsGreater();
    void ActivateReply_TargetReplicaMustBeInCorrectState();
    void ActivateReply_FTIsClosed();
    void ActivateReply_LocalReplicaIsInClose();
    void ActivateReply_LocalReplicaIsNotOpen();
    void CreateReplicaReply_MessageEpochLessThanFTEpoch();
    void CreateReplicaReply_TargetReplicaInstanceIdIsGreater();
    void CreateReplicaReply_TargetReplicaIsDown();
    void CreateReplicaReply_FTIsClosed();
    void CreateReplicaReply_LocalReplicaIsInTransition();
    void CreateReplicaReply_LocalReplicaIsNotOpen();
    void ReportFault_LocalReplicaInstanceIdGreaterThanIncoming();
    void ReportFault_LocalReplicaIsInClose();
    void ReportFault_LocalReplicaIsDown();
    void ReplicaOpenReply_FTIsClosed();
    void ReplicaOpenReply_LocalReplicaIsNotInCreate();
    void ReplicaOpenReply_LocalReplicaInstanceIdIsNotExactMatch();
    void ReplicaOpenReply_FTIsOpenAndLocalReplicaIsDown();
    void ReplicaOpenReply_MessageEpochIsLesser();
    void ReplicaOpenReply_RuntimeDown();
    void ReplicaOpenReply_FTIsReadyToAbort();
    void ReplicaCloseReply_LocalReplicaInstanceIdIsGreaterThanMessage();
    void ReplicaCloseReply_MessageEpochIsLesser();
    void StatefulServiceReopenReply_FTIsClosed();
    void StatefulServiceReopenReply_LocalReplicaInstanceIdIsGreaterThanMessage();
    void StatefulServiceReopenReply_LocalReplicaIsInDrop();
    void StatefulServiceReopenReply_LocalReplicaIsDown();
    void StatefulServiceReopenReply_MessageEpochIsLesser();
    void StatefulServiceReopenReply_FTIsReadyToAbort();
    void StatefulServiceReopenReply_ReplicaIsNotSB();
    void UpdateConfigurationReply_FTIsClosed();
    void UpdateConfigurationReply_LocalReplicaInstanceIdIsGreaterThanMessage();
    void UpdateConfigurationReply_LocalReplicaIsInDrop();
    void UpdateConfigurationReply_LocalReplicaIsDown();
    void UpdateConfigurationReply_MessageEpochIsLesser();
    void ReplicatorBuildIdleReplicaReply_FTIsClosed();
    void ReplicatorBuildIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage();
    void ReplicatorBuildIdleReplicaReply_LocalReplicaIsInDrop();
    void ReplicatorBuildIdleReplicaReply_LocalReplicaIsDown();
    void ReplicatorBuildIdleReplicaReply_RemoteReplicaInstanceIdMismatch();
    void ReplicatorBuildIdleReplicaReply_RemoteReplicaDoesNotExist();
    void ReplicatorBuildIdleReplicaReply_RemoteReplicaIsDown();
    void ReplicatorBuildIdleReplicaReply_MessagePrimaryEpochIsLesser();
    void ReplicatorRemoveIdleReplicaReply_FTIsClosed();
    void ReplicatorRemoveIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage();
    void ReplicatorRemoveIdleReplicaReply_LocalReplicaIsInDrop();
    void ReplicatorRemoveIdleReplicaReply_LocalReplicaIsDown();
    void ReplicatorRemoveIdleReplicaReply_RemoteReplicaInstanceIdMismatch();
    void ReplicatorRemoveIdleReplicaReply_RemoteReplicaDoesNotExist();
    void ReplicatorRemoveIdleReplicaReply_MessageEpochIsLesser();
    void ReplicatorGetStatusReply_FTIsClosed();
    void ReplicatorGetStatusReply_LocalReplicaIsInDrop();
    void ReplicatorGetStatusReply_LocalReplicaInstanceIdIsNotExactMatch();
    void ReplicatorGetStatusReply_FTIsOpenAndLocalReplicaIsDown();
    void ReplicatorGetStatusReply_MessageEpochIsLesser();
    void ReplicatorGetStatusReply_LocalReplicaRoleIsPrimary();
    void ReplicatorUpdateEpochAndGetStatusReply_FTIsClosed();
    void ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaInstanceIdIsGreaterThanMessage();
    void ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsInDrop();
    void ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsDown();
    void ReplicatorUpdateEpochAndGetStatusReply_MessageEpochIsLesser();
    void CancelCatchupReplicaSetReply_FTIsClosed();
    void CancelCatchupReplicaSetReply_LocalReplicaInstanceIdIsGreaterThanMessage();
    void CancelCatchupReplicaSetReply_LocalReplicaIsInDrop();
    void CancelCatchupReplicaSetReply_LocalReplicaIsDown();
    void CancelCatchupReplicaSetReply_MessageEpochIsLesser();
    void NewReplicasAreNotStale();
    void ReplicaWithLowerInstanceIsStale();
    void ReplicaWithEqualInstance();
    void ReplicaWithHigherInstance();
};

void Cases::MessageWithLowerGenerationNumberIsDropped_FM()
{
    // A message less than receive generation must be dropped of the FM
    // FM Receive generation is 1. All others are three. Incoming message is 4.
    ScenarioTestHolder holder;
    ScenarioTest & scenarioTest = holder.ScenarioTestObj;

    scenarioTest.GenerationStateHelper.SetGeneration(GenerationNumberSource::FM, GenerationInfo(3, 1), GenerationInfo(5, 1), GenerationInfo(3, 1));
    scenarioTest.GenerationStateHelper.SetGeneration(GenerationNumberSource::FMM, GenerationInfo(3, 1), GenerationInfo(3, 1), GenerationInfo(3, 1));

    scenarioTest.AddFT(L"SP1", L"C None 000/000/411 1:1 -");
    scenarioTest.ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"SP1", L"g:1:4,fm 000/422 [N/P RD U 1:2]");
    scenarioTest.ValidateFT(L"SP1", L"C None 000/000/411 1:1 -");
}

void Cases::MessageWithLowerGenerationNumberIsDropped_FMM()
{
    // A message less than receive generation must be dropped of the FMM
    // FMM Receive generation is 1. All others are three. Incoming message is 4.
    ScenarioTestHolder holder;
    ScenarioTest & scenarioTest = holder.ScenarioTestObj;

    scenarioTest.GenerationStateHelper.SetGeneration(GenerationNumberSource::FM, GenerationInfo(3, 1), GenerationInfo(3, 1), GenerationInfo(3, 1));
    scenarioTest.GenerationStateHelper.SetGeneration(GenerationNumberSource::FMM, GenerationInfo(3, 1), GenerationInfo(5, 1), GenerationInfo(3, 1));

    scenarioTest.AddFT(L"FM", L"C None 000/000/411 1:1 -");
    scenarioTest.ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"FM", L"g:1:4,fmm 000/422 [N/P RD U 1:2]");
    scenarioTest.ValidateFT(L"FM", L"C None 000/000/411 1:1 -");
}

#pragma region Federation

#pragma region AddInstance

void Cases::AddInstance_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::AddInstance>(
        L"MessageEpoch Test_Open FT",
        L"SL1",
        L"000/411 [N/N RD U 1:1]",
        L"O None 000/000/422 1:1 CM [N/N/N RD U N F 1:1");

    RunStaleMessageTest<MessageType::AddInstance>(
        L"MessageEpoch Test_Closed FT",
        L"SL1",
        L"000/411 [N/N RD U 1:1]",
        L"C None 000/000/422 1:1 -");
}

void Cases::AddInstance_LocalReplicaInstanceIdGreaterThanMessage()
{
    // replica in message = 5:6
    // Local instance id = 1:7
    RunStaleMessageTest<MessageType::AddInstance>(
        L"ReplicaInstanceId Test Open FT",
        L"SL1",
        L"000/411 [N/N RD U 1:2]",
        L"O None 000/000/411 1:3 CM [N/N/N RD U N F 1:3]");

    RunStaleMessageTest<MessageType::AddInstance>(
        L"ReplicaInstanceId Closed FT",
        L"SL1",
        L"000/411 [N/N RD U 1:2]",
        L"C None 000/000/411 1:3 -",
        JobItemType::ReadOnly);
}


void Cases::AddInstance_LocalReplicaInstanceIdGreaterThanMessageFTClosed()
{
    AddInstanceLocalReplicaInstanceIdTestHelper(L"000/411 [N/N RD U 1:1]", L"000/411 [N/N RD U 1:1] StaleRequest");
    AddInstanceLocalReplicaInstanceIdTestHelper(L"000/411 [N/N RD U 2:1]", L"000/411 [N/N RD U 2:1] StaleRequest");
}

void Cases::AddInstance_LocalReplicaIsTransitioning()
{
    RunStaleMessageTest<MessageType::AddInstance>(
        L"ID FT",
        L"SL1",
        L"000/411 [N/N RD U 1:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/N RD U N F 1:1]");

    RunStaleMessageTest<MessageType::AddInstance>(
        L"IC FT",
        L"SL1",
        L"000/411 [N/N RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/N IC U N F 1:1]");
}

#pragma endregion

#pragma region RemoveInstance

/* TODO: Disable temporarily for force delete
BOOST_AUTO_TEST_CASE(RemoveInstance_LocalReplicaIsTransitioning)
{
    RunStaleMessageTest<MessageType::RemoveInstance>(
        L"ID FT",
        L"SL1",
        L"000/411 [N/N RD U 1:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/N RD U N F 1:1]");
}
*/

#pragma endregion

#pragma region AddPrimary

void Cases::AddPrimary_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::AddPrimary>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [P/P RD U 1:1]",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::AddPrimary>(
        L"MessageEpoch Test_Closed FT",
        L"SP1",
        L"000/411 [P/P RD U 1:1]",
        L"C None 000/000/412 1:1 -");
}

void Cases::AddPrimary_LocalReplicaInstanceIdGreaterThanMessage()
{
    // replica in message = 1:6
    // Local instance id = 1:7
    RunStaleMessageTest<MessageType::AddPrimary>(
        L"ReplicaInstanceId Test Open FT",
        L"SP1",
        L"000/411 [P/P RD U 1:6]",
        L"O None 000/000/411 1:7 CM [N/N/P RD U N F 1:7]");

    RunStaleMessageTest<MessageType::AddPrimary>(
        L"ReplicaInstanceId Closed FT",
        L"SP1",
        L"000/411 [P/P RD U 1:6]",
        L"C None 000/000/411 1:7 -",
        JobItemType::ReadOnly);
}

void Cases::AddPrimary_LocalReplicaIsTransitioning()
{
    RunStaleMessageTest<MessageType::AddPrimary>(
        L"Closing",
        L"SP1",
        L"000/411 [P/P RD U 1:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::AddPrimary>(
        L"IC",
        L"SP1",
        L"000/411 [P/P RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
}


void Cases::AddPrimary_LocalReplicaInstanceIdGreaterAndFTIsClosed()
{
    // Same replica id
    AddPrimaryLocalReplicaInstanceIdTestHelper(L"000/411 [N/N RD U 1:1]", L"000/411 [N/N RD U 1:1] StaleRequest");

    // Different replica id
    AddPrimaryLocalReplicaInstanceIdTestHelper(L"000/411 [N/N RD U 2:1]", L"000/411 [N/N RD U 2:1] StaleRequest");
}

#pragma endregion

#pragma region AddReplica

void Cases::AddReplica_MessageEpochMismatch()
{
    // incoming epoch is less
    RunStaleMessageTest<MessageType::AddReplica>(
        L"MessageEpoch Lesser Test_Open FT",
        L"SP1",
        L"000/411 [I/I RD U 2:1]",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    // incoming epoch is more
    RunStaleMessageTest<MessageType::AddReplica>(
        L"MessageEpoch Greater Test_Open FT",
        L"SP1",
        L"000/412 [I/I RD U 2:1]",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
}

void Cases::AddReplica_FTIsClosed()
{
    // incoming epoch matches
    RunStaleMessageTest<MessageType::AddReplica>(
        L"FT Is Closed",
        L"SP1",
        L"000/411 [N/I RD U 2:1]",
        L"C None 000/000/411 1:1 -",
        JobItemType::ReadOnly);
}

void Cases::AddReplica_LocalReplicaNotOpen()
{
    RunStaleMessageTest<MessageType::AddReplica>(
        L"LocalReplica is Not Open",
        L"SP1",
        L"000/411 [I/I RD U 2:1]",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]",
        JobItemType::ReadOnly);
}

void Cases::AddReplica_LocalReplicaIsTransitioning()
{
    RunStaleMessageTest<MessageType::AddReplica>(
        L"LocalReplica is in close",
        L"SP1",
        L"000/411 [N/I RD U 2:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::AddReplica>(
        L"LocalReplica is IC",
        L"SP1",
        L"000/411 [N/I RD U 2:1]",
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
}

void Cases::AddReplica_LocalReplicaStandBy()
{
    RunStaleMessageTest<MessageType::AddReplica>(
        L"LocalReplica is SB",
        L"SP1",
        L"000/411 [I/I RD U 2:1]",
        L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region RemoveReplica

void Cases::RemoveReplica_MessageEpochMismatch()
{
    // incoming epoch is less
    RunStaleMessageTest<MessageType::RemoveReplica>(
        L"MessageEpoch Lesser Test_Open FT",
        L"SP1",
        L"000/411 [I/I RD U 2:1]",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    // incoming epoch is more
    RunStaleMessageTest<MessageType::RemoveReplica>(
        L"MessageEpoch Greater Test_Open FT",
        L"SP1",
        L"000/412 [I/I RD U 2:1]",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
}

void Cases::RemoveReplica_FTIsClosed()
{
    // incoming epoch matches
    RunStaleMessageTest<MessageType::RemoveReplica>(
        L"FT Is Closed",
        L"SP1",
        L"000/411 [N/I RD U 2:1]",
        L"C None 000/000/411 1:1 -",
        JobItemType::ReadOnly);
}

void Cases::RemoveReplica_LocalReplicaNotOpen()
{
    RunStaleMessageTest<MessageType::RemoveReplica>(
        L"LocalReplica is Not Open",
        L"SP1",
        L"000/411 [N/I RD U 2:1]",
        L"O None 000/000/411 1:1 - [N/N/P RD D N F 1:1]",
        JobItemType::ReadOnly);
}

void Cases::RemoveReplica_LocalReplicaIsTransitioning()
{
    RunStaleMessageTest<MessageType::RemoveReplica>(
        L"LocalReplica is In close",
        L"SP1",
        L"000/411 [N/I RD U 2:1]",
        L"O None 000/000/411 1:1 CHc [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::RemoveReplica>(
        L"LocalReplica is IC",
        L"SP1",
        L"000/411 [N/I RD U 2:1]",
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
}

void Cases::RemoveReplica_LocalReplicaStandBy()
{
    RunStaleMessageTest<MessageType::RemoveReplica>(
        L"LocalReplica is SB",
        L"SP1",
        L"000/411 [I/I RD U 2:1]",
        L"O None 000/000/411 1:1 CM [N/N/P SB U N F 1:1]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region DoReconfiguration

void Cases::DoReconfiguration_MessageEpochIsLessThanFTEpoch()
{
    // FT Open
    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"MessageEpoch is less_FTOpen",
        L"SP1",
        L"411/412 [P/P RD U 1:1] [I/S RD U 2:1]",
        L"O None 000/000/413 1:1 CM [N/N/P RD U N F 1:1]");

    // FT Is Closed
    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"MessageEpoch is less_FTClosed",
        L"SP1",
        L"411/412 [P/P RD U 1:1] [I/S RD U 2:1]",
        L"C None 000/000/413 1:1 -");
}

void Cases::DoReconfiguration_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    // Local replica instance id = 1:2
    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"Instance Id",
        L"SP1",
        L"411/412 [P/P RD U 1:1] [I/S RD U 2:1]",
        L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]",
        JobItemType::ReadOnly);
}

void Cases::DoReconfiguration_LocalReplicaIsNotOpen()
{
    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"LocalReplicaNotOpen",
        L"SP1",
        L"411/412 [P/P RD U 1:1] [I/S RD U 2:1]",
        L"O None 000/000/411 1:1 S [N/N/P SB U N F 1:1]");
}

void Cases::DoReconfiguration_LocalReplicaIsInTransition()
{
    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"LocalReplica in close",
        L"SP1",
        L"411/412 [P/P RD U 1:1] [I/S RD U 2:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"LocalReplica IC",
        L"SP1",
        L"411/412 [P/P RD U 1:1] [I/S RD U 2:1]",
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
}

void Cases::DoReconfiguration_AbortPhase2_Retry()
{
    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"Retry of newer abort phase 2",
        L"SP1",
        L"411/433 [P/P RD U 1:1] [S/S SB U 2:1]",
        L"O Abort_Phase0_Demote 411/000/422 1:1 CM [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1]",
        JobItemType::ReadOnly);

    RunStaleMessageTest<MessageType::DoReconfiguration>(
        L"Retry of older reconfig message that caused abort phase 2 after it has been accepted",
        L"SP1",
        L"411/422 [P/S RD U 1:1] [S/P RD U 2:1] [S/S RD D 3:1]",
        L"O Abort_Phase0_Demote 411/000/422 1:1 CM [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S RD U N F 3:1]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region CreateReplica

void Cases::CreateReplica_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::CreateReplica>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/I RD U 1:1]",
        L"O None 000/000/412 1:1 CM [N/N/S SB U N F 1:1]");

    RunStaleMessageTest<MessageType::CreateReplica>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/I RD U 1:1]",
        L"C None 000/000/412 1:1 -");
}

void Cases::CreateReplica_LocalReplicaInstanceIdGreaterThanMessage()
{
    // replica in message = 5:6
    // Local instance id = 1:7
    RunStaleMessageTest<MessageType::CreateReplica>(
        L"ReplicaInstanceId Test Open FT",
        L"SP1",
        L"000/411 [N/I RD U 1:6]",
        L"O None 000/000/411 1:7 CM [N/N/S SB U N F 1:7]");

    RunStaleMessageTest<MessageType::CreateReplica>(
        L"ReplicaInstanceId Closed FT",
        L"SP1",
        L"000/411 [N/I RD U 1:6]",
        L"C None 000/000/411 1:7 -",
        JobItemType::ReadOnly);
}

void Cases::CreateReplica_LocalReplicaIsInTransition()
{
    RunStaleMessageTest<MessageType::CreateReplica>(
        L"Closing",
        L"SP1",
        L"000/411 [N/I RD U 1:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::CreateReplica>(
        L"ID FT",
        L"SP1",
        L"000/411 [N/I RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
}

void Cases::CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosed()
{
    CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosedTestHelper(L"000/411 [N/I IB U 1:1]", L"000/411 [N/I IB U 1:1] StaleRequest");
    CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosedTestHelper(L"000/411 [N/I IB U 2:1]", L"000/411 [N/I IB U 2:1] StaleRequest");
}

#pragma endregion

#pragma region GetLSN

void Cases::GetLSN_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::GetLSN>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/S RD U 1:1]",
        L"O None 000/000/412 1:1 CM [N/N/S RD U N F 1:1]");

    RunStaleMessageTest<MessageType::GetLSN>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/S RD U 1:1]",
        L"C None 000/000/412 1:1 -");
}

void Cases::GetLSN_LocalReplicaInstanceIdGreaterThanMessage()
{
    // replica in message = 5:6
    // Local instance id = 1:7
    RunStaleMessageTest<MessageType::GetLSN>(
        L"ReplicaInstanceId Test Open FT",
        L"SP1",
        L"000/411 [N/S RD U 1:6]",
        L"O None 000/000/411 1:7 CM [N/N/S RD U N F 1:7]");

    RunStaleMessageTest<MessageType::GetLSN>(
        L"ReplicaInstanceId Closed FT",
        L"SP1",
        L"000/411 [N/S RD U 1:6]",
        L"C None 000/000/411 1:7 -",
        JobItemType::ReadOnly);
}

void Cases::GetLSN_LocalReplicaIsInTransition()
{
    RunStaleMessageTest<MessageType::GetLSN>(
        L"Inclose FT",
        L"SP1",
        L"000/411 [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/S RD U N F 1:1]");
}

void Cases::GetLSN_LocalReplicaIsInCreate()
{
    RunStaleMessageTest<MessageType::GetLSN>(
        L"IC FT",
        L"SP1",
        L"000/411 [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/S IC U N F 1:1]");
}

#pragma endregion

#pragma region Deactivate

void Cases::Deactivate_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::Deactivate>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 false [N/S RD U 2:1]",
        L"O None 000/000/412 1:1 CM [N/N/S RD U N F 2:1]");

    RunStaleMessageTest<MessageType::Deactivate>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 false [N/S RD U 2:1]",
        L"C None 000/000/412 1:1 -");
}

void Cases::Deactivate_LocalReplicaIsInTransition()
{
    RunStaleMessageTest<MessageType::Deactivate>(
        L"In close",
        L"SP1",
        L"000/411 false [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/S RD U N F 1:1]");

    RunStaleMessageTest<MessageType::Deactivate>(
        L"IC FT",
        L"SP1",
        L"000/411 false [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/S IC U N F 1:1]");
}

void Cases::Deactivate_LocalReplicaIsNotOpen()
{
    RunStaleMessageTest<MessageType::Deactivate>(
        L"NotOpen FT",
        L"SP1",
        L"000/411 false [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/S SB U N F 1:1]");
}

void Cases::Deactivate_LocalReplicaIsInCreate()
{
    RunStaleMessageTest<MessageType::Deactivate>(
        L"IC FT",
        L"SP1",
        L"000/411 false [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 CM [N/N/S IC U N F 1:1]",
        JobItemType::ReadOnly);
}

void Cases::Deactivate_ConfigBodySanityTest()
{
    // Regression test for #1516714
    RunStaleMessageTest<MessageType::Deactivate>(
        L"ConfigBody",
        L"SP1",
        L"000/411 false [P/I RD U 1:1] [S/S RD D 2:1]",
        L"O None 000/000/411 1:1 CM [I/I/I RD U N F 1:1] [N/N/S SB U N F 2:2]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region Activate

void Cases::Activate_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::Activate>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/S RD U 2:1]",
        L"O None 000/000/412 1:1 CM [N/N/S RD U N F 2:1]");

    RunStaleMessageTest<MessageType::Activate>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/S RD U 2:1]",
        L"C None 000/000/412 1:1 -");
}

void Cases::Activate_LocalReplicaIsInTransition()
{
    RunStaleMessageTest<MessageType::Activate>(
        L"InClose",
        L"SP1",
        L"000/411 [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 CMHc [N/N/S RD U N F 1:1]");

    RunStaleMessageTest<MessageType::Activate>(
        L"IC",
        L"SP1",
        L"000/411 [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/S IC U N F 1:1]");
}

void Cases::Activate_LocalReplicaIsNotOpen()
{
    RunStaleMessageTest<MessageType::Activate>(
        L"Not Open FT",
        L"SP1",
        L"000/411 [N/S RD U 1:1]",
        L"O None 000/000/411 1:1 S [N/N/S SB U N F 1:1]");
}

void Cases::Activate_LocalReplicaIsInCreate()
{
}

#pragma endregion

#pragma region GetLSNReply

void Cases::GetLSNReply_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O Phase1_GetLSN 411/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");
}

void Cases::GetLSNReply_FTIsInIncorrectReconfigurationStage()
{
    FailoverUnitReconfigurationStage::Enum incorrectReconfigStages[] =
    {
        FailoverUnitReconfigurationStage::Phase2_Catchup,
        FailoverUnitReconfigurationStage::Phase3_Deactivate,
        FailoverUnitReconfigurationStage::Phase4_Activate,
        FailoverUnitReconfigurationStage::None,
        FailoverUnitReconfigurationStage::Abort_Phase0_Demote,
        FailoverUnitReconfigurationStage::Phase0_Demote
    };

    for (int i = 0; i < std::size(incorrectReconfigStages); i++)
    {
        std::wstring ft = wformatString("O {0} 411/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]", incorrectReconfigStages[i]);

        RunStaleMessageTest<MessageType::GetLSNReply>(
            wformatString("Incorrect reconfig stage {0}", incorrectReconfigStages[i]),
            L"SP1",
            L"411/412 [N/S RD U 2:1] Success",
            ft,
            JobItemType::ReadOnly);
    }
}

void Cases::GetLSNReply_TargetReplicaInstanceIdMismatch()
{
    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"TargetReplciaInstanceIdIsGreater_RemoteReplicaNotFound",
        L"SP1",
        L"000/412 [N/S RD U 3:1 1 1] Success",
        L"O Phase1_GetLSN 411/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");

    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"TargetReplciaInstanceIdIsGreater_RemoteReplicaInstanceIdIsGreater",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O Phase1_GetLSN 411/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");

    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"TargetReplciaInstanceIdIsGreater_RemoteReplicaInstanceIdIsGreater",
        L"SP1",
        L"000/411 [N/S RD U 2:3] Success",
        L"O Phase1_GetLSN 411/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");
}

void Cases::GetLSNReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"FTIsClosed",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"C None 000/000/411 1:1 -",
        JobItemType::ReadOnly);
}

void Cases::GetLSNReply_LocalReplicaIsInTransition()
{
    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"LocalReplicaIsInClose",
        L"SP1",
        L"000/412 [N/S RD U 2:1] Success",
        L"O Phase1_GetLSN 411/000/412 1:1 CMHc [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");

    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"LocalReplicaIsInCreate",
        L"SP1",
        L"000/412 [N/S RD U 2:1] Success",
        L"O Phase1_GetLSN 411/000/412 1:1 S [N/N/P IC U N F 1:1] [N/N/S RD U N F 2:1]");
}

void Cases::GetLSNReply_LocalReplicaIsNotOpen()
{
    RunStaleMessageTest<MessageType::GetLSNReply>(
        L"LocalReplicaIsNotOpen",
        L"SP1",
        L"000/412 [N/S RD U 2:1] Success",
        L"O Phase1_GetLSN 411/000/412 1:1 - [N/N/P RD D N F 1:1] [N/N/S RD U N F 2:1]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region DeactivateReply

void Cases::DeactivateReply_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::DeactivateReply>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"411/412 [N/S RD U 2:1] Success",
        L"O Phase3_Deactivate 411/411/413 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");
}

void Cases::DeactivateReply_TargetReplicaInstanceIdIsGreater()
{
    RunStaleMessageTest<MessageType::DeactivateReply>(
        L"Target Replica Not Found",
        L"SP1",
        L"411/412 [N/S RD U 3:1] Success",
        L"O Phase3_Deactivate 411/411/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");

    RunStaleMessageTest<MessageType::DeactivateReply>(
        L"Target Replica Id Is Greater",
        L"SP1",
        L"411/412 [N/S RD U 2:1] Success",
        L"O Phase3_Deactivate 411/411/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");
}

void Cases::DeactivateReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::DeactivateReply>(
        L"FTIsClosed",
        L"SP1",
        L"411/412 [N/S RD U 2:1] Success",
        L"C None 000/000/412 1:1 -",
        JobItemType::ReadOnly);
}

void Cases::DeactivateReply_LocalReplicaIsInClose()
{
    RunStaleMessageTest<MessageType::DeactivateReply>(
        L"LocalReplicaIsInDrop",
        L"SP1",
        L"411/412 [N/S RD U 2:1] Success",
        L"O Phase3_Deactivate 411/411/412 1:1 CMHc [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");

    RunStaleMessageTest<MessageType::DeactivateReply>(
        L"LocalReplicaIsInCreate",
        L"SP1",
        L"411/412 [N/S RD U 2:1] Success",
        L"O Phase3_Deactivate 411/411/412 1:1 S [N/N/P IC U N F 1:1] [N/N/S RD U N F 2:2]");
}

void Cases::DeactivateReply_LocalReplicaIsNotOpen()
{
    RunStaleMessageTest<MessageType::DeactivateReply>(
        L"LocalReplicaIsNotOpen",
        L"SP1",
        L"411/412 [N/S RD U 2:1] Success",
        L"O Phase3_Deactivate 411/411/412 1:1 - [N/N/P SB D N F 1:1] [N/N/S RD U N F 2:1]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region ActivateReply

void Cases::ActivateReply_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::ActivateReply>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");
}

void Cases::ActivateReply_TargetReplicaInstanceIdIsGreater()
{
    RunStaleMessageTest<MessageType::ActivateReply>(
        L"Target Replica Id is invalid",
        L"SP1",
        L"000/411 [N/S RD U 3:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:3]");

    RunStaleMessageTest<MessageType::ActivateReply>(
        L"Target replica id is greater",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");
}

void Cases::ActivateReply_TargetReplicaMustBeInCorrectState()
{
    // RemoteReplica is DD is stale
    RunStaleMessageTest<MessageType::ActivateReply>(
        L"RemoteReplica is DD",
        L"SP1",
        L"000/411 [N/S SB U 2:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S DD U RA A 2:1]",
        JobItemType::ReadOnly);

    RunStaleMessageTest<MessageType::ActivateReply>(
        L"RemoteReplica is RD, Incoming is SB",
        L"SP1",
        L"000/411 [N/S SB U 2:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U RA A 2:1]",
        JobItemType::ReadOnly);

    RunStaleMessageTest<MessageType::ActivateReply>(
        L"RemoteReplica is SB, Incoming is RD",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S SB U RA A 2:1]",
        JobItemType::ReadOnly);
}

void Cases::ActivateReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::ActivateReply>(
        L"FTIsClosed",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"C None 000/000/411 1:1 -",
        JobItemType::ReadOnly);
}

void Cases::ActivateReply_LocalReplicaIsInClose()
{
    RunStaleMessageTest<MessageType::ActivateReply>(
        L"LocalReplicaIsInClose",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");

    RunStaleMessageTest<MessageType::ActivateReply>(
        L"LocalReplicaIsInCreate",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1] [N/N/S RD U N F 2:2]");
}

void Cases::ActivateReply_LocalReplicaIsNotOpen()
{
    RunStaleMessageTest<MessageType::ActivateReply>(
        L"LocalReplicaIsNotOpen",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1] [N/N/S RD U N F 2:1]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region CreateReplicaReply

void Cases::CreateReplicaReply_MessageEpochLessThanFTEpoch()
{
    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"MessageEpoch Test_Open FT",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/422 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");
}

void Cases::CreateReplicaReply_TargetReplicaInstanceIdIsGreater()
{
    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"Target replica does not exist",
        L"SP1",
        L"000/411 [N/S RD U 3:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:3]");

    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"Target replica instance id is greater",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");
}

void Cases::CreateReplicaReply_TargetReplicaIsDown()
{
    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"Target replica is down",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD D N F 2:1]",
        JobItemType::ReadOnly);
}

void Cases::CreateReplicaReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"FTIsClosed",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"C None 000/000/411 1:1 -",
        JobItemType::ReadOnly);
}

void Cases::CreateReplicaReply_LocalReplicaIsInTransition()
{
    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"LocalReplicaIsInClose",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");

    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"LocalReplicaIsInCreate",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1] [N/N/S RD U N F 2:1]");
}

void Cases::CreateReplicaReply_LocalReplicaIsNotOpen()
{
    RunStaleMessageTest<MessageType::CreateReplicaReply>(
        L"LocalReplicaIsNotOpen",
        L"SP1",
        L"000/411 [N/S RD U 2:1] Success",
        L"O None 000/000/411 1:1 - [N/N/P RD D N F 1:1] [N/N/S RD U N F 2:1]",
        JobItemType::ReadOnly);
}
#pragma endregion

#pragma endregion

#pragma region IPC

#pragma region Report Fault

void Cases::ReportFault_LocalReplicaInstanceIdGreaterThanIncoming()
{
    RunStaleMessageTest<MessageType::ReportFault>(
        L"FT instance id mismatch",
        L"SP1",
        L"000/411 [P/P RD U 1:1] transient",
        L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]");
}

void Cases::ReportFault_LocalReplicaIsInClose()
{
    RunStaleMessageTest<MessageType::ReportFault>(
        L"LocalReplicaIsInClose",
        L"SP1",
        L"000/411 [N/P RD U 1:1] transient",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::ReportFault>(
        L"LocalReplicaIsInClose",
        L"SV1",
        L"000/411 [N/P RD U 1:1] permanent",
        L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");
}

void Cases::ReportFault_LocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::ReportFault>(
        L"LocalReplicaIsDown",
        L"SP1",
        L"000/411 [N/P RD U 1:1] transient",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

#pragma endregion

#pragma region ReplicaOpenReply

void Cases::ReplicaOpenReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::ReplicaOpenReply_LocalReplicaIsNotInCreate()
{
    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"Local Replica IB",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CM [N/N/P IB U N F 1:1]",
        JobItemType::ReadOnly);

    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");

    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"Local Replica RD",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        JobItemType::ReadOnly);
}

void Cases::ReplicaOpenReply_LocalReplicaInstanceIdIsNotExactMatch()
{
    //RunStaleMessageTest<MessageType::ReplicaOpenReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P IC U N F 1:1]",
    //    JobItemType::ReadOnly);

    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"Instance Id lesser in msg",
        L"SP1",
        L"000/411 [P/P RD U 1:2] Success -",
        L"O None 000/000/411 1:3 CM [N/N/P IC U N F 1:3]");
}

void Cases::ReplicaOpenReply_FTIsOpenAndLocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"Local Replica Is Down",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::ReplicaOpenReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

void Cases::ReplicaOpenReply_RuntimeDown()
{
    // Regression Test for #1615958
    // If a stale ReplicaOpen arrives after the runtime has gone down it should be dropped
    // In the bug the FT was

    ScenarioTestHolder holder;
    ScenarioTest& scenarioTest = holder.ScenarioTestObj;

    scenarioTest.AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/S SB U N F 1:1]");
    scenarioTest.ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"000/422 [N/I RD U 1:1]");
    scenarioTest.DumpFT(L"SP1");
    scenarioTest.ResetAll();
    scenarioTest.ProcessRuntimeClosedAndDrain(L"SP1");
    scenarioTest.ResetAll();

    scenarioTest.ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(L"SP1", L"000/422 [N/I RD U 1:1] GlobalLeaseLost -");

    scenarioTest.DumpFT(L"SP1");
}

void Cases::ReplicaOpenReply_FTIsReadyToAbort()
{
    RunFinalReplicaOpenStaleMessageTest<MessageType::ReplicaOpenReply>(
        L"SL1",
        L"000/411 [N/N RD U 1:1] GlobalLeaseLost -",
        L"O None 000/000/411 1:1 MS [N/N/N IC U N F 1:1]",
        RetryableErrorStateName::ReplicaOpen);
}

#pragma endregion

#pragma region ReplicaCloseReply

void Cases::ReplicaCloseReply_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    //RunStaleMessageTest<MessageType::ReplicaCloseReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P IC U N F 1:1]",
    //    JobItemType::ReadOnly);
}

void Cases::ReplicaCloseReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::ReplicaCloseReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::ReplicaCloseReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

#pragma endregion

#pragma region Stateful Service Reopen Reply

void Cases::StatefulServiceReopenReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::StatefulServiceReopenReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P SB U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::StatefulServiceReopenReply_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    //RunStaleMessageTest<MessageType::StatefulServiceReopenReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
    //    JobItemType::ReadOnly);
}

void Cases::StatefulServiceReopenReply_LocalReplicaIsInDrop()
{
    RunStaleMessageTest<MessageType::StatefulServiceReopenReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P SB U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::StatefulServiceReopenReply_LocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::StatefulServiceReopenReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P SB U 1:1] Success -",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::StatefulServiceReopenReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::StatefulServiceReopenReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P SB U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::StatefulServiceReopenReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P SB U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

void Cases::StatefulServiceReopenReply_FTIsReadyToAbort()
{
    RunFinalReplicaOpenStaleMessageTest<MessageType::StatefulServiceReopenReply>(
        L"SP1",
        L"000/411 [N/P SB U 1:1] GlobalLeaseLost -",
        L"O None 000/000/411 1:1 MS [N/N/P SB U N F 1:1]",
        RetryableErrorStateName::ReplicaReopen);
}

void Cases::StatefulServiceReopenReply_ReplicaIsNotSB()
{
    RunStaleMessageTest<MessageType::StatefulServiceReopenReply>(
        L"StaleReopenReply for FT where CreateReplica is being processed",
        L"SP1",
        L"000/411 [N/S SB U 1:1] Success -",
        L"O None 000/000/411 1:1 CMS [S/N/I IC U N F 1:1]",
        JobItemType::ReadOnly);
}

#pragma endregion

#pragma region UpdateConfigurationReply

void Cases::UpdateConfigurationReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::UpdateConfigurationReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::UpdateConfigurationReply_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    //RunStaleMessageTest<MessageType::UpdateConfigurationReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
    //    JobItemType::ReadOnly);
}

void Cases::UpdateConfigurationReply_LocalReplicaIsInDrop()
{
    RunStaleMessageTest<MessageType::UpdateConfigurationReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::UpdateConfigurationReply_LocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::UpdateConfigurationReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CM [N/N/P RD D N F 1:1]");
}

void Cases::UpdateConfigurationReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::UpdateConfigurationReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::UpdateConfigurationReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

#pragma endregion

#pragma region ReplicatorBuildIdleReplicaReply

void Cases::ReplicatorBuildIdleReplicaReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::ReplicatorBuildIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    //RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
    //    JobItemType::ReadOnly);
}

void Cases::ReplicatorBuildIdleReplicaReply_LocalReplicaIsInDrop()
{
    RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::ReplicatorBuildIdleReplicaReply_LocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::ReplicatorBuildIdleReplicaReply_RemoteReplicaInstanceIdMismatch()
{
    // remote instance id greater
    //RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
    //    L"Remote instance id greater",
    //    L"000/411 [P/P RD U 1:1] [N/I RD U 2:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I RD U N F 2:3]");

    /*RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
    L"Remote instance id lesser",
    L"000/411 [P/P RD U 1:1] [N/I RD U 2:2] Success -",
    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I RD U N F 2:1]");*/
}

void Cases::ReplicatorBuildIdleReplicaReply_RemoteReplicaDoesNotExist()
{
    RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
        L"Remote replica does not exist",
        L"SP1",
        L"000/411 [P/P RD U 1:1] [N/I RD U 2:2] Success -",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        JobItemType::ReadOnly);
}

void Cases::ReplicatorBuildIdleReplicaReply_RemoteReplicaIsDown()
{
    RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
        L"Remote replica is down",
        L"SP1",
        L"411/522 [S/P RD U 1:1] [S/I RD U 2:2] Success -",
        L"O Phase2_Catchup 411/000/522 1:1 CM [S/N/P RD U N F 1:1] [S/N/S IB D N R 2:2]",
        JobItemType::ReadOnly);
}

void Cases::ReplicatorBuildIdleReplicaReply_MessagePrimaryEpochIsLesser()
{
    RunStaleMessageTest<MessageType::ReplicatorBuildIdleReplicaReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/422 1:1 CM [N/N/P RD U N F 1:1]");
}

#pragma endregion

#pragma region ReplicatorRemoveIdleReplicaReply

void Cases::ReplicatorRemoveIdleReplicaReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::ReplicatorRemoveIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    //RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
    //    JobItemType::ReadOnly);
}

void Cases::ReplicatorRemoveIdleReplicaReply_LocalReplicaIsInDrop()
{
    RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::ReplicatorRemoveIdleReplicaReply_LocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::ReplicatorRemoveIdleReplicaReply_RemoteReplicaInstanceIdMismatch()
{
    // remote instance id greater
    //RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
    //    L"Remote instance id greater",
    //    L"000/411 [P/P RD U 1:1] [N/I RD U 2:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I RD U N F 2:3]");

    RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
        L"Remote instance id lesser",
        L"SP1",
        L"000/411 [P/P RD U 1:1] [N/I RD U 2:1] Success -",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I RD U N F 2:2]",
        JobItemType::ReadOnly);
}

void Cases::ReplicatorRemoveIdleReplicaReply_RemoteReplicaDoesNotExist()
{
    RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
        L"Remote replica does not exist",
        L"SP1",
        L"000/411 [P/P RD U 1:1] [N/I RD U 2:2] Success -",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        JobItemType::ReadOnly);
}

void Cases::ReplicatorRemoveIdleReplicaReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::ReplicatorRemoveIdleReplicaReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

#pragma endregion

#pragma region ReplicatorGetStatusReply

void Cases::ReplicatorGetStatusReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::ReplicatorGetStatusReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::ReplicatorGetStatusReply_LocalReplicaIsInDrop()
{
    RunStaleMessageTest<MessageType::ReplicatorGetStatusReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::ReplicatorGetStatusReply_LocalReplicaInstanceIdIsNotExactMatch()
{
    //RunStaleMessageTest<MessageType::ReplicatorGetStatusReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
    //    JobItemType::ReadOnly);

    RunStaleMessageTest<MessageType::ReplicatorGetStatusReply>(
        L"Instance Id lesser in msg",
        L"SP1",
        L"000/411 [P/P RD U 1:2] Success -",
        L"O None 000/000/411 1:3 CM [N/N/P RD U N F 1:3]");
}

void Cases::ReplicatorGetStatusReply_FTIsOpenAndLocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::ReplicatorGetStatusReply>(
        L"Local Replica Is Down",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::ReplicatorGetStatusReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::ReplicatorGetStatusReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::ReplicatorGetStatusReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

void Cases::ReplicatorGetStatusReply_LocalReplicaRoleIsPrimary()
{
    // Regression test for 1784404

    ScenarioTestHolder holder;
    ScenarioTest & scenarioTest = holder.ScenarioTestObj;

    scenarioTest.AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");

    scenarioTest.ProcessRAPMessageAndDrain<MessageType::ReplicatorGetStatusReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success -");

    scenarioTest.ValidateNoRAMessage();

    scenarioTest.ValidateFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");
}

#pragma endregion

#pragma region ReplicatorUpdateEpochAndGetStatusReply

void Cases::ReplicatorUpdateEpochAndGetStatusReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    //RunStaleMessageTest<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
    //    JobItemType::ReadOnly);
}

void Cases::ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsInDrop()
{
    RunStaleMessageTest<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::ReplicatorUpdateEpochAndGetStatusReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

#pragma endregion

#pragma region CancelCatchupReplicaSetReply

void Cases::CancelCatchupReplicaSetReply_FTIsClosed()
{
    RunStaleMessageTest<MessageType::CancelCatchupReplicaSetReply>(
        L"FT is closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/411 1:1 -");
}

void Cases::CancelCatchupReplicaSetReply_LocalReplicaInstanceIdIsGreaterThanMessage()
{
    //RunStaleMessageTest<MessageType::CancelCatchupReplicaSetReply>(
    //    L"Instance Id greater in msg",
    //    L"000/411 [P/P RD U 1:2] Success -",
    //    L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
    //    JobItemType::ReadOnly);
}

void Cases::CancelCatchupReplicaSetReply_LocalReplicaIsInDrop()
{
    RunStaleMessageTest<MessageType::CancelCatchupReplicaSetReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::CancelCatchupReplicaSetReply_LocalReplicaIsDown()
{
    RunStaleMessageTest<MessageType::CancelCatchupReplicaSetReply>(
        L"Local Replica ID",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::CancelCatchupReplicaSetReply_MessageEpochIsLesser()
{
    RunStaleMessageTest<MessageType::CancelCatchupReplicaSetReply>(
        L"Message Epoch lesser FT open",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1]");

    RunStaleMessageTest<MessageType::CancelCatchupReplicaSetReply>(
        L"Message Epoch lesser FT closed",
        L"SP1",
        L"000/411 [P/P RD U 1:1] Success -",
        L"C None 000/000/412 1:1 -");
}

#pragma endregion

#pragma endregion // IPC

void Cases::NewReplicasAreNotStale()
{
    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"000/411 [N/P RD U 1:1] [N/S RD U 2:1]");
}

void Cases::ReplicaWithLowerInstanceIsStale()
{
    VerifyBodyIsStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:2]",
        L"000/411 [N/P RD U 1:1]");

    VerifyBodyIsStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD D N F 1:2]",
        L"000/411 [N/P RD U 1:1]");

    VerifyBodyIsStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:2]",
        L"000/411 [N/P RD D 1:1]");

    VerifyBodyIsStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD D N F 1:2]",
        L"000/411 [N/P RD D 1:1]");
}

void Cases::ReplicaWithEqualInstance()
{
    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]",
        L"000/411 [N/P RD U 1:2]");

    VerifyBodyIsStale(
        L"O None 000/000/411 1:2 CM [N/N/P RD D N F 1:2]",
        L"000/411 [N/P RD U 1:2]");

    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]",
        L"000/411 [N/P RD D 1:2]");

    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:2 CM [N/N/P RD D N F 1:2]",
        L"000/411 [N/P RD D 1:2]");
}

void Cases::ReplicaWithHigherInstance()
{
    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"000/411 [N/P RD U 1:2]");

    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD D N F 1:1]",
        L"000/411 [N/P RD U 1:2]");

    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"000/411 [N/P RD D 1:2]");

    VerifyBodyIsNotStale(
        L"O None 000/000/411 1:1 CM [N/N/P RD D N F 1:1]",
        L"000/411 [N/P RD D 1:2]");
}
static const boost::ut::suite<"StateMachine/TestStateMachine_StalenessSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_StalenessSuite/MessageWithLowerGenerationNumberIsDropped_FM"_test = [] { Cases().MessageWithLowerGenerationNumberIsDropped_FM(); };
    "StateMachine/TestStateMachine_StalenessSuite/MessageWithLowerGenerationNumberIsDropped_FMM"_test = [] { Cases().MessageWithLowerGenerationNumberIsDropped_FMM(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddInstance_MessageEpochLessThanFTEpoch"_test = [] { Cases().AddInstance_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddInstance_LocalReplicaInstanceIdGreaterThanMessage"_test = [] { Cases().AddInstance_LocalReplicaInstanceIdGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddInstance_LocalReplicaInstanceIdGreaterThanMessageFTClosed"_test = [] { Cases().AddInstance_LocalReplicaInstanceIdGreaterThanMessageFTClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddInstance_LocalReplicaIsTransitioning"_test = [] { Cases().AddInstance_LocalReplicaIsTransitioning(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddPrimary_MessageEpochLessThanFTEpoch"_test = [] { Cases().AddPrimary_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddPrimary_LocalReplicaInstanceIdGreaterThanMessage"_test = [] { Cases().AddPrimary_LocalReplicaInstanceIdGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddPrimary_LocalReplicaIsTransitioning"_test = [] { Cases().AddPrimary_LocalReplicaIsTransitioning(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddPrimary_LocalReplicaInstanceIdGreaterAndFTIsClosed"_test = [] { Cases().AddPrimary_LocalReplicaInstanceIdGreaterAndFTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddReplica_MessageEpochMismatch"_test = [] { Cases().AddReplica_MessageEpochMismatch(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddReplica_FTIsClosed"_test = [] { Cases().AddReplica_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddReplica_LocalReplicaNotOpen"_test = [] { Cases().AddReplica_LocalReplicaNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddReplica_LocalReplicaIsTransitioning"_test = [] { Cases().AddReplica_LocalReplicaIsTransitioning(); };
    "StateMachine/TestStateMachine_StalenessSuite/AddReplica_LocalReplicaStandBy"_test = [] { Cases().AddReplica_LocalReplicaStandBy(); };
    "StateMachine/TestStateMachine_StalenessSuite/RemoveReplica_MessageEpochMismatch"_test = [] { Cases().RemoveReplica_MessageEpochMismatch(); };
    "StateMachine/TestStateMachine_StalenessSuite/RemoveReplica_FTIsClosed"_test = [] { Cases().RemoveReplica_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/RemoveReplica_LocalReplicaNotOpen"_test = [] { Cases().RemoveReplica_LocalReplicaNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/RemoveReplica_LocalReplicaIsTransitioning"_test = [] { Cases().RemoveReplica_LocalReplicaIsTransitioning(); };
    "StateMachine/TestStateMachine_StalenessSuite/RemoveReplica_LocalReplicaStandBy"_test = [] { Cases().RemoveReplica_LocalReplicaStandBy(); };
    "StateMachine/TestStateMachine_StalenessSuite/DoReconfiguration_MessageEpochIsLessThanFTEpoch"_test = [] { Cases().DoReconfiguration_MessageEpochIsLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/DoReconfiguration_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().DoReconfiguration_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/DoReconfiguration_LocalReplicaIsNotOpen"_test = [] { Cases().DoReconfiguration_LocalReplicaIsNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/DoReconfiguration_LocalReplicaIsInTransition"_test = [] { Cases().DoReconfiguration_LocalReplicaIsInTransition(); };
    "StateMachine/TestStateMachine_StalenessSuite/DoReconfiguration_AbortPhase2_Retry"_test = [] { Cases().DoReconfiguration_AbortPhase2_Retry(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplica_MessageEpochLessThanFTEpoch"_test = [] { Cases().CreateReplica_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplica_LocalReplicaInstanceIdGreaterThanMessage"_test = [] { Cases().CreateReplica_LocalReplicaInstanceIdGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplica_LocalReplicaIsInTransition"_test = [] { Cases().CreateReplica_LocalReplicaIsInTransition(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosed"_test = [] { Cases().CreateReplica_LocalReplicaInstanceIdGreaterAndFTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSN_MessageEpochLessThanFTEpoch"_test = [] { Cases().GetLSN_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSN_LocalReplicaInstanceIdGreaterThanMessage"_test = [] { Cases().GetLSN_LocalReplicaInstanceIdGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSN_LocalReplicaIsInTransition"_test = [] { Cases().GetLSN_LocalReplicaIsInTransition(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSN_LocalReplicaIsInCreate"_test = [] { Cases().GetLSN_LocalReplicaIsInCreate(); };
    "StateMachine/TestStateMachine_StalenessSuite/Deactivate_MessageEpochLessThanFTEpoch"_test = [] { Cases().Deactivate_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/Deactivate_LocalReplicaIsInTransition"_test = [] { Cases().Deactivate_LocalReplicaIsInTransition(); };
    "StateMachine/TestStateMachine_StalenessSuite/Deactivate_LocalReplicaIsNotOpen"_test = [] { Cases().Deactivate_LocalReplicaIsNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/Deactivate_LocalReplicaIsInCreate"_test = [] { Cases().Deactivate_LocalReplicaIsInCreate(); };
    "StateMachine/TestStateMachine_StalenessSuite/Deactivate_ConfigBodySanityTest"_test = [] { Cases().Deactivate_ConfigBodySanityTest(); };
    "StateMachine/TestStateMachine_StalenessSuite/Activate_MessageEpochLessThanFTEpoch"_test = [] { Cases().Activate_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/Activate_LocalReplicaIsInTransition"_test = [] { Cases().Activate_LocalReplicaIsInTransition(); };
    "StateMachine/TestStateMachine_StalenessSuite/Activate_LocalReplicaIsNotOpen"_test = [] { Cases().Activate_LocalReplicaIsNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/Activate_LocalReplicaIsInCreate"_test = [] { Cases().Activate_LocalReplicaIsInCreate(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSNReply_MessageEpochLessThanFTEpoch"_test = [] { Cases().GetLSNReply_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSNReply_FTIsInIncorrectReconfigurationStage"_test = [] { Cases().GetLSNReply_FTIsInIncorrectReconfigurationStage(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSNReply_TargetReplicaInstanceIdMismatch"_test = [] { Cases().GetLSNReply_TargetReplicaInstanceIdMismatch(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSNReply_FTIsClosed"_test = [] { Cases().GetLSNReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSNReply_LocalReplicaIsInTransition"_test = [] { Cases().GetLSNReply_LocalReplicaIsInTransition(); };
    "StateMachine/TestStateMachine_StalenessSuite/GetLSNReply_LocalReplicaIsNotOpen"_test = [] { Cases().GetLSNReply_LocalReplicaIsNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/DeactivateReply_MessageEpochLessThanFTEpoch"_test = [] { Cases().DeactivateReply_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/DeactivateReply_TargetReplicaInstanceIdIsGreater"_test = [] { Cases().DeactivateReply_TargetReplicaInstanceIdIsGreater(); };
    "StateMachine/TestStateMachine_StalenessSuite/DeactivateReply_FTIsClosed"_test = [] { Cases().DeactivateReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/DeactivateReply_LocalReplicaIsInClose"_test = [] { Cases().DeactivateReply_LocalReplicaIsInClose(); };
    "StateMachine/TestStateMachine_StalenessSuite/DeactivateReply_LocalReplicaIsNotOpen"_test = [] { Cases().DeactivateReply_LocalReplicaIsNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/ActivateReply_MessageEpochLessThanFTEpoch"_test = [] { Cases().ActivateReply_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/ActivateReply_TargetReplicaInstanceIdIsGreater"_test = [] { Cases().ActivateReply_TargetReplicaInstanceIdIsGreater(); };
    "StateMachine/TestStateMachine_StalenessSuite/ActivateReply_TargetReplicaMustBeInCorrectState"_test = [] { Cases().ActivateReply_TargetReplicaMustBeInCorrectState(); };
    "StateMachine/TestStateMachine_StalenessSuite/ActivateReply_FTIsClosed"_test = [] { Cases().ActivateReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/ActivateReply_LocalReplicaIsInClose"_test = [] { Cases().ActivateReply_LocalReplicaIsInClose(); };
    "StateMachine/TestStateMachine_StalenessSuite/ActivateReply_LocalReplicaIsNotOpen"_test = [] { Cases().ActivateReply_LocalReplicaIsNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplicaReply_MessageEpochLessThanFTEpoch"_test = [] { Cases().CreateReplicaReply_MessageEpochLessThanFTEpoch(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplicaReply_TargetReplicaInstanceIdIsGreater"_test = [] { Cases().CreateReplicaReply_TargetReplicaInstanceIdIsGreater(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplicaReply_TargetReplicaIsDown"_test = [] { Cases().CreateReplicaReply_TargetReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplicaReply_FTIsClosed"_test = [] { Cases().CreateReplicaReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplicaReply_LocalReplicaIsInTransition"_test = [] { Cases().CreateReplicaReply_LocalReplicaIsInTransition(); };
    "StateMachine/TestStateMachine_StalenessSuite/CreateReplicaReply_LocalReplicaIsNotOpen"_test = [] { Cases().CreateReplicaReply_LocalReplicaIsNotOpen(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReportFault_LocalReplicaInstanceIdGreaterThanIncoming"_test = [] { Cases().ReportFault_LocalReplicaInstanceIdGreaterThanIncoming(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReportFault_LocalReplicaIsInClose"_test = [] { Cases().ReportFault_LocalReplicaIsInClose(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReportFault_LocalReplicaIsDown"_test = [] { Cases().ReportFault_LocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaOpenReply_FTIsClosed"_test = [] { Cases().ReplicaOpenReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaOpenReply_LocalReplicaIsNotInCreate"_test = [] { Cases().ReplicaOpenReply_LocalReplicaIsNotInCreate(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaOpenReply_LocalReplicaInstanceIdIsNotExactMatch"_test = [] { Cases().ReplicaOpenReply_LocalReplicaInstanceIdIsNotExactMatch(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaOpenReply_FTIsOpenAndLocalReplicaIsDown"_test = [] { Cases().ReplicaOpenReply_FTIsOpenAndLocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaOpenReply_MessageEpochIsLesser"_test = [] { Cases().ReplicaOpenReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaOpenReply_RuntimeDown"_test = [] { Cases().ReplicaOpenReply_RuntimeDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaOpenReply_FTIsReadyToAbort"_test = [] { Cases().ReplicaOpenReply_FTIsReadyToAbort(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaCloseReply_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().ReplicaCloseReply_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaCloseReply_MessageEpochIsLesser"_test = [] { Cases().ReplicaCloseReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/StatefulServiceReopenReply_FTIsClosed"_test = [] { Cases().StatefulServiceReopenReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/StatefulServiceReopenReply_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().StatefulServiceReopenReply_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/StatefulServiceReopenReply_LocalReplicaIsInDrop"_test = [] { Cases().StatefulServiceReopenReply_LocalReplicaIsInDrop(); };
    "StateMachine/TestStateMachine_StalenessSuite/StatefulServiceReopenReply_LocalReplicaIsDown"_test = [] { Cases().StatefulServiceReopenReply_LocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/StatefulServiceReopenReply_MessageEpochIsLesser"_test = [] { Cases().StatefulServiceReopenReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/StatefulServiceReopenReply_FTIsReadyToAbort"_test = [] { Cases().StatefulServiceReopenReply_FTIsReadyToAbort(); };
    "StateMachine/TestStateMachine_StalenessSuite/StatefulServiceReopenReply_ReplicaIsNotSB"_test = [] { Cases().StatefulServiceReopenReply_ReplicaIsNotSB(); };
    "StateMachine/TestStateMachine_StalenessSuite/UpdateConfigurationReply_FTIsClosed"_test = [] { Cases().UpdateConfigurationReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/UpdateConfigurationReply_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().UpdateConfigurationReply_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/UpdateConfigurationReply_LocalReplicaIsInDrop"_test = [] { Cases().UpdateConfigurationReply_LocalReplicaIsInDrop(); };
    "StateMachine/TestStateMachine_StalenessSuite/UpdateConfigurationReply_LocalReplicaIsDown"_test = [] { Cases().UpdateConfigurationReply_LocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/UpdateConfigurationReply_MessageEpochIsLesser"_test = [] { Cases().UpdateConfigurationReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_FTIsClosed"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_LocalReplicaIsInDrop"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_LocalReplicaIsInDrop(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_LocalReplicaIsDown"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_LocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_RemoteReplicaInstanceIdMismatch"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_RemoteReplicaInstanceIdMismatch(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_RemoteReplicaDoesNotExist"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_RemoteReplicaDoesNotExist(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_RemoteReplicaIsDown"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_RemoteReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorBuildIdleReplicaReply_MessagePrimaryEpochIsLesser"_test = [] { Cases().ReplicatorBuildIdleReplicaReply_MessagePrimaryEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorRemoveIdleReplicaReply_FTIsClosed"_test = [] { Cases().ReplicatorRemoveIdleReplicaReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorRemoveIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().ReplicatorRemoveIdleReplicaReply_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorRemoveIdleReplicaReply_LocalReplicaIsInDrop"_test = [] { Cases().ReplicatorRemoveIdleReplicaReply_LocalReplicaIsInDrop(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorRemoveIdleReplicaReply_LocalReplicaIsDown"_test = [] { Cases().ReplicatorRemoveIdleReplicaReply_LocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorRemoveIdleReplicaReply_RemoteReplicaInstanceIdMismatch"_test = [] { Cases().ReplicatorRemoveIdleReplicaReply_RemoteReplicaInstanceIdMismatch(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorRemoveIdleReplicaReply_RemoteReplicaDoesNotExist"_test = [] { Cases().ReplicatorRemoveIdleReplicaReply_RemoteReplicaDoesNotExist(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorRemoveIdleReplicaReply_MessageEpochIsLesser"_test = [] { Cases().ReplicatorRemoveIdleReplicaReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorGetStatusReply_FTIsClosed"_test = [] { Cases().ReplicatorGetStatusReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorGetStatusReply_LocalReplicaIsInDrop"_test = [] { Cases().ReplicatorGetStatusReply_LocalReplicaIsInDrop(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorGetStatusReply_LocalReplicaInstanceIdIsNotExactMatch"_test = [] { Cases().ReplicatorGetStatusReply_LocalReplicaInstanceIdIsNotExactMatch(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorGetStatusReply_FTIsOpenAndLocalReplicaIsDown"_test = [] { Cases().ReplicatorGetStatusReply_FTIsOpenAndLocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorGetStatusReply_MessageEpochIsLesser"_test = [] { Cases().ReplicatorGetStatusReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorGetStatusReply_LocalReplicaRoleIsPrimary"_test = [] { Cases().ReplicatorGetStatusReply_LocalReplicaRoleIsPrimary(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorUpdateEpochAndGetStatusReply_FTIsClosed"_test = [] { Cases().ReplicatorUpdateEpochAndGetStatusReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsInDrop"_test = [] { Cases().ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsInDrop(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsDown"_test = [] { Cases().ReplicatorUpdateEpochAndGetStatusReply_LocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicatorUpdateEpochAndGetStatusReply_MessageEpochIsLesser"_test = [] { Cases().ReplicatorUpdateEpochAndGetStatusReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/CancelCatchupReplicaSetReply_FTIsClosed"_test = [] { Cases().CancelCatchupReplicaSetReply_FTIsClosed(); };
    "StateMachine/TestStateMachine_StalenessSuite/CancelCatchupReplicaSetReply_LocalReplicaInstanceIdIsGreaterThanMessage"_test = [] { Cases().CancelCatchupReplicaSetReply_LocalReplicaInstanceIdIsGreaterThanMessage(); };
    "StateMachine/TestStateMachine_StalenessSuite/CancelCatchupReplicaSetReply_LocalReplicaIsInDrop"_test = [] { Cases().CancelCatchupReplicaSetReply_LocalReplicaIsInDrop(); };
    "StateMachine/TestStateMachine_StalenessSuite/CancelCatchupReplicaSetReply_LocalReplicaIsDown"_test = [] { Cases().CancelCatchupReplicaSetReply_LocalReplicaIsDown(); };
    "StateMachine/TestStateMachine_StalenessSuite/CancelCatchupReplicaSetReply_MessageEpochIsLesser"_test = [] { Cases().CancelCatchupReplicaSetReply_MessageEpochIsLesser(); };
    "StateMachine/TestStateMachine_StalenessSuite/NewReplicasAreNotStale"_test = [] { Cases().NewReplicasAreNotStale(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaWithLowerInstanceIsStale"_test = [] { Cases().ReplicaWithLowerInstanceIsStale(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaWithEqualInstance"_test = [] { Cases().ReplicaWithEqualInstance(); };
    "StateMachine/TestStateMachine_StalenessSuite/ReplicaWithHigherInstance"_test = [] { Cases().ReplicaWithHigherInstance(); };
};
}

}

#pragma endregion //Staleness

#pragma region Reconfiguration

class TestStateMachine_Reconfiguration
{
protected:
    TestStateMachine_Reconfiguration() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_Reconfiguration() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

public:
    void SwapPrimary_CancelCatchup_ResetReplicatorUpdateConfiguration();
    void SwapPrimary_UpdateReplicatorConfigurationShouldBeReset();

    void ActivateMessageReceivedWhileRAPReplyPendingForOtherMessage();
    void DeactivateMessageReceivedForStandByReplica();

    void UpdateReplicatorConfigurationIsNotSetIfDoReconfigurationCompletesTheReconfiguration();
    void CatchupCompleteInSwapPrimaryResetsUpdateReplicatorConfiguration();
    void ErrorOnCatchupCompleteInSwapPrimaryDoesNotResetUpdateReplicatorConfiguration();
    void SwapPrimaryDoesNotResetUpdateReplicatorConfigurationIfItIsNotCatchupComplete();

    void ActivateAfterReplicatorGetStatusIsDropped();

    void DroppedIdleSendsReplicatorRemoveReplica();

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_Reconfiguration::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();

    return true;
}

bool TestStateMachine_Reconfiguration::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

namespace StateMachine
{

namespace TestStateMachine_ReconfigurationSuite
{
struct Cases : TestStateMachine_Reconfiguration
{
    void ActivateClearsSenderNode();
    void SwapPrimary_DemoteCompleted_UCReply();
    void SwapPrimary_CancelCatchup_ResetReplicatorUpdateConfiguration();
    void SwapPrimary_ChangeConfigurationNotPerformed();
    void SwapPrimary_UpdateReplicatorConfigurationShouldBeReset();
    void DeactivateMessageReceivedForStandByReplica();
    void UpdateReplicatorConfigurationIsNotSetIfDoReconfigurationCompletesTheReconfiguration();
    void CatchupCompleteInSwapPrimaryResetsUpdateReplicatorConfiguration();
    void UCReplyInSwapShouldNotCompleteReconfig();
    void ErrorOnCatchupCompleteInSwapPrimaryDoesNotResetUpdateReplicatorConfiguration();
    void SwapPrimaryDoesNotResetUpdateReplicatorConfigurationIfItIsNotCatchupComplete();
    void DroppedIdleSendsReplicatorRemoveReplica();
    void ICIsSetInActivate();
};

void Cases::ActivateClearsSenderNode()
{
    /*
        0. I/S promotes this replica
        1. This replica becomes primary
        2. Swap primary and then a stale uc reply
    */

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/I IB U N F 1:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::Activate>(2, L"SP1", L"411/412 [P/P RD U 2:1] [I/S RD U 1:1]");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/412 [I/S RD U 1:1] [P/P RD U 2:1] [I/S RD U 1:1] Success -");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/412 1:1 CM [N/N/S RD U N F 1:1] [N/N/P RD U N F 2:1]");
    Verify::AreEqual(scenarioTest_->GetFT(L"SP1").SenderNode, ReconfigurationAgent::InvalidNode, L"SenderNode");
}


void Cases::SwapPrimary_DemoteCompleted_UCReply()
{
    /*
        1. During swap primary demote has completed on the old primary but there is a stale UC reply pending
        2. UC reply arrives
        3. primary should be no op
    */

    scenarioTest_->AddFT(L"SP1", L"O None 411/000/422 1:1 CM [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1] [P/P RD U 1:1] [S/S RD U 2:1] Success -");

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/422 1:1 CM [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1]");
}

void Cases::SwapPrimary_CancelCatchup_ResetReplicatorUpdateConfiguration()
{
    // If the update configuration flag is set on the FT while an abort catchup is pending during swap primary,
    // then the flag should be reset on receiving the reply from RAP, defect#:1236424

    scenarioTest_->AddFT(L"SP1", L"O Abort_Phase0_Demote 411/000/422 1:1 BCM [P/N/S RD U N 0 1:1] [S/N/S DD D N 0 2:1] [S/N/P RD U N 0 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::CancelCatchupReplicaSetReply>(L"SP1", L"411/422 [P/S RD U 1:1] Success");

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/422 1:1 CM [P/N/P RD U N 0 1:1] [S/N/S DD D N 0 2:1] [S/N/S RD U N 0 3:1]");
}

void Cases::SwapPrimary_ChangeConfigurationNotPerformed()
{
    // During SwapPrimary, ChangeConfiguration will not be performed if a replica exists with better catchup capability
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/S RD U N F 1:1] [N/N/P RD U N F 2:1] [N/N/S RD U N F 3:1] [N/N/S RD U N F 4:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/422 [S/P RD U 1:1] [P/S RD U 2:1] [S/S RD U 3:1] [S/S RD U 4:1] 10");
    scenarioTest_->DumpFT(L"SP1");

    // Replica one node 1 doesn't have catch up capability
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(L"SP1", L"411/422 [P/S RD U 1:1 0 2] Success");
    scenarioTest_->DumpFT(L"SP1");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(4, L"SP1", L"411/422 {411:0} [N/S RD U 4:1 1 1] Success");
    scenarioTest_->DumpFT(L"SP1");
    
    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(2, L"SP1", L"411/422 {411:0} [N/P RD U 2:1 2 2] Success");
    scenarioTest_->DumpFT(L"SP1");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(3, L"SP1", L"411/422 {411:0} [N/S RD U 3:1 2 2] Success");
    scenarioTest_->DumpFT(L"SP1");

    // Verify that RA sends Deactivate message to node 4, instead of performing ChangeConfiguration
    scenarioTest_->ValidateRAMessage<MessageType::Deactivate>(4);
}


void Cases::SwapPrimary_UpdateReplicatorConfigurationShouldBeReset()
{
    // The UpdateReplicatorConfiguration flag should be reset when RA gets a UC Reply from RAP
    // and the replicator configuration matches the RA configuration
    // Regression test for: #1186742
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/422 [P/S RD U 1:1] [S/P RD U 2:1] [S/S RD U 3:1]");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase0_Demote 411/000/422 {411:0} 1:1 CMN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S RD U N F 3:1]");
    scenarioTest_->ResetAll();

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/422 [P/S RD U 1:1] [S/P RD U 2:1] [S/S RD D 3:1]");

    // Updated message should be sent to RAP for catchup
    scenarioTest_->ValidateRAPMessage<MessageType::UpdateConfiguration>(L"SP1", L"411/422 [P/S RD U 1:1] [P/S RD U 1:1] [S/P RD U 2:1] [S/S RD D 3:1] C");
    scenarioTest_->ResetAll();

    // Let UC Reply for the first message come
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1] [P/P RD U 1:1] [S/S RD U 2:1] [S/S RD U 3:1] Success");

    // Update repliator config should still be set
    scenarioTest_->ValidateFT(L"SP1", L"O Phase0_Demote 411/000/422 {411:0} 1:1 CMBN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S RD D N F 3:1]");
    scenarioTest_->ResetAll();

    // update configuration reply from RAP. now configuration is updated so the flag should be reset
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1] [P/P RD U 1:1] [S/S RD U 2:1] [S/S RD D 3:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase0_Demote 411/000/422 {411:0} 1:1 CMN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S RD D N F 3:1]");
}

void Cases::DeactivateMessageReceivedForStandByReplica()
{
    // Regression test for bug: 1456036

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 2:1 CM [N/N/S SB U N F 2:1] [N/N/P RD U N F 1:1] [N/N/S RD U N F 3:1] [N/N/S RD U N F 4:1] [N/N/S RD U N F 5:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(1, L"SP1", L"411/412 false [S/I SB U 2:1] [P/I RD D 1:1] [S/S RD D 3:1] [S/S RD D 4:1] [S/P RD U 5:1]");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/412 2:1 CM [N/N/I SB U N F 2:1]");
}

void Cases::UpdateReplicatorConfigurationIsNotSetIfDoReconfigurationCompletesTheReconfiguration()
{
    // Regression test for bug#: 1461235

    scenarioTest_->AddFT(L"SP1", L"O Phase4_Activate 411/411/422 1:1 CMN [P/S/S RD U N F 1:1] [S/S/S RD U N F 2:1] [S/S/S RD U RA F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/422 [P/S RD U 1:1] [S/S RD U 2:1] [S/S RD D 3:1]");

    // UpdateReplicatorConfig should not be set because the reconfig has been completed by the message above
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/422 1:1 CM [N/N/S RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/S RD D N F 3:1]");
}

void Cases::CatchupCompleteInSwapPrimaryResetsUpdateReplicatorConfiguration()
{
    // Regression test for bug#: 1559085
    // 1. Swap primary with three replicas
    // 2. Catchup All completes but UC Reply is slow
    // 3. One of the replicas is dropped so RA sets UpdateReplicatorConfiguration to true on DoReconfiguration message retry
    // 4. UC Reply comes in. At this time catchup all has completed and the replicator has transitioned to secondary but UpdateReplicatorConfiguration is true because in the reply the replica is Up and Ready (it was created before the replica dropped message came in to RA)

    scenarioTest_->AddFT(L"SP1", L"O Phase0_Demote 411/000/422 {411:0} 1:1 CMBN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");

    // Slow UpdateConfiguration Reply
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1 2 2] [P/S RD U 1:1 2 2] [S/S RD U 2:1] [S/S RD U 3:1] Success C");

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/422 {411:0} 1:1 CMN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");
}

void Cases::UCReplyInSwapShouldNotCompleteReconfig()
{
    /*
        Similar to above
        1. Swap primay
        2. UC reply with catchup arrives and transitions to None
        3. UC reply then arrives again and should be treated as stale
    */
    scenarioTest_->AddFT(L"SP1", L"O Phase0_Demote 411/000/422 {411:0} 1:1 CMN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1]");

    // Slow UpdateConfiguration Reply
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1 2 2] [P/P RD U 1:1] [S/S RD U 2:1] Success C");
    scenarioTest_->DumpFT(L"SP1");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1 2 2] [P/P RD U 1:1] [S/S RD U 2:1] Success -");

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/422 {411:0} 1:1 CMN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1]");
}

void Cases::ErrorOnCatchupCompleteInSwapPrimaryDoesNotResetUpdateReplicatorConfiguration()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 411/000/422 {411:0} 1:1 CMB [P/N/P RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");

    // Slow UpdateConfiguration Reply
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1] [S/S RD U 2:1] [S/S RD U 3:1] GlobalLeaseLost C");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 411/000/422 {411:0} 1:1 CMB [P/N/P RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");
}

void Cases::SwapPrimaryDoesNotResetUpdateReplicatorConfigurationIfItIsNotCatchupComplete()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 411/000/422 {411:0} 1:1 CMBN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/422 [P/S RD U 1:1] [S/S RD U 2:1] [S/S RD U 3:1] Success");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 411/000/422 {411:0} 1:1 CMBN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S DD D N F 3:1]");
}

void Cases::DroppedIdleSendsReplicatorRemoveReplica()
{
    // Regression test for 1776050
    // RA has an Idle RD replica
    // FM sends DoReconfiguration from I/S RD U which gets dropped
    // FM sends DoReconfiguration from I/S DD D
    // RA should remove the replica from idle list
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/I RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/412 [P/P RD U 1:1] [S/S RD U 2:1] [I/S DD D 3:1]");
    scenarioTest_->ValidateRAPMessage<MessageType::ReplicatorRemoveIdleReplica>(L"SP1", L"411/412 [P/P RD U 1:1] [I/I RD D 3:1] -");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 411/000/412 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S RD U N F 2:1] [I/N/S RD D N R 3:1]");
}

void Cases::ICIsSetInActivate()
{
    /*
        Regression test for 10280268

        ic must be set during phase4 because it tells the fm that deactivation is complete

        the fm will ignore cc if pc is set and there is no ic (because it is equivalent to getlsn and the cc epoch and set on the ra are not the same)

        on remote replicas, when activate is received the pc is cleared which makes the ic and the cc the same and 
        the fm will consider the ic/cc as the activated epoch
    */

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I RD U N F 2:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/412 [P/P RD U 1:1] [I/S RD U 2:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/412 [P/P RD U 1:1] [P/P RD U 1:1] [I/S RD U 2:1] Success C");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase4_Activate 411/412/412 1:1 CMN [P/P/P RD U RAP F 1:1] [I/S/S RD U RA F 2:1]");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ReconfigurationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReconfigurationSuite/ActivateClearsSenderNode"_test = [] { Cases().ActivateClearsSenderNode(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/SwapPrimary_DemoteCompleted_UCReply"_test = [] { Cases().SwapPrimary_DemoteCompleted_UCReply(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/SwapPrimary_CancelCatchup_ResetReplicatorUpdateConfiguration"_test = [] { Cases().SwapPrimary_CancelCatchup_ResetReplicatorUpdateConfiguration(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/SwapPrimary_ChangeConfigurationNotPerformed"_test = [] { Cases().SwapPrimary_ChangeConfigurationNotPerformed(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/SwapPrimary_UpdateReplicatorConfigurationShouldBeReset"_test = [] { Cases().SwapPrimary_UpdateReplicatorConfigurationShouldBeReset(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/DeactivateMessageReceivedForStandByReplica"_test = [] { Cases().DeactivateMessageReceivedForStandByReplica(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/UpdateReplicatorConfigurationIsNotSetIfDoReconfigurationCompletesTheReconfiguration"_test = [] { Cases().UpdateReplicatorConfigurationIsNotSetIfDoReconfigurationCompletesTheReconfiguration(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/CatchupCompleteInSwapPrimaryResetsUpdateReplicatorConfiguration"_test = [] { Cases().CatchupCompleteInSwapPrimaryResetsUpdateReplicatorConfiguration(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/UCReplyInSwapShouldNotCompleteReconfig"_test = [] { Cases().UCReplyInSwapShouldNotCompleteReconfig(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/ErrorOnCatchupCompleteInSwapPrimaryDoesNotResetUpdateReplicatorConfiguration"_test = [] { Cases().ErrorOnCatchupCompleteInSwapPrimaryDoesNotResetUpdateReplicatorConfiguration(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/SwapPrimaryDoesNotResetUpdateReplicatorConfigurationIfItIsNotCatchupComplete"_test = [] { Cases().SwapPrimaryDoesNotResetUpdateReplicatorConfigurationIfItIsNotCatchupComplete(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/DroppedIdleSendsReplicatorRemoveReplica"_test = [] { Cases().DroppedIdleSendsReplicatorRemoveReplica(); };
    "StateMachine/TestStateMachine_ReconfigurationSuite/ICIsSetInActivate"_test = [] { Cases().ICIsSetInActivate(); };
};
}

}

#pragma endregion

#pragma region AddPrimary

class TestStateMachine_AddPrimary
{
protected:
    TestStateMachine_AddPrimary() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_AddPrimary() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_AddPrimary::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();

    return true;
}

bool TestStateMachine_AddPrimary::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

namespace StateMachine
{

namespace TestStateMachine_AddPrimarySuite
{
struct Cases : TestStateMachine_AddPrimary
{
    void RAPReplicaOpenReply_ServiceTypeNotRegistered();
    void RecreateOfReplicaOpenFailureShouldNotResultInReply();
    void ReadyReplicaShouldSendBackReply();
    void AddPrimaryIsDroppedIfNodeIsNotReady();
    void AddInstanceIsDroppedIfNodeIsNotReady();
};

void Cases::RAPReplicaOpenReply_ServiceTypeNotRegistered()
{
    // If a retryable error is returned from RAP during replica open, then RA should retry the message
    // and not send the reply back to FM (which would mark the replica as dropped), defect#:1201758
    scenarioTest_->AddFT(L"SP1", L"O None 411/000/422 1:1 MS [N/N/P IC U N 0 1:1]");
    scenarioTest_->GetFT(L"SP1").RetryableErrorStateObj.Test_Set(RetryableErrorStateName::ReplicaOpen, 1);

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(L"SP1", L"411/422 [N/P RD U 1:1] FABRIC_E_SERVICE_TYPE_NOT_REGISTERED -");

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/422 1:1 MS [N/N/P IC U N 0 1:1]");

    // This is the important validation to ensure no messages to FM are generated
    scenarioTest_->ValidateNoFMMessages();
}

void Cases::RecreateOfReplicaOpenFailureShouldNotResultInReply()
{
    // Regression test for 1184423
    // Failure to open a persisted replica that was SB (not reopen but change role)
    // should result in a retry from FM and not that FM drops the replica
    // 1. FM sends AddPrimary
    // 2. RA sends Replica Open
    // 3. Replica reports fault
    // 4. RA reopens replica
    // 4. FM sends AddPrimary
    // 5. RA sends replica open
    // 6. Replica Open Fails (e.g. change role failure)
    // 7. RA should drop the replica and send replica dropped to FM
    scenarioTest_->UTContext.Hosting.AddFindServiceTypeExpectation(Default::GetInstance().SP1_SP1_STContext, ErrorCodeValue::Success);
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"SP1", L"411/422 [N/P RD U 1:1]");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReportFault>(L"SP1", L"411/422 [N/P RD U 1:1] transient");

    scenarioTest_->ValidateNoFMMessagesOfType<MessageType::AddPrimaryReply>();
    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"411/422 [N/P RD U 1:1] Success");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(L"SP1", L"411/422 [N/P SB U 1:2] Success");
    scenarioTest_->ResetAll();

    // Set the error threshold to 1 to simulate the bug
    // Else this will simply retry
    scenarioTest_->GetFT(L"SP1").RetryableErrorStateObj.Test_SetThresholds(RetryableErrorStateName::ReplicaReopen, 100, 1, INT_MAX, INT_MAX);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"SP1", L"411/422 [N/P RD U 1:2]");
    scenarioTest_->ResetAll();

    scenarioTest_->DumpFT(L"SP1");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(L"SP1", L"411/422 [N/P RD U 1:2] GlobalLeaseLost A");
    scenarioTest_->ValidateNoFMMessagesOfType<MessageType::AddPrimaryReply>();

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/422 1:2 CMHa [N/N/P ID U N F 1:2]");
}

void Cases::ReadyReplicaShouldSendBackReply()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"SP1", L"000/411 [N/P IB U 1:1]");

    scenarioTest_->ValidateFMMessage<MessageType::AddPrimaryReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success");
}

void Cases::AddPrimaryIsDroppedIfNodeIsNotReady()
{
    auto & test = *scenarioTest_;

    test.DeactivateNode(1);

    test.ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"SP1", L"411/522 [N/P IB U 1:1]");

    test.ValidateFTIsNull(L"SP1");
    test.ValidateFMMessage<MessageType::AddPrimaryReply>();
}

void Cases::AddInstanceIsDroppedIfNodeIsNotReady()
{
    auto & test = *scenarioTest_;

    test.DeactivateNode(1);

    test.ProcessFMMessageAndDrain<MessageType::AddInstance>(L"SL1", L"000/000 [N/N IB U 1:1]");

    test.ValidateFTIsNull(L"SL1");
    test.ValidateFMMessage<MessageType::AddInstanceReply>();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_AddPrimarySuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_AddPrimarySuite/RAPReplicaOpenReply_ServiceTypeNotRegistered"_test = [] { Cases().RAPReplicaOpenReply_ServiceTypeNotRegistered(); };
    "StateMachine/TestStateMachine_AddPrimarySuite/RecreateOfReplicaOpenFailureShouldNotResultInReply"_test = [] { Cases().RecreateOfReplicaOpenFailureShouldNotResultInReply(); };
    "StateMachine/TestStateMachine_AddPrimarySuite/ReadyReplicaShouldSendBackReply"_test = [] { Cases().ReadyReplicaShouldSendBackReply(); };
    "StateMachine/TestStateMachine_AddPrimarySuite/AddPrimaryIsDroppedIfNodeIsNotReady"_test = [] { Cases().AddPrimaryIsDroppedIfNodeIsNotReady(); };
    "StateMachine/TestStateMachine_AddPrimarySuite/AddInstanceIsDroppedIfNodeIsNotReady"_test = [] { Cases().AddInstanceIsDroppedIfNodeIsNotReady(); };
};
}

}

#pragma endregion

#pragma region Remove Replica

class TestStateMachine_RemoveReplica
{
protected:
    TestStateMachine_RemoveReplica() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_RemoveReplica() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_RemoveReplica::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();
    return true;
}

bool TestStateMachine_RemoveReplica::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

namespace StateMachine
{

namespace TestStateMachine_RemoveReplicaSuite
{
struct Cases : TestStateMachine_RemoveReplica
{
    void RemoveReplicaSanityTest();
    void RemoveSendsReplyIfReplicaNotFound();
    void RemoveReplicaWithHigherReplicaIdUsesReplicaIdOnTheFTAndNotInTheMessage();
};

void Cases::RemoveReplicaSanityTest()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I IB U N F 2:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::RemoveReplica>(L"SP1", L"000/411 [N/I RD U 2:1]");
    scenarioTest_->ValidateRAPMessage<MessageType::ReplicatorRemoveIdleReplica>(L"SP1", L"000/411 [N/P RD U 1:1] [N/I DD U 2:1] -");

    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorRemoveIdleReplicaReply>(L"SP1", L"000/411 [N/P RD U 1:1] [N/I RD U 2:1] Success -");
    scenarioTest_->ValidateFMMessage<MessageType::RemoveReplicaReply>(L"SP1", L"000/411 [N/I RD U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
}

void Cases::RemoveSendsReplyIfReplicaNotFound()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::RemoveReplica>(L"SP1", L"000/411 [N/I RD U 2:1]");
    scenarioTest_->ValidateFMMessage<MessageType::RemoveReplicaReply>(L"SP1", L"000/411 [N/I RD U 2:1] Success");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
}

void Cases::RemoveReplicaWithHigherReplicaIdUsesReplicaIdOnTheFTAndNotInTheMessage()
{
    // Regression test for #1732371
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I IB U N F 2:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::RemoveReplica>(L"SP1", L"000/411 [N/I RD U 2:2]");
    scenarioTest_->ValidateRAPMessage<MessageType::ReplicatorRemoveIdleReplica>(L"SP1", L"000/411 [N/P RD U 1:1] [N/I DD U 2:1] -");

    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorRemoveIdleReplicaReply>(L"SP1", L"000/411 [N/P RD U 1:1] [N/I RD U 2:1] Success -");
    scenarioTest_->ValidateFMMessage<MessageType::RemoveReplicaReply>(L"SP1", L"000/411 [N/I RD U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_RemoveReplicaSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_RemoveReplicaSuite/RemoveReplicaSanityTest"_test = [] { Cases().RemoveReplicaSanityTest(); };
    "StateMachine/TestStateMachine_RemoveReplicaSuite/RemoveSendsReplyIfReplicaNotFound"_test = [] { Cases().RemoveSendsReplyIfReplicaNotFound(); };
    "StateMachine/TestStateMachine_RemoveReplicaSuite/RemoveReplicaWithHigherReplicaIdUsesReplicaIdOnTheFTAndNotInTheMessage"_test = [] { Cases().RemoveReplicaWithHigherReplicaIdUsesReplicaIdOnTheFTAndNotInTheMessage(); };
};
}

}

#pragma endregion

#pragma region Reopen

class TestStateMachine_Reopen
{
protected:
    TestStateMachine_Reopen() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_Reopen() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void ReopenNegativeTestHelper(std::wstring const & ft, std::wstring const & initial);

    void RestartNegativeTestHelper(std::wstring const & ft, std::wstring const & initial);

    void ReopenWaitsUntilNodeIsReadyTestHelper(std::wstring const & ftShortName, bool isFMNodeUpAckReceived, bool isFmmNodeUpAckReceived);

    ScenarioTest & GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_Reopen::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();
    return true;
}

bool TestStateMachine_Reopen::TestCleanup()
{
    holder_.reset();
    return true;
}

namespace StateMachine
{

namespace TestStateMachine_ReopenSuite
{
struct Cases : TestStateMachine_Reopen
{
    void ReopenNegativeTest();
    void RestartNegativeTest();
    void ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_NonFM();
    void ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_FM();
    void ReopenResetsLastMessageSendTimeForFT();
};


void Cases::ReopenNegativeTest()
{
    // Reopen on Up replicas is No-OP
    ReopenNegativeTestHelper(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    // reopen on sl/sv replicas is no op
    ReopenNegativeTestHelper(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    ReopenNegativeTestHelper(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
}


void Cases::RestartNegativeTest()
{
    // Restart on down replicas
    RestartNegativeTestHelper(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD D N F 1:1]");
}

void Cases::ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_NonFM()
{
    ReopenWaitsUntilNodeIsReadyTestHelper(L"FM", true, false);
}

void Cases::ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_FM()
{
    ReopenWaitsUntilNodeIsReadyTestHelper(L"SP1", false, true);
}

void Cases::ReopenResetsLastMessageSendTimeForFT()
{
    GetScenarioTest().SetFindServiceTypeRegistrationSuccess(L"SP1");

    // If the replica restarts the replica up is sent regardless of the last message send time
    GetScenarioTest().UTContext.Config.PerNodeMinimumIntervalBetweenMessageToFM = TimeSpan::Zero;
    GetScenarioTest().AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

    GetScenarioTest().ProcessAppHostClosedAndDrain(L"SP1");

    GetScenarioTest().ResetAll();
    GetScenarioTest().ProcessServiceTypeRegisteredAndDrain(L"SP1");

    GetScenarioTest().ValidateFT(L"SP1", L"O None 000/000/411 1:2 1 IMS [N/N/P SB U N F 1:2]");

    GetScenarioTest().ResetAll();
    GetScenarioTest().ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(L"SP1", L"000/411 [N/P SB U 1:2] Success -");

    GetScenarioTest().ValidateFMMessage<MessageType::ReplicaUp>(L"false false {SP1 000/000/411 [N/N/P SB U 1:2 -1 -1 (1.0:1.0:1)]} | ");

    GetScenarioTest().ResetAll();

    GetScenarioTest().ProcessAppHostClosedAndDrain(L"SP1");
    GetScenarioTest().ProcessServiceTypeRegisteredAndDrain(L"SP1");

    GetScenarioTest().ResetAll();
    GetScenarioTest().ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(L"SP1", L"000/411 [N/P SB U 1:3] Success -");
    GetScenarioTest().ValidateFMMessage<MessageType::ReplicaUp>(L"false false {SP1 000/000/411 [N/N/P SB U 1:3 -1 -1 (1.0:1.0:1)]} | ");
}
static const boost::ut::suite<"StateMachine/TestStateMachine_ReopenSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReopenSuite/ReopenNegativeTest"_test = [] { Cases().ReopenNegativeTest(); };
    "StateMachine/TestStateMachine_ReopenSuite/RestartNegativeTest"_test = [] { Cases().RestartNegativeTest(); };
    "StateMachine/TestStateMachine_ReopenSuite/ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_NonFM"_test = [] { Cases().ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_NonFM(); };
    "StateMachine/TestStateMachine_ReopenSuite/ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_FM"_test = [] { Cases().ReopenWaitsUntilNodeIsReadyBeforeSendingMessage_FM(); };
    "StateMachine/TestStateMachine_ReopenSuite/ReopenResetsLastMessageSendTimeForFT"_test = [] { Cases().ReopenResetsLastMessageSendTimeForFT(); };
};
}

}

void TestStateMachine_Reopen::ReopenNegativeTestHelper(std::wstring const & ftShortName, std::wstring const & initial)
{
    ScenarioTest & scenarioTest = holder_->Recreate();

    scenarioTest.AddFT(ftShortName, initial);

    scenarioTest.SetFindServiceTypeRegistrationSuccess(ftShortName);

    scenarioTest.ExecuteJobItemHandler<JobItemContextBase>(ftShortName, [](HandlerParameters & handlerParameters, JobItemContextBase &)
    {
        handlerParameters.RA.ReopenDownReplica(handlerParameters);
        return true;
    });

    scenarioTest.ValidateNoRAPMessages();
    scenarioTest.ValidateFT(ftShortName, initial);
}

void TestStateMachine_Reopen::RestartNegativeTestHelper(std::wstring const & ftShortName, std::wstring const & initial)
{
    ScenarioTest & scenarioTest = holder_->Recreate();

    scenarioTest.AddFT(ftShortName, initial);

    scenarioTest.SetFindServiceTypeRegistrationSuccess(ftShortName);

    scenarioTest.ExecuteJobItemHandler<JobItemContextBase>(ftShortName, [](HandlerParameters & handlerParameters, JobItemContextBase &)
    {
        handlerParameters.RA.CloseLocalReplica(handlerParameters, ReplicaCloseMode::Restart, ActivityDescription::Empty);
        return true;
    });
    
    scenarioTest.ValidateNoRAPMessages();
    scenarioTest.ValidateFT(ftShortName, initial);
}

void TestStateMachine_Reopen::ReopenWaitsUntilNodeIsReadyTestHelper(std::wstring const & ftShortName, bool isFMNodeUpAckReceived, bool isFmmNodeUpAckReceived)
{
    GetScenarioTest().SetNodeUpAckProcessed(isFMNodeUpAckReceived, isFmmNodeUpAckReceived);
    GetScenarioTest().SetFindServiceTypeRegistrationSuccess(ftShortName);
    GetScenarioTest().AddFT(ftShortName, L"O None 000/000/411 1:1 SM [N/N/P RD U N F 1:1]");

    GetScenarioTest().RequestWorkAndDrain(GetScenarioTest().StateItemHelpers.ReplicaOpenRetryHelper);

    GetScenarioTest().ValidateNoMessages();
}

#pragma endregion

#pragma region Fabric Upgrade

class TestStateMachine_FabricUpgrade
{
protected:
    TestStateMachine_FabricUpgrade() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_FabricUpgrade() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void FabricUpgradeWaitsForCloseOfReplicasTest(std::wstring const & ft);
    void FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting(bool value);
    void FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp(bool value);
    void UpgradeIsDroppedTestHelper(std::wstring const & upgradeMessage, std::wstring const & reply);
    template<MessageType::Enum TMsg>
    void MessageShouldBeDroppedIfRAIsNotReadyTestHelper(std::wstring const & message, bool isFM, bool isFmm)
    {
        scenarioTest_->SetNodeUpAckProcessed(isFM, isFmm);
        scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

        scenarioTest_->ProcessFMMessageAndDrain<TMsg>(message);
        expect(scenarioTest_->RA.UpgradeMessageProcessorObj.Test_UpgradeMap.empty()) << fatal;
    }

    void UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm);

    void CancelShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm);

    void SetupFTForEntityUpdateOnRollbackTest();
    void VerifyDeactivationInfoIsMarkedInvalid();
    void VerifyDeactivationInfoIsStillValid();
    void ProcessUpgradeMessageToVersionThatSupportsDeactivationInfo();
    void ProcessUpgradeMessageToVersionThatDoesNotSupportDeactivationInfo();
    void ProcessUpgradeMessage(std::wstring const & message);

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_FabricUpgrade::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();

    scenarioTest_->HostingHelper.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();

    return true;
}

bool TestStateMachine_FabricUpgrade::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

void TestStateMachine_FabricUpgrade::FabricUpgradeWaitsForCloseOfReplicasTest(std::wstring const & ft)
{
    scenarioTest_->UTContext.Hosting.ValidateFabricAsyncApi.SetCompleteSynchronouslyWithSuccess(true);

    scenarioTest_->AddFT(L"SP1", ft);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"6.0.0:cfg2:2 Rolling");

    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/411 [N/P RD U 1:1] Success");

    scenarioTest_->ResetAll();

    scenarioTest_->FireFabricUpgradeCloseCompletionCheckTimer(2);
    scenarioTest_->DrainJobQueues();

    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"6.0.0:cfg2:2");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 1:1 1 I [N/N/P SB D N F 1:1]");

    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);
}

void TestStateMachine_FabricUpgrade::FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp(bool value)
{
    scenarioTest_->UTContext.Hosting.ValidateFabricAsyncApi.SetCompleteSynchronouslyWithSuccess(value);

    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2 2.0.0:cfg2:2", false);

    scenarioTest_->StateItemHelpers.ReliabilityHelper.ValidateNodeUpToFM();
    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);

    bool shouldRestartReplicaValueToFabric = std::get<1>(scenarioTest_->StateItemHelpers.HostingHelper.HostingObj.UpgradeFabricAsyncApi.GetParametersAt(0));
    Verify::AreEqual(false, shouldRestartReplicaValueToFabric);
}

void TestStateMachine_FabricUpgrade::FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting(bool value)
{
    // regression test for #1405455
    scenarioTest_->UTContext.Hosting.ValidateFabricAsyncApi.SetCompleteSynchronouslyWithSuccess(value);

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg2:2 Rolling");
    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg2:2");
    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);

    bool shouldRestartReplicaValueToFabric = std::get<1>(scenarioTest_->StateItemHelpers.HostingHelper.HostingObj.UpgradeFabricAsyncApi.GetParametersAt(0));
    Verify::AreEqual(value, shouldRestartReplicaValueToFabric);
}

void TestStateMachine_FabricUpgrade::UpgradeIsDroppedTestHelper(std::wstring const & upgradeMessage, std::wstring const & reply)
{
    scenarioTest_->UTContext.Hosting.DownloadFabricAsyncApi.SetCompleteAsynchronously();

    scenarioTest_->UTContext.NodeConfig.NodeVersion = Reader::ReadHelper<FabricVersionInstance>(L"2.0.0:cfg1:2");
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(upgradeMessage);
    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(reply);
}


void TestStateMachine_FabricUpgrade::UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm)
{
    MessageShouldBeDroppedIfRAIsNotReadyTestHelper<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg2:2 Rolling", isFM, isFmm);
}

void TestStateMachine_FabricUpgrade::CancelShouldBeDroppedIfRAIsNotReadyTestHelper(bool isFM, bool isFmm)
{
    MessageShouldBeDroppedIfRAIsNotReadyTestHelper<MessageType::CancelFabricUpgradeRequest>(L"3.0.0:cfg3:3 Rolling", isFM, isFmm);
}

void TestStateMachine_FabricUpgrade::ProcessUpgradeMessageToVersionThatSupportsDeactivationInfo()
{
    ProcessUpgradeMessage(L"5.5.5:cfg1:2 Rolling");
}

void TestStateMachine_FabricUpgrade::ProcessUpgradeMessageToVersionThatDoesNotSupportDeactivationInfo()
{
    ProcessUpgradeMessage(L"1.0.0:cfg1:2 Rolling");
}

void TestStateMachine_FabricUpgrade::ProcessUpgradeMessage(std::wstring const & message)
{
    auto & test = *scenarioTest_;
    test.ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(message);
}

void TestStateMachine_FabricUpgrade::SetupFTForEntityUpdateOnRollbackTest()
{
    auto & test = *scenarioTest_;
    test.UTContext.NodeConfig.NodeVersion = Reader::ReadHelper<FabricVersionInstance>(L"4.1.0:cfg:1");
    test.AddFT(L"SP1", L"C None 000/000/411 1:1 -");
    test.UTContext.Hosting.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();
}

void TestStateMachine_FabricUpgrade::VerifyDeactivationInfoIsMarkedInvalid()
{
    auto & test = *scenarioTest_;
    auto & ft = test.GetFT(L"SP1");
    Verify::IsTrue(ft.DeactivationInfo.IsInvalid, wformatString("DeactivationInfo {0}", ft));
}

void TestStateMachine_FabricUpgrade::VerifyDeactivationInfoIsStillValid()
{
    auto & test = *scenarioTest_;
    auto & ft = test.GetFT(L"SP1");
    Verify::IsTrue(ft.DeactivationInfo.IsDropped, wformatString("DeactivationInfo {0}", ft));
}

namespace StateMachine
{

namespace TestStateMachine_FabricUpgradeSuite
{
struct Cases : TestStateMachine_FabricUpgrade
{
    void NormalFabricUpgradeTest();
    void FabricUpgradeWaitsForCloseOfReplicas();
    void FabricUpgradeWaitsForCloseOfReplicas_IC();
    void FabricUpgradeWaitsForCloseOfReplicas_IC2();
    void FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp1();
    void FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp2();
    void LowerInstanceIdUpgradeIsDropped();
    void EqualInstanceIdUpgradeIsDropped();
    void StalenessSanityChecks();
    void FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting1();
    void FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting2();
    void FabricUpgradeDoesNotWaitForDownReplicas();
    void RetryOfNodeUpUpgradeCausesUpgradeReplyToBeSent();
    void NodeUpAckWithZeroInstanceComparesCodeVersion();
    void NodeUpAckWithZeroInstanceFMRequestsUpgrade();
    void NodeUpWithMisMatchVersionInstance();
    void CancelFabricUpgradeSanityTest();
    void UpgradeShouldBeDroppedIfRAIsNotReady_Fmm();
    void UpgradeShouldBeDroppedIfRAIsNotReady_FM();
    void UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM();
    void CancelShouldBeDroppedIfRAIsNotReady_Fmm();
    void CancelShouldBeDroppedIfRAIsNotReady_FM();
    void CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM();
    void Upgrade_NodeUpAck_InformsFT();
    void Upgrade_UpgradeMessage_InformsFT();
    void Upgrade_UpgradeMessage_InformsFT_NegativeTest();
    void Upgrade_UpgradeMessage_DoesNotInformFT_IfHostingDoesNotRestartReplica();
    void Upgrade_TerminatesServiceHost();
};

void Cases::NormalFabricUpgradeTest()
{
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg2:2 Rolling");

    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg2:2");

    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);
}

void Cases::FabricUpgradeWaitsForCloseOfReplicas()
{
    FabricUpgradeWaitsForCloseOfReplicasTest(L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
}

void Cases::FabricUpgradeWaitsForCloseOfReplicas_IC()
{
    FabricUpgradeWaitsForCloseOfReplicasTest(L"O None 000/000/411 1:1 SM [N/N/P IC U N F 1:1]");
}

void Cases::FabricUpgradeWaitsForCloseOfReplicas_IC2()
{
    FabricUpgradeWaitsForCloseOfReplicasTest(L"O None 000/000/411 1:1 MS [N/N/P IC U N F 1:1]");
}

void Cases::FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp1()
{
    FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp(true);
}

void Cases::FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp2()
{
    FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp(false);
}

void Cases::LowerInstanceIdUpgradeIsDropped()
{
    UpgradeIsDroppedTestHelper(L"2.0.0:cfg1:1 Rolling", L"2.0.0:cfg1:1");
}

void Cases::EqualInstanceIdUpgradeIsDropped()
{
    UpgradeIsDroppedTestHelper(L"2.0.0:cfg1:2 Rolling", L"2.0.0:cfg1:2");
}

void Cases::StalenessSanityChecks()
{
    // set this to false
    // if there is a bug and the RA actually does an upgrade it will cause this test to get stuck
    // because there will be an async op created by the hosting stub which is never completed
    scenarioTest_->UTContext.Hosting.SetAllAsyncApisToCompleteAsynchronously();

    // another message - still stale
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg1:1 Rolling");
    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg1:1");

    // retry of this stale message
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg1:1 Rolling");
    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg1:1");

    scenarioTest_->ResetAll();

    // now message which causes an upgrade
    scenarioTest_->UTContext.Hosting.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg2:2 Rolling");
    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);
    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg2:2");
}

void Cases::FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting1()
{
    FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting(true);
}

void Cases::FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting2()
{
    FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting(false);
}

void Cases::FabricUpgradeDoesNotWaitForDownReplicas()
{
    scenarioTest_->UTContext.Hosting.ValidateFabricAsyncApi.SetCompleteSynchronouslyWithSuccess(true);

    // Replica is down
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg2:2 Rolling");

    scenarioTest_->DrainJobQueues();

    scenarioTest_->ValidateNoRAPMessages();

    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg2:2");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/411 {000:-1} 1:1 A [N/N/P SB D N F 1:1]");

    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);
}

void Cases::RetryOfNodeUpUpgradeCausesUpgradeReplyToBeSent()
{
    // Regression test: 1501082
    scenarioTest_->UTContext.Hosting.ValidateFabricAsyncApi.SetCompleteSynchronouslyWithSuccess(false);

    scenarioTest_->SetNodeUpAckFromFMProcessed(false);

    // FM requests upgrade at node up
    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2 2.0.0:cfg2:2", false);
    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);
    scenarioTest_->ValidateNodeUpAckReceived(true, false);
    scenarioTest_->ResetAll();

    // RA will have sent NodeUp with the correct version
    // FM sends NodeUpAck
    scenarioTest_->SetNodeUpAckFromFMProcessed(true);

    // FM sends Upgrade with same version -> Reply should be a NodeFabricUpgradeReply
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg2:2 Rolling");
    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg2:2");
}

void Cases::NodeUpAckWithZeroInstanceComparesCodeVersion()
{
    scenarioTest_->UTContext.Hosting.SetAllAsyncApisToCompleteAsynchronously();

    scenarioTest_->SetNodeUpAckFromFMProcessed(false);
    scenarioTest_->UTContext.NodeConfig.NodeVersion = Reader::ReadHelper<FabricVersionInstance>(L"1.0.0:cfg1:0");
    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2 1.0.0:cfg1:0", false);
    Verify::AreEqual(0, scenarioTest_->UTContext.Reliability.NodeUpToFMCount, L"NodeUp should not be retried and upgrade started");
}

void Cases::NodeUpAckWithZeroInstanceFMRequestsUpgrade()
{
    scenarioTest_->UTContext.Hosting.SetAllAsyncApisToCompleteAsynchronously();

    scenarioTest_->SetNodeUpAckFromFMProcessed(false);
    scenarioTest_->UTContext.NodeConfig.NodeVersion = Reader::ReadHelper<FabricVersionInstance>(L"1.0.1:cfg1:0");
    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2 1.0.0:cfg1:0", false);
    Verify::IsTrue(scenarioTest_->HostingHelper.HostingObj.DownloadFabricAsyncApi.Current != nullptr, L"Current is not null");

    scenarioTest_->HostingHelper.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();
    scenarioTest_->HostingHelper.HostingObj.DownloadFabricAsyncApi.FinishOperationWithSuccess(nullptr);
}

void Cases::NodeUpWithMisMatchVersionInstance()
{
    // NodeConfig->NodeVersion = 1.0.1:cfg1:0
    // NodeUpAck comes with version 1.0.1:cfg1:1, this triggers upgrade
    // Upgrade completes
    // FabricDeployer changes NodeConfig->NodeVersion to 1.0.1:cfg1:1
    // NodeConfig-NodeVersion changes to 1.0.1:cfg1:0 // Eg: Topology changes invoke FabricDeployer which resets this value
    // NodeUpAck comes with 1.0.1:cfg1:1. Since this doesn't match NodeConfig->NodeVersion (1.0.1:cfg1:0), this triggers upgrade
    // There is upgrade for version 1.0.1:cfg1:1, NodeUp is sent.
    // ProcessTerminationService.ExitProcess called as we have mismatch between NodeConfig->NodeVersion and UpgradeSpecification.InstanceId

    scenarioTest_->UTContext.Hosting.SetAllAsyncApisToCompleteAsynchronously();
    scenarioTest_->SetNodeUpAckFromFMProcessed(false);
    
    scenarioTest_->UTContext.NodeConfig.NodeVersion = Reader::ReadHelper<FabricVersionInstance>(L"1.0.1:cfg1:0");
    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2 1.0.1:cfg1:1", false);
    
    // manually set NodeConfig->NodeVersion to 1.0.1:cfg1:1 since test doesn't call fabricDeployer
    scenarioTest_->UTContext.NodeConfig.NodeVersion = Reader::ReadHelper<FabricVersionInstance>(L"1.0.1:cfg1:1");

    Verify::IsTrue(scenarioTest_->HostingHelper.HostingObj.DownloadFabricAsyncApi.Current != nullptr, L"Current is not null");
    scenarioTest_->HostingHelper.SetAllAsyncApisToCompleteSynchronouslyWithSuccess();
    scenarioTest_->HostingHelper.HostingObj.DownloadFabricAsyncApi.FinishOperationWithSuccess(nullptr);

    scenarioTest_->UTContext.NodeConfig.NodeVersion = Reader::ReadHelper<FabricVersionInstance>(L"1.0.1:cfg1:0");

    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2 1.0.1:cfg1:1", false);

    scenarioTest_->UTContext.ProcessTerminationServiceStubObj.Calls.VerifyCallCount(1);
}

void Cases::CancelFabricUpgradeSanityTest()
{
    // Sanity to set instance id 3 as too high
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::CancelFabricUpgradeRequest>(L"2.0.0:cfg2:3 Rolling");
    scenarioTest_->ValidateFMMessage<MessageType::CancelFabricUpgradeReply>(L"2.0.0:cfg2:3");

    scenarioTest_->ResetAll();

    // instance id 2 is dropped
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg1:2 Rolling");
    scenarioTest_->ValidateNoMessages();
}

void Cases::UpgradeShouldBeDroppedIfRAIsNotReady_Fmm()
{
    UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(true, false);
}

void Cases::UpgradeShouldBeDroppedIfRAIsNotReady_FM()
{
    UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(false, true);
}

void Cases::UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM()
{
    UpgradeShouldBeDroppedIfRAIsNotReadyTestHelper(false, false);
}

void Cases::CancelShouldBeDroppedIfRAIsNotReady_Fmm()
{
    CancelShouldBeDroppedIfRAIsNotReadyTestHelper(true, false);
}

void Cases::CancelShouldBeDroppedIfRAIsNotReady_FM()
{
    CancelShouldBeDroppedIfRAIsNotReadyTestHelper(false, true);
}

void Cases::CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM()
{
    CancelShouldBeDroppedIfRAIsNotReadyTestHelper(false, false);
}

void Cases::Upgrade_NodeUpAck_InformsFT()
{
    SetupFTForEntityUpdateOnRollbackTest();

    scenarioTest_->SetNodeUpAckFromFMProcessed(false);

    scenarioTest_->ProcessNodeUpAckAndDrain(L"true 2 2.0.0:cfg2:2", false);

    VerifyDeactivationInfoIsMarkedInvalid();
}

void Cases::Upgrade_UpgradeMessage_InformsFT()
{
    SetupFTForEntityUpdateOnRollbackTest();

    ProcessUpgradeMessageToVersionThatDoesNotSupportDeactivationInfo();

    VerifyDeactivationInfoIsMarkedInvalid();
}

void Cases::Upgrade_UpgradeMessage_InformsFT_NegativeTest()
{
    SetupFTForEntityUpdateOnRollbackTest();

    ProcessUpgradeMessageToVersionThatSupportsDeactivationInfo();

    VerifyDeactivationInfoIsStillValid();
}

void Cases::Upgrade_UpgradeMessage_DoesNotInformFT_IfHostingDoesNotRestartReplica()
{
    auto & test = *scenarioTest_;

    SetupFTForEntityUpdateOnRollbackTest();
    test.HostingHelper.HostingObj.ValidateFabricAsyncApi.SetCompleteSynchronouslyWithSuccess(false);

    ProcessUpgradeMessageToVersionThatDoesNotSupportDeactivationInfo();

    VerifyDeactivationInfoIsStillValid();
}

void Cases::Upgrade_TerminatesServiceHost()
{
    scenarioTest_->UTContext.Hosting.ValidateFabricAsyncApi.SetCompleteSynchronouslyWithSuccess(true);
    scenarioTest_->UTContext.Config.FabricUpgradeMaxReplicaCloseDuration = TimeSpan::FromSeconds(0);

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    scenarioTest_->AddFT(L"SP2", L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::NodeFabricUpgradeRequest>(L"2.0.0:cfg2:2 Rolling");

    scenarioTest_->FireFabricUpgradeCloseCompletionCheckTimer(2);
    scenarioTest_->DrainJobQueues();

    scenarioTest_->ValidateTerminateCall({ L"SP1", L"SP2" });

    scenarioTest_->ProcessAppHostClosedAndDrain(L"SP1");
    scenarioTest_->ProcessAppHostClosedAndDrain(L"SP2");
    scenarioTest_->FireFabricUpgradeCloseCompletionCheckTimer(2);
    scenarioTest_->DrainJobQueues();

    scenarioTest_->ValidateFMMessage<MessageType::NodeFabricUpgradeReply>(L"2.0.0:cfg2:2");

    scenarioTest_->ValidateFabricUpgradeIsCompleted(2);
}

static const boost::ut::suite<"StateMachine/TestStateMachine_FabricUpgradeSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_FabricUpgradeSuite/NormalFabricUpgradeTest"_test = [] { Cases().NormalFabricUpgradeTest(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradeWaitsForCloseOfReplicas"_test = [] { Cases().FabricUpgradeWaitsForCloseOfReplicas(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradeWaitsForCloseOfReplicas_IC"_test = [] { Cases().FabricUpgradeWaitsForCloseOfReplicas_IC(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradeWaitsForCloseOfReplicas_IC2"_test = [] { Cases().FabricUpgradeWaitsForCloseOfReplicas_IC2(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp1"_test = [] { Cases().FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp1(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp2"_test = [] { Cases().FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHostingAtNodeUp2(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/LowerInstanceIdUpgradeIsDropped"_test = [] { Cases().LowerInstanceIdUpgradeIsDropped(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/EqualInstanceIdUpgradeIsDropped"_test = [] { Cases().EqualInstanceIdUpgradeIsDropped(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/StalenessSanityChecks"_test = [] { Cases().StalenessSanityChecks(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting1"_test = [] { Cases().FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting1(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting2"_test = [] { Cases().FabricUpgradePassesInCorrectValueOfShouldRestartReplicaToHosting2(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/FabricUpgradeDoesNotWaitForDownReplicas"_test = [] { Cases().FabricUpgradeDoesNotWaitForDownReplicas(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/RetryOfNodeUpUpgradeCausesUpgradeReplyToBeSent"_test = [] { Cases().RetryOfNodeUpUpgradeCausesUpgradeReplyToBeSent(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/NodeUpAckWithZeroInstanceComparesCodeVersion"_test = [] { Cases().NodeUpAckWithZeroInstanceComparesCodeVersion(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/NodeUpAckWithZeroInstanceFMRequestsUpgrade"_test = [] { Cases().NodeUpAckWithZeroInstanceFMRequestsUpgrade(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/NodeUpWithMisMatchVersionInstance"_test = [] { Cases().NodeUpWithMisMatchVersionInstance(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/CancelFabricUpgradeSanityTest"_test = [] { Cases().CancelFabricUpgradeSanityTest(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/UpgradeShouldBeDroppedIfRAIsNotReady_Fmm"_test = [] { Cases().UpgradeShouldBeDroppedIfRAIsNotReady_Fmm(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/UpgradeShouldBeDroppedIfRAIsNotReady_FM"_test = [] { Cases().UpgradeShouldBeDroppedIfRAIsNotReady_FM(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM"_test = [] { Cases().UpgradeShouldBeDroppedIfRAIsNotReady_FmmAndFM(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/CancelShouldBeDroppedIfRAIsNotReady_Fmm"_test = [] { Cases().CancelShouldBeDroppedIfRAIsNotReady_Fmm(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/CancelShouldBeDroppedIfRAIsNotReady_FM"_test = [] { Cases().CancelShouldBeDroppedIfRAIsNotReady_FM(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM"_test = [] { Cases().CancelShouldBeDroppedIfRAIsNotReady_FmmAndFM(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/Upgrade_NodeUpAck_InformsFT"_test = [] { Cases().Upgrade_NodeUpAck_InformsFT(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/Upgrade_UpgradeMessage_InformsFT"_test = [] { Cases().Upgrade_UpgradeMessage_InformsFT(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/Upgrade_UpgradeMessage_InformsFT_NegativeTest"_test = [] { Cases().Upgrade_UpgradeMessage_InformsFT_NegativeTest(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/Upgrade_UpgradeMessage_DoesNotInformFT_IfHostingDoesNotRestartReplica"_test = [] { Cases().Upgrade_UpgradeMessage_DoesNotInformFT_IfHostingDoesNotRestartReplica(); };
    "StateMachine/TestStateMachine_FabricUpgradeSuite/Upgrade_TerminatesServiceHost"_test = [] { Cases().Upgrade_TerminatesServiceHost(); };
};
}

}

#pragma endregion

#pragma region Build Idle

class TestStateMachine_BuildIdle
{
protected:
    TestStateMachine_BuildIdle() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_BuildIdle() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_BuildIdle::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();
    return true;
}

bool TestStateMachine_BuildIdle::TestCleanup()
{
    return scenarioTest_->Cleanup();
}
namespace StateMachine
{

namespace TestStateMachine_BuildIdleSuite
{
struct Cases : TestStateMachine_BuildIdle
{
    void DuplicateBuildIdleReplyAfterReplicatorHasChangedRoleCausesReplicaOnRAToGoFromIBToSB();
    void BuildIdleReplyIsConsideredForSamePrimaryEpochButDifferentFailoverEpoch();
};

void Cases::DuplicateBuildIdleReplyAfterReplicatorHasChangedRoleCausesReplicaOnRAToGoFromIBToSB()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 411/000/422 1:1 CM [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S SB U N F 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorBuildIdleReplicaReply>(L"SP1", L"411/422 [P/S RD U 1:1] [S/I IB U 3:1] RAProxyDemoteCompleted -");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 411/000/422 1:1 CM [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1] [S/N/S SB U N F 3:1]");
}

void Cases::BuildIdleReplyIsConsideredForSamePrimaryEpochButDifferentFailoverEpoch()
{
    /*
    Build started in epoch e1
    Another replica got built and I/S happened and epoch moved to e2
    Build completes and RAP sends reply in e1
    This reply should be processed
    */
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/I IB U N F 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorBuildIdleReplicaReply>(L"SP1", L"000/411 [N/P RD U 1:1] [N/I RD U 3:1] Success -");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/I RD U N F 3:1]");
    scenarioTest_->ValidateFMMessage<MessageType::AddReplicaReply>();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_BuildIdleSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_BuildIdleSuite/DuplicateBuildIdleReplyAfterReplicatorHasChangedRoleCausesReplicaOnRAToGoFromIBToSB"_test = [] { Cases().DuplicateBuildIdleReplyAfterReplicatorHasChangedRoleCausesReplicaOnRAToGoFromIBToSB(); };
    "StateMachine/TestStateMachine_BuildIdleSuite/BuildIdleReplyIsConsideredForSamePrimaryEpochButDifferentFailoverEpoch"_test = [] { Cases().BuildIdleReplyIsConsideredForSamePrimaryEpochButDifferentFailoverEpoch(); };
};
}

}

#pragma endregion

#pragma region BuildSecondary

class TestStateMachine_BuildSecondary
{
protected:
    TestStateMachine_BuildSecondary() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_BuildSecondary() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void SetupBuildSecondaryToBeActivatedTestFromNone(
        std::wstring const & incomingReplica,
        std::wstring const & expected);

    void SetupBuildSecondaryToBeActivatedTestFromReconfigStage(
        std::wstring const & reconfigStage,
        std::wstring const & incomingReplica,
        std::wstring const & expected);

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_BuildSecondary::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();

    return true;
}

bool TestStateMachine_BuildSecondary::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

namespace StateMachine
{

namespace TestStateMachine_BuildSecondarySuite
{
struct Cases : TestStateMachine_BuildSecondary
{
    void BuildSecondary_ChangeRoleIdleToSecondary();
    void BuildSecondary_CreateReplicaSecondaryLocalReplicaIdle();
    void BuildSecondary_StaleActivateMessage();
    void BuildSecondary_NewerPCEpochActivateMessage();
    void BuildSecondary_DuplicateCreateReplicaReply();
    void BuildSecondary_SecondaryDownDuringBuild();
    void BuildSecondary_SecondaryDroppedDuringBuild();
    void BuildSecondary_SecondaryRestartAndStandByDuringBuild();
    void BuildSecondary_SecondaryRestartAndInBuildDuringBuild();
    void BuildSecondary_SecondaryRestartAndDroppedDuringBuild();
    void BuildSecondary_TransitionToBuildDuringDeactivatePhase();
    void BuildSecondary_TransitionToBuildDuringActivatePhase();
    void BuildSecondary_EndToEnd();
    void BuildSecondary_ToBeActivated_DoReconfiguration_IBSameInstance();
    void BuildSecondary_ToBeActivated_DoReconfiguration_Down();
    void BuildSecondary_ToBeActivated_DoReconfiguration_RestartSB();
    void BuildSecondary_ToBeActivated_DoReconfiguration_RestartIB();
    void BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBSameInstance();
    void BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBNewInstance();
    void BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBDown();
};

void Cases::BuildSecondary_ChangeRoleIdleToSecondary()
{
    // If a retryable error is returned from RAP during replica open, then RA should retry the message
    // and not send the reply back to FM (which would mark the replica as dropped), defect#:1201758

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/S SB U N 0 1:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"411/411 [S/S IB U 1:1]");

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/411 1:1 CMS (sender:2) [S/N/I IC U N 0 1:1]");

    // This is the important validation to ensure no messages to FM are generated
    scenarioTest_->ValidateNoFMMessages();

    scenarioTest_->ResetAll();

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(L"SP1", L"411/411 [S/I IB U 1:1] Success -");
    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/411 1:1 CM [S/N/I IB U N 0 1:1]");
}

void Cases::BuildSecondary_CreateReplicaSecondaryLocalReplicaIdle()
{
    // Regression test: 1445159
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/412 2:1 CM [N/N/I SB U N 0 2:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(1, L"SP1", L"411/412 [S/S IB U 2:1]");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/412 2:1 CMS (sender:1) [N/N/I IC U N 0 2:1]");
}

void Cases::BuildSecondary_StaleActivateMessage()
{
    // Regression Test: 1456393
    scenarioTest_->AddFT(L"SP1", L"O None 412/000/412 2:1 CM [S/N/I IB U N F 2:1] [P/N/P RD U N F 1:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::Activate>(1, L"SP1", L"411/412 [P/P RD U 1:1] [I/S SB U 2:1]");

    scenarioTest_->ValidateNoMessages();

    scenarioTest_->ValidateFT(L"SP1", L"O None 412/000/412 2:1 CM [S/N/I IB U N F 2:1] [P/N/P RD U N F 1:1]");
}

void Cases::BuildSecondary_NewerPCEpochActivateMessage()
{
    // Regression Test: 1481480
    scenarioTest_->AddFT(L"SP1", L"O None 411/423/423 2:1 CM [S/S/I IB U N F 2:1] [S/S/S RD U N F 3:1] [P/I/I RD D N F 1:1] [S/S/S RD U N F 4:1] [S/P/P RD U N F 5:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::Activate>(1, L"SP1", L"422/423 [P/P RD U 5:1] [S/S RD U 3:1] [S/S RD U 4:1] [S/I RD D 1:1] [S/S SB U 2:1]");

    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/423 2:1 CM [N/N/S SB U N F 2:1] [N/N/P RD U N F 5:1] [N/N/S RD U N F 3:1] [N/N/S RD U N F 4:1]");
}

void Cases::BuildSecondary_DuplicateCreateReplicaReply()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase4_Activate 412/412/412 1:1 CM [P/P/P RD U N F 1:1] [S/I/I RD U N F 2:1] [S/S/S RD U N F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplicaReply>(2, L"SP1", L"000/412 [N/I IB U 2:1] Success");

    scenarioTest_->ValidateNoMessages();
}

// Regression tests for 1224588

void Cases::BuildSecondary_SecondaryDownDuringBuild()
{
    // Replica down during build

    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB U N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S IB D 2:1] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB D N R 2:1] [I/N/S RD U N F 3:1]");
}

void Cases::BuildSecondary_SecondaryDroppedDuringBuild()
{
    // Replica dropped during build

    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB U N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S DD D 2:1] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB D N R 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorRemoveIdleReplicaReply>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S IB D 2:1] Success -");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB D N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S DD D 2:1] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S DD D N F 2:1] [I/N/S RD U N F 3:1]");
}

void Cases::BuildSecondary_SecondaryRestartAndStandByDuringBuild()
{
    // Replica in StandBy (new instance) during build of previous instance

    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB U N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S SB U 2:2] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB D N R 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorRemoveIdleReplicaReply>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S IB D 2:1] Success -");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB D N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S SB U 2:2] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CMNB [P/N/P RD U N F 1:1] [S/N/S SB U N F 2:2] [I/N/S RD U N F 3:1]");
}

void Cases::BuildSecondary_SecondaryRestartAndInBuildDuringBuild()
{
    // Replica in InBuild (new instance) during build of previous instance

    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB U N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S IB U 2:2] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB D N R 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorRemoveIdleReplicaReply>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S IB D 2:1] Success -");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB D N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S IB U 2:2] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CMNB [P/N/P RD U N F 1:1] [S/N/S IC U N F 2:2] [I/N/S RD U N F 3:1]");
}

void Cases::BuildSecondary_SecondaryRestartAndDroppedDuringBuild()
{
    // Replica dropped (new instance) during build of previous instance

    scenarioTest_->AddFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB U N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S DD D 2:2] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB D N R 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorRemoveIdleReplicaReply>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S IB D 2:1] Success -");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB D N F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"412/414 [P/P RD U 1:1] [S/S DD D 2:2] [I/S RD U 3:1]");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 412/000/414 1:1 CMNB [P/N/P RD U N F 1:1] [S/N/S DD D N F 2:2] [I/N/S RD U N F 3:1]");
}

// Regression tests for 1611441

void Cases::BuildSecondary_TransitionToBuildDuringDeactivatePhase()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase3_Deactivate 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IC U RA F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::DeactivateReply>(2, L"SP1", L"412/414 [N/S SB U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase3_Deactivate 412/000/414 1:1 CMJ [P/N/P RD U N F 1:1] [S/N/S IC U RA F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplicaReply>(2, L"SP1", L"412/414 [S/I IB U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase3_Deactivate 412/000/414 1:1 CMJ [P/N/P RD U N F 1:1] [S/N/S IB U RA F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::DeactivateReply>(2, L"SP1", L"412/414 [N/S SB U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase3_Deactivate 412/000/414 1:1 CMJ [P/N/P RD U N F 1:1] [S/N/S IB U RA F 2:1] [I/N/S RD U N F 3:1]");
}

void Cases::BuildSecondary_TransitionToBuildDuringActivatePhase()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase4_Activate 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IC U RA F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::ActivateReply>(2, L"SP1", L"412/414 [N/S SB U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase4_Activate 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IC U RA F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplicaReply>(2, L"SP1", L"412/414 [S/I IB U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase4_Activate 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB U RA F 2:1] [I/N/S RD U N F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::ActivateReply>(2, L"SP1", L"412/414 [N/S SB U 2:1] Success");
    scenarioTest_->ValidateFT(L"SP1", L"O Phase4_Activate 412/000/414 1:1 CM [P/N/P RD U N F 1:1] [S/N/S IB U RA F 2:1] [I/N/S RD U N F 3:1]");
}

void Cases::BuildSecondary_EndToEnd()
{
    scenarioTest_->AddFT(L"SP1", L"O None 000/000/755 {522:3} 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD D N F 2:1]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::AddReplica>(L"SP1", L"000/755 [N/S IB U 2:2]");
    scenarioTest_->ValidateRAMessage<MessageType::CreateReplica>(2, L"SP1", L"000/755 {522:3} [N/S IB U 2:2]");

    scenarioTest_->ResetAll();
    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplicaReply>(2, L"SP1", L"411/755 [S/I IB U 2:2] Success");
    scenarioTest_->ValidateRAPMessage<MessageType::ReplicatorBuildIdleReplica>(L"SP1", L"000/755 [N/P RD U 1:1] [N/I IB U 2:2] -");

    scenarioTest_->ResetAll();
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorBuildIdleReplicaReply>(L"SP1", L"000/755 [N/P RD U 1:1] [S/I RD U 2:2] Success -");
    scenarioTest_->ValidateRAMessage<MessageType::Activate>(2, L"SP1", L"000/755 {522:3} [N/P RD U 1:1] [N/S RD U 2:2]");

    scenarioTest_->ResetAll();
    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::ActivateReply>(2, L"SP1", L"000/755 [N/S RD U 2:2] Success");
    scenarioTest_->ValidateFMMessage<MessageType::AddReplicaReply>(L"SP1", L"000/755 [N/S RD U 2:2] Success");
    scenarioTest_->ValidateRAPMessage<MessageType::UpdateConfiguration>(L"SP1", L"000/755 [N/P RD U 1:1] [N/P RD U 1:1] [N/S RD U 2:2]");
    scenarioTest_->ValidateFT(L"SP1", L"O None 000/000/755 {522:3} 1:1 CMB [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:2]");
}


void Cases::BuildSecondary_ToBeActivated_DoReconfiguration_IBSameInstance()
{
    SetupBuildSecondaryToBeActivatedTestFromNone(
        L"[S/S IB U 2:1]",
        L"O Phase2_Catchup 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB U N T 2:1]");
}

void Cases::BuildSecondary_ToBeActivated_DoReconfiguration_Down()
{
    SetupBuildSecondaryToBeActivatedTestFromNone(
        L"[S/I RD D 2:1]",
        L"O Phase2_Catchup 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/I IB D N R 2:1]");
}

void Cases::BuildSecondary_ToBeActivated_DoReconfiguration_RestartSB()
{
    SetupBuildSecondaryToBeActivatedTestFromNone(
        L"[S/S SB U 2:2]",
        L"O Phase2_Catchup 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB D N R 2:1]");
}

void Cases::BuildSecondary_ToBeActivated_DoReconfiguration_RestartIB()
{
    SetupBuildSecondaryToBeActivatedTestFromNone(
        L"[S/S IB U 2:2]",
        L"O Phase2_Catchup 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB D N R 2:1]");
}

void Cases::BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBSameInstance()
{
    SetupBuildSecondaryToBeActivatedTestFromReconfigStage(
        L"O Phase3_Deactivate 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB U RA D 2:1] [S/N/S RD U RA F 3:1]",
        L"[S/S IB U 2:1]",
        L"O Phase3_Deactivate 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB U RA D 2:1] [S/N/S RD U RA F 3:1]");
}

void Cases::BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBNewInstance()
{
    SetupBuildSecondaryToBeActivatedTestFromReconfigStage(
        L"O Phase3_Deactivate 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB U RA D 2:1] [S/N/S RD U RA F 3:1]",
        L"[S/S IB U 2:2]",
        L"O Phase3_Deactivate 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB D RA R 2:1] [S/N/S RD U RA F 3:1]");
}

void Cases::BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBDown()
{
    SetupBuildSecondaryToBeActivatedTestFromReconfigStage(
        L"O Phase3_Deactivate 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB U RA D 2:1] [S/N/S RD U RA F 3:1]",
        L"[S/S IB D 2:1]",
        L"O Phase3_Deactivate 411/000/412 {411:0} 1:1 CMN [P/N/P RD U N F 1:1] [S/N/S IB D RA R 2:1] [S/N/S RD U RA F 3:1]");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_BuildSecondarySuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ChangeRoleIdleToSecondary"_test = [] { Cases().BuildSecondary_ChangeRoleIdleToSecondary(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_CreateReplicaSecondaryLocalReplicaIdle"_test = [] { Cases().BuildSecondary_CreateReplicaSecondaryLocalReplicaIdle(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_StaleActivateMessage"_test = [] { Cases().BuildSecondary_StaleActivateMessage(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_NewerPCEpochActivateMessage"_test = [] { Cases().BuildSecondary_NewerPCEpochActivateMessage(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_DuplicateCreateReplicaReply"_test = [] { Cases().BuildSecondary_DuplicateCreateReplicaReply(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_SecondaryDownDuringBuild"_test = [] { Cases().BuildSecondary_SecondaryDownDuringBuild(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_SecondaryDroppedDuringBuild"_test = [] { Cases().BuildSecondary_SecondaryDroppedDuringBuild(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_SecondaryRestartAndStandByDuringBuild"_test = [] { Cases().BuildSecondary_SecondaryRestartAndStandByDuringBuild(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_SecondaryRestartAndInBuildDuringBuild"_test = [] { Cases().BuildSecondary_SecondaryRestartAndInBuildDuringBuild(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_SecondaryRestartAndDroppedDuringBuild"_test = [] { Cases().BuildSecondary_SecondaryRestartAndDroppedDuringBuild(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_TransitionToBuildDuringDeactivatePhase"_test = [] { Cases().BuildSecondary_TransitionToBuildDuringDeactivatePhase(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_TransitionToBuildDuringActivatePhase"_test = [] { Cases().BuildSecondary_TransitionToBuildDuringActivatePhase(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_EndToEnd"_test = [] { Cases().BuildSecondary_EndToEnd(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ToBeActivated_DoReconfiguration_IBSameInstance"_test = [] { Cases().BuildSecondary_ToBeActivated_DoReconfiguration_IBSameInstance(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ToBeActivated_DoReconfiguration_Down"_test = [] { Cases().BuildSecondary_ToBeActivated_DoReconfiguration_Down(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ToBeActivated_DoReconfiguration_RestartSB"_test = [] { Cases().BuildSecondary_ToBeActivated_DoReconfiguration_RestartSB(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ToBeActivated_DoReconfiguration_RestartIB"_test = [] { Cases().BuildSecondary_ToBeActivated_DoReconfiguration_RestartIB(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBSameInstance"_test = [] { Cases().BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBSameInstance(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBNewInstance"_test = [] { Cases().BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBNewInstance(); };
    "StateMachine/TestStateMachine_BuildSecondarySuite/BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBDown"_test = [] { Cases().BuildSecondary_ToBeDeactivated_Phase3_DoReconfiguration_IBDown(); };
};
}

}

void TestStateMachine_BuildSecondary::SetupBuildSecondaryToBeActivatedTestFromNone(std::wstring const & incomingReplica, std::wstring const & expected)
{
    SetupBuildSecondaryToBeActivatedTestFromReconfigStage(
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S IB U RA A 2:1]",
        incomingReplica,
        expected);
}

void TestStateMachine_BuildSecondary::SetupBuildSecondaryToBeActivatedTestFromReconfigStage(
    std::wstring const & initial,
    std::wstring const & incomingReplica,
    std::wstring const & expected)
{
    scenarioTest_->AddFT(L"SP1", initial);

    std::wstring msg = wformatString("411/412 [P/P RD U 1:1] {0}", incomingReplica);
    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", msg);

    scenarioTest_->DumpFT(L"SP1");
    scenarioTest_->ValidateFT(L"SP1", expected);
}


#pragma endregion

#pragma region Endpoints

class TestStateMachine_Endpoints
{
protected:
    TestStateMachine_Endpoints() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_Endpoints() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_Endpoints::TestSetup()
{
    scenarioTest_ = ScenarioTest::Create();

    return true;
}

bool TestStateMachine_Endpoints::TestCleanup()
{
    return scenarioTest_->Cleanup();
}

namespace StateMachine
{

namespace TestStateMachine_EndpointsSuite
{
struct Cases : TestStateMachine_Endpoints
{
    void Endpoints_DoReconfiguration();
};

void Cases::Endpoints_DoReconfiguration()
{
    // defect#:1579052

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N 0 1:1 s:s1 r:e1][N/N/S RD U N 0 2:1 s:s2 r:e2][N/N/I RD U N 0 3:1 s:s3 r:e3]");

    scenarioTest_->ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/412 [P/P RD U 1:1][S/S IB U 2:1][I/S RD U 3:1");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 411/000/412 1:1 CMN [P/N/P RD U N 0 1:1 s:s1 r:e1][S/N/S RD U N 0 2:1 s:s2 r:e2][I/N/S RD U N 0 3:1 s:s3 r:e3]");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_EndpointsSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_EndpointsSuite/Endpoints_DoReconfiguration"_test = [] { Cases().Endpoints_DoReconfiguration(); };
};
}

}

#pragma endregion

#pragma region CreateReplica

class TestStateMachine_CreateReplica
{
protected:
    TestStateMachine_CreateReplica() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_CreateReplica() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void ValidateReplicaRecreateDueToEpochChangeInner(
        std::wstring const & log,
        std::wstring const & ftShortName,
        std::wstring const & initialFT,
        std::wstring const & message,
        std::wstring const & expectedFT);

    void ValidateReplicaRecreateDueToEpochChange(
        std::wstring const & log,
        std::wstring const & ftShortName,
        std::wstring const & initialFT,
        std::wstring const & message,
        std::wstring const & expectedFT);

    template<MessageType::Enum T>
    void ReplicaCreateTestHelper(std::wstring const & ft, std::wstring const & message, std::wstring const & expected)
    {
        ScenarioTest & scenarioTest = holder_->Recreate();

        scenarioTest.SetFindServiceTypeRegistrationState(ft, FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpenAndReopen);

        scenarioTest.ProcessFMMessageAndDrain<T>(ft, message);

        scenarioTest.ValidateFT(ft, expected);
    }

    void CreateReplicaTestHelper(std::wstring const & initial, std::wstring const & msg, std::wstring const & expected);

    ScenarioTest& GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_CreateReplica::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();
    return true;
}

bool TestStateMachine_CreateReplica::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_CreateReplica::ValidateReplicaRecreateDueToEpochChangeInner(
    std::wstring const & log,
    std::wstring const & ftShortName,
    std::wstring const & initialFT,
    std::wstring const & message,
    std::wstring const & expectedFT)
{
    ScenarioTest & scenarioTest = holder_->Recreate();
    scenarioTest.LogStep(wformatString("{0} {1}", log, ftShortName));
    scenarioTest.AddFT(ftShortName, initialFT);

    scenarioTest.ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, ftShortName, message);

    scenarioTest.ValidateNoFMMessages();
    scenarioTest.ValidateFT(ftShortName, expectedFT);
}

void TestStateMachine_CreateReplica::ValidateReplicaRecreateDueToEpochChange(
    std::wstring const & log,
    std::wstring const & initialFT,
    std::wstring const & message,
    std::wstring const & expectedFTSP,
    std::wstring const & expectedFTSV)
{
    ValidateReplicaRecreateDueToEpochChangeInner(
        log,
        L"SP1",
        initialFT,
        message,
        expectedFTSP);

    ValidateReplicaRecreateDueToEpochChangeInner(
        log,
        L"SV1",
        initialFT,
        message,
        expectedFTSV);
}

void TestStateMachine_CreateReplica::CreateReplicaTestHelper(std::wstring const & initial, std::wstring const & msg, std::wstring const & expected)
{
    auto & test = holder_->Recreate();
    auto shortName = L"SP1";

    test.AddFT(shortName, initial);

    test.ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, shortName, msg);

    test.ValidateFT(shortName, expected);
}

namespace StateMachine
{

namespace TestStateMachine_CreateReplicaSuite
{
struct Cases : TestStateMachine_CreateReplica
{
    void ReplicaRecreateDueToEpochChange();
    void PersistedReplicaRestartInDataLoss();
    void ReplicaCreateTest();
    void OpenReplicaReturnsReplyImmediately();
    void NewSecondaryInBuildReplica_DoesNotSetDeactivationEpoch();
    void NewIdleInBuildReplica_SetsDeactivationEpoch();
    void RebuildIdleReplica_SetsDeactivationEpoch();
    void RebuildSecondaryReplica_DoesNotSetDeactivationEpoch();
    void RebuildSecondaryReplica_NotInConfig_DoesNotSetDeactivationEpoch();
    void CreateReplica_UpgradingNode_IsIgnored();
    void CreateReplica_PCIsSaved();
    void CreateReplica_PCIsResetForIdle();
    void CreateReplica_PCIsResetIfIncomingRoleIsIdle();
};

void Cases::ReplicaRecreateDueToEpochChange()
{
    std::wstring const NoPCEpochInitial = L"O None 000/000/411 1:1 CM [N/N/I IB U N F 1:1]";
    std::wstring const NoPCEpochMessage = L"000/422 [N/S IB U 1:1]";
    std::wstring const NoPCEpochPersisted = L"O None 000/000/411 1:1 CMHr [N/N/I IB U N F 1:1]";
    std::wstring const NoPCEpochVolatile = L"O None 000/000/411 1:1 CMHd [N/N/I ID U N F 1:1]";


    // No PC Epoch
    ValidateReplicaRecreateDueToEpochChange(
        L"NoPCEpoch",
        NoPCEpochInitial,
        NoPCEpochMessage,
        NoPCEpochPersisted,
        NoPCEpochVolatile);

    std::wstring const CCEpochGreaterThanPCEpochInitial = L"O None 411/000/412 1:1 CM [S/N/I IB U N F 1:1]";
    std::wstring const CCEpochGreaterThanPCEpoch = L"000/433 [N/S IB U 1:1]";
    std::wstring const CCEpochGreaterThanPCEpochPersisted = L"O None 411/000/412 1:1 CMHr [S/N/I IB U N F 1:1]";
    std::wstring const CCEpochGreaterThanPCEpochVolatile = L"O None 411/000/412 1:1 CMHd [S/N/I ID U N F 1:1]";

    ValidateReplicaRecreateDueToEpochChange(
        L"CCEpochGreaterThanPCEpoch",
        CCEpochGreaterThanPCEpochInitial,
        CCEpochGreaterThanPCEpoch,
        CCEpochGreaterThanPCEpochPersisted,
        CCEpochGreaterThanPCEpochVolatile);

    // Data Loss version changes
    std::wstring const NoPCEpochDataLossChangeMessage = L"000/511 [N/S IB U 1:1]";
    ValidateReplicaRecreateDueToEpochChange(
        L"NoPCEpochdataLossChange",
        NoPCEpochInitial,
        NoPCEpochDataLossChangeMessage,
        NoPCEpochPersisted,
        NoPCEpochVolatile);

    std::wstring const PCEpochDataLossChangeMessage = L"411/512 [S/S IB U 1:1]";
    ValidateReplicaRecreateDueToEpochChange(
        L"PCEpochDataLossChange",
        CCEpochGreaterThanPCEpochInitial,
        PCEpochDataLossChangeMessage,
        CCEpochGreaterThanPCEpochPersisted,
        CCEpochGreaterThanPCEpochVolatile);
}

void Cases::PersistedReplicaRestartInDataLoss()
{
    // Regression Test: #1464139
    // Replica exists on secondary RA as I, IB in epoch 411
    // Primary goes down
    // Reconfiguration is epoch 411/422
    // New Primary performs GetLSN which updates the epoch on this node to 422
    // Primary detects DataLoss
    // FM increments DataLossNumber
    // Primary sends CreateReplica with higher DataLoss number 522
    // This test validates that at this point Secondary restarts Replica so it can be built by new primary (so that replicator doesn't have to do so)

    GetScenarioTest().SetFindServiceTypeRegistrationSuccess(L"SP1");
    GetScenarioTest().AddFT(L"SP1", L"O None 000/000/422 1:1 CM [N/N/I IB U N F 1:1]");

    GetScenarioTest().ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"411/522 [S/S IB U 1:1]");

    GetScenarioTest().ValidateFT(L"SP1", L"O None 000/000/422 1:1 CMHr [N/N/I IB U N F 1:1]");

    // Complete Reopen
    GetScenarioTest().ResetAll();
    GetScenarioTest().ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"SP1", L"000/422 [N/I RD U 1:1] Success -");

    GetScenarioTest().DumpFT(L"SP1");
    GetScenarioTest().ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(L"SP1", L"000/422 [N/I SB U 1:2] Success -");

    // Replica Up will be sent to FM
    // FM will send DoReconfig with updated instance to Primary
    // Primary will send updated instance in CreateReplica
    GetScenarioTest().ResetAll();
    GetScenarioTest().ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"411/522 [S/S IB U 1:2]");

    // Validate the FT - the epoch should be updated and so the data loss number
    GetScenarioTest().ValidateFT(L"SP1", L"O None 000/000/522 {422:0} 1:2 CMS (sender:2) [N/N/I IC U N F 1:2]");
}

void Cases::ReplicaCreateTest()
{
    ReplicaCreateTestHelper<MessageType::AddPrimary>(L"SP1", L"000/411 [N/P RD U 1:1]", L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
    ReplicaCreateTestHelper<MessageType::AddPrimary>(L"SV1", L"000/411 [N/P RD U 1:1]", L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
    ReplicaCreateTestHelper<MessageType::AddInstance>(L"SL1", L"000/411 [N/N RD U 1:1]", L"O None 000/000/411 {000:-1} 1:1 S [N/N/N IC U N F 1:1]");
}

void Cases::OpenReplicaReturnsReplyImmediately()
{
    GetScenarioTest().AddFT(L"SP1", L"O None 000/000/422 1:1 CM [N/N/I IB U N F 1:1]");
    GetScenarioTest().ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"000/422 [N/I IB U 1:1]");
    GetScenarioTest().ValidateRAMessage<MessageType::CreateReplicaReply>(2, L"SP1", L"000/422 [N/I IB U 1:1] Success");
}

void Cases::NewSecondaryInBuildReplica_DoesNotSetDeactivationEpoch()
{
    CreateReplicaTestHelper(
        L"C None 000/000/411 1:1 -",
        L"412/413 [S/S IB U 1:1:3:2]",
        L"O None 000/000/413 {000:-2} 3:2 S (sender:2) [N/N/I IC U N F 1:1:3:2]");
}

void Cases::NewIdleInBuildReplica_SetsDeactivationEpoch()
{
    CreateReplicaTestHelper(
        L"C None 000/000/411 1:1 -",
        L"000/413 [N/I IB U 1:1:3:2]",
        L"O None 000/000/413 3:2 S (sender:2) [N/N/I IC U N F 1:1:3:2]");
}

void Cases::RebuildIdleReplica_SetsDeactivationEpoch()
{
    CreateReplicaTestHelper(
        L"O None 000/000/413 {413:0} 1:1 CM [N/N/I SB U N F 1:1:3:1]",
        L"000/533 [N/I IB U 1:1]",
        L"O None 000/000/533 {533:0} 1:1 CMS (sender:2) [N/N/I IC U N F 1:1]");
}

void Cases::RebuildSecondaryReplica_DoesNotSetDeactivationEpoch()
{
    CreateReplicaTestHelper(
        L"O None 000/000/413 {413:0} 1:1 CM [N/N/I SB U N F 1:1:3:1]",
        L"412/533 [S/S IB U 1:1]",
        L"O None 000/000/533 {413:0} 1:1 CMS (sender:2) [N/N/I IC U N F 1:1]");
}

void Cases::RebuildSecondaryReplica_NotInConfig_DoesNotSetDeactivationEpoch()
{
    CreateReplicaTestHelper(
        L"O None 000/000/413 {413:0} 1:1 CM [N/N/S SB U N F 1:1] [N/N/P RD U N F 2:1]",
        L"000/533 [N/S IB U 1:1]",
        L"O None 413/000/533 {413:0} 1:1 CMS (sender:2) [S/N/I IC U N F 1:1] [P/N/P RD U N F 2:1]");
}

void Cases::CreateReplica_UpgradingNode_IsIgnored()
{
    auto & test = GetScenarioTest();
    
    test.DeactivateNode(1);

    test.ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(2, L"SP1", L"000/411 [N/I IB U 1:1]");

    test.ValidateFTIsNull(L"SP1");
    test.ValidateRAMessage<MessageType::CreateReplicaReply>(2);
}

void Cases::CreateReplica_PCIsSaved()
{
    CreateReplicaTestHelper(
        L"O None 000/000/411 1:1 CM [N/N/S SB U N F 1:1] [N/N/P RD U N F 2:1]",
        L"000/411 [N/S IB U 1:1]",
        L"O None 411/000/411 1:1 CMS [S/N/I IC U N F 1:1] [P/N/P RD U N F 2:1]");
}

void Cases::CreateReplica_PCIsResetForIdle()
{
    CreateReplicaTestHelper(
        L"O None 000/000/411 1:1 CM [N/N/S SB U N F 1:1] [N/N/P RD U N F 2:1]",
        L"000/411 [N/I IB U 1:1]",
        L"O None 000/000/411 1:1 CMS [N/N/I IC U N F 1:1]");
}

void Cases::CreateReplica_PCIsResetIfIncomingRoleIsIdle()
{
    CreateReplicaTestHelper(
        L"O None 411/000/411 1:1 CM [S/N/S SB U N F 1:1] [P/N/P RD U N F 2:1]",
        L"000/411 [N/I IB U 1:1]",
        L"O None 000/000/411 1:1 CMS [N/N/I IC U N F 1:1]");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_CreateReplicaSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_CreateReplicaSuite/ReplicaRecreateDueToEpochChange"_test = [] { Cases().ReplicaRecreateDueToEpochChange(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/PersistedReplicaRestartInDataLoss"_test = [] { Cases().PersistedReplicaRestartInDataLoss(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/ReplicaCreateTest"_test = [] { Cases().ReplicaCreateTest(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/OpenReplicaReturnsReplyImmediately"_test = [] { Cases().OpenReplicaReturnsReplyImmediately(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/NewSecondaryInBuildReplica_DoesNotSetDeactivationEpoch"_test = [] { Cases().NewSecondaryInBuildReplica_DoesNotSetDeactivationEpoch(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/NewIdleInBuildReplica_SetsDeactivationEpoch"_test = [] { Cases().NewIdleInBuildReplica_SetsDeactivationEpoch(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/RebuildIdleReplica_SetsDeactivationEpoch"_test = [] { Cases().RebuildIdleReplica_SetsDeactivationEpoch(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/RebuildSecondaryReplica_DoesNotSetDeactivationEpoch"_test = [] { Cases().RebuildSecondaryReplica_DoesNotSetDeactivationEpoch(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/RebuildSecondaryReplica_NotInConfig_DoesNotSetDeactivationEpoch"_test = [] { Cases().RebuildSecondaryReplica_NotInConfig_DoesNotSetDeactivationEpoch(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/CreateReplica_UpgradingNode_IsIgnored"_test = [] { Cases().CreateReplica_UpgradingNode_IsIgnored(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/CreateReplica_PCIsSaved"_test = [] { Cases().CreateReplica_PCIsSaved(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/CreateReplica_PCIsResetForIdle"_test = [] { Cases().CreateReplica_PCIsResetForIdle(); };
    "StateMachine/TestStateMachine_CreateReplicaSuite/CreateReplica_PCIsResetIfIncomingRoleIsIdle"_test = [] { Cases().CreateReplica_PCIsResetIfIncomingRoleIsIdle(); };
};
}

}

#pragma endregion

#pragma region Lfum Reply

class TestStateMachine_LfumReply
{
public:
    void LfumReplyTestHelper(ScenarioTest & scenarioTest, GenerationNumberSource::Enum source, std::wstring const & generation);

    void ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::Enum source, std::wstring const & generation);

    void ProcessLfumReplyTestHelper(GenerationNumberSource::Enum source, std::wstring const & generation);

private:
    static const int sourceInitialSendGeneration = 1, sourceInitialReceiveGeneration = 2, sourceInitialProposedGeneration = 3;
    static const int otherInitialSendGeneration = 4, otherInitialReceiveGeneration = 5, otherInitialProposedGeneration = 6;
};

void TestStateMachine_LfumReply::LfumReplyTestHelper(ScenarioTest & scenarioTest, GenerationNumberSource::Enum source, std::wstring const & generation)
{
    auto other = scenarioTest.GenerationStateHelper.GetOther(source);

    scenarioTest.GenerationStateHelper.SetGeneration(source, 1, sourceInitialSendGeneration, sourceInitialReceiveGeneration, sourceInitialProposedGeneration);
    scenarioTest.GenerationStateHelper.SetGeneration(other, 1, otherInitialSendGeneration, otherInitialReceiveGeneration, otherInitialProposedGeneration);

    StateManagement::Reader r(generation, ReadContext());
    GenerationHeader header;
    auto rv = r.Read(L' ', header);
    Verify::IsTrueLogOnError(rv, L"Read should be valid");

    scenarioTest.RA.ProcessLFUMUploadReply(header);
}

void TestStateMachine_LfumReply::ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::Enum source, std::wstring const & generation)
{
    ScenarioTestHolder scenarioTestHolder;
    ScenarioTest & scenarioTest = scenarioTestHolder.ScenarioTestObj;

    LfumReplyTestHelper(scenarioTest, source, generation);

    scenarioTest.GenerationStateHelper.VerifyGeneration(source, 1, sourceInitialSendGeneration, sourceInitialReceiveGeneration, sourceInitialProposedGeneration);
    scenarioTest.GenerationStateHelper.VerifyGeneration(scenarioTest.GenerationStateHelper.GetOther(source), 1, otherInitialSendGeneration, otherInitialReceiveGeneration, otherInitialProposedGeneration);
}


void TestStateMachine_LfumReply::ProcessLfumReplyTestHelper(GenerationNumberSource::Enum source, std::wstring const & generation)
{
    ScenarioTestHolder scenarioTestHolder;
    ScenarioTest & scenarioTest = scenarioTestHolder.ScenarioTestObj;

    LfumReplyTestHelper(scenarioTest, source, generation);

    scenarioTest.GenerationStateHelper.VerifyGeneration(source, 1, sourceInitialReceiveGeneration, sourceInitialReceiveGeneration, sourceInitialProposedGeneration);
    scenarioTest.GenerationStateHelper.VerifyGeneration(scenarioTest.GenerationStateHelper.GetOther(source), 1, otherInitialSendGeneration, otherInitialReceiveGeneration, otherInitialProposedGeneration);
}

namespace StateMachine
{

namespace TestStateMachine_LfumReplySuite
{
struct Cases : TestStateMachine_LfumReply
{
    void LfumReplyStalenessCheck();
    void LfumReplySetsGeneration();
};

void Cases::LfumReplyStalenessCheck()
{
    // All generation messages should be rejected except those that match the receive generation
    // The source receive generation is 2
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FM, L"g:1:1,fm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FM, L"g:1:3,fm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FM, L"g:1:4,fm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FM, L"g:1:5,fm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FM, L"g:1:6,fm");

    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FMM, L"g:1:1,fmm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FMM, L"g:1:3,fmm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FMM, L"g:1:4,fmm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FMM, L"g:1:5,fmm");
    ProcessLfumReplyStalenessCheckTestHelper(GenerationNumberSource::FMM, L"g:1:6,fmm");
}

void Cases::LfumReplySetsGeneration()
{
    ProcessLfumReplyTestHelper(GenerationNumberSource::FM, L"g:1:2,fm");
    ProcessLfumReplyTestHelper(GenerationNumberSource::FMM, L"g:1:2,fmm");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_LfumReplySuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_LfumReplySuite/LfumReplyStalenessCheck"_test = [] { Cases().LfumReplyStalenessCheck(); };
    "StateMachine/TestStateMachine_LfumReplySuite/LfumReplySetsGeneration"_test = [] { Cases().LfumReplySetsGeneration(); };
};
}

}

#pragma endregion

#pragma region Generation Proposal

class TestStateMachine_GenerationProposal
{
public:

    void GenerationProposalReplyTestHelper(
        GenerationNumberSource::Enum source,
        bool isResultGfumTransfer);

    void GenerationProposalUpdatesGenerationTest(
        GenerationNumberSource::Enum source,
        int generationNumberInMessage,
        std::wstring const & message,
        bool isUpdated);

private:
    static const int sourceInitialSendGeneration = 1, sourceInitialReceiveGeneration = 2, sourceInitialProposedGeneration = 3;
    static const int otherInitialSendGeneration = 4, otherInitialReceiveGeneration = 5, otherInitialProposedGeneration = 6;
};

void TestStateMachine_GenerationProposal::GenerationProposalReplyTestHelper(
    GenerationNumberSource::Enum source,
    bool)
{
    ScenarioTestHolder scenarioTestHolder;
    ScenarioTest & scenarioTest = scenarioTestHolder.ScenarioTestObj;

    // Setup Code
    // Setup the initial generation on the node
    auto other = scenarioTest.GenerationStateHelper.GetOther(source);

    scenarioTest.GenerationStateHelper.SetGeneration(source, 1, sourceInitialSendGeneration, sourceInitialReceiveGeneration, sourceInitialProposedGeneration);
    scenarioTest.GenerationStateHelper.SetGeneration(other, 1, otherInitialSendGeneration, otherInitialReceiveGeneration, otherInitialProposedGeneration);

    // Create the input message
    std::wstring inputMessageBody;
    std::wstring expectedProposalBody;
    if (source == GenerationNumberSource::FM)
    {
        inputMessageBody = L"g:1:2,fm 1:2";
        expectedProposalBody = L"1:2 1:3";
    }
    else
    {
        inputMessageBody = L"g:1:2,fmm 1:2";
        expectedProposalBody = L"1:2 1:3";
    }

    Transport::MessageUPtr inputMessage = scenarioTest.ParseMessage<MessageType::GenerationProposal>(inputMessageBody);

    bool isGfumUpload = false;
    auto result = scenarioTest.RA.ProcessGenerationProposal(*inputMessage, isGfumUpload);

    Verify::AreEqual(source == GenerationNumberSource::FMM, isGfumUpload);
    Verify::Compare(expectedProposalBody, result, L"ReplyBody");
}

void TestStateMachine_GenerationProposal::GenerationProposalUpdatesGenerationTest(
    GenerationNumberSource::Enum source,
    int generationNumberInMessage,
    std::wstring const & message,
    bool isUpdated)
{
    ScenarioTestHolder scenarioTestHolder;
    ScenarioTest & scenarioTest = scenarioTestHolder.ScenarioTestObj;

    // Setup Code
    // Setup the initial generation on the node
    auto other = scenarioTest.GenerationStateHelper.GetOther(source);

    scenarioTest.GenerationStateHelper.SetGeneration(source, 1, sourceInitialSendGeneration, sourceInitialReceiveGeneration, sourceInitialProposedGeneration);
    scenarioTest.GenerationStateHelper.SetGeneration(other, 1, otherInitialSendGeneration, otherInitialReceiveGeneration, otherInitialProposedGeneration);

    Transport::MessageUPtr inputMessage = scenarioTest.ParseMessage<MessageType::GenerationProposal>(message);

    bool isGfumTransfer = false;
    auto result = scenarioTest.RA.ProcessGenerationProposal(*inputMessage, isGfumTransfer);

    // Verify the result
    if (isUpdated)
    {
        scenarioTest.GenerationStateHelper.VerifyGeneration(source, 1, sourceInitialSendGeneration, sourceInitialReceiveGeneration, generationNumberInMessage);
        scenarioTest.GenerationStateHelper.VerifyGeneration(other, 1, otherInitialSendGeneration, otherInitialReceiveGeneration, otherInitialProposedGeneration);
    }
    else
    {
        scenarioTest.GenerationStateHelper.VerifyGeneration(source, 1, sourceInitialSendGeneration, sourceInitialReceiveGeneration, sourceInitialProposedGeneration);
        scenarioTest.GenerationStateHelper.VerifyGeneration(other, 1, otherInitialSendGeneration, otherInitialReceiveGeneration, otherInitialProposedGeneration);
    }
}

namespace StateMachine
{

namespace TestStateMachine_GenerationProposalSuite
{
struct Cases : TestStateMachine_GenerationProposal
{
    void GenerationProposalReplyMessageTest();
    void GenerationProposalUpdatesGenerationTest1();
};

void Cases::GenerationProposalReplyMessageTest()
{
    GenerationProposalReplyTestHelper(GenerationNumberSource::FMM, true);
    GenerationProposalReplyTestHelper(GenerationNumberSource::FM, false);
}
void Cases::GenerationProposalUpdatesGenerationTest1()
{
    // the initial proposed generation is 3
    // so only a gen proposal with 4 should cause an update
    GenerationProposalUpdatesGenerationTest(GenerationNumberSource::FMM, 2, L"g:1:2,fmm 1:2", false);
    GenerationProposalUpdatesGenerationTest(GenerationNumberSource::FMM, 3, L"g:1:3,fmm 1:3", false);
    GenerationProposalUpdatesGenerationTest(GenerationNumberSource::FMM, 4, L"g:1:4,fmm 1:4", true);

    GenerationProposalUpdatesGenerationTest(GenerationNumberSource::FM, 2, L"g:1:2,fm 1:2", false);
    GenerationProposalUpdatesGenerationTest(GenerationNumberSource::FM, 3, L"g:1:3,fm 1:3", false);
    GenerationProposalUpdatesGenerationTest(GenerationNumberSource::FM, 4, L"g:1:4,fm 1:4", true);
}

static const boost::ut::suite<"StateMachine/TestStateMachine_GenerationProposalSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_GenerationProposalSuite/GenerationProposalReplyMessageTest"_test = [] { Cases().GenerationProposalReplyMessageTest(); };
    "StateMachine/TestStateMachine_GenerationProposalSuite/GenerationProposalUpdatesGenerationTest1"_test = [] { Cases().GenerationProposalUpdatesGenerationTest1(); };
};
}

}

#pragma endregion

#pragma region Sanity Tests for non-existant FTs

// Validate that if a message that creates an FT is received the behavior is correct
class TestStateMachine_NullFT
{
public:
    template<MessageType::Enum T>
    void TestHelperForFMMessage(
        std::wstring const & ftShortName,
        std::wstring const & message,
        std::wstring const & ftExpected)
    {
        TestHelper<T>(ftShortName, message, ftExpected, true);
    }


    template<MessageType::Enum T>
    void TestHelperForRAMessage(
        std::wstring const & ftShortName,
        std::wstring const & message,
        std::wstring const & ftExpected)
    {
        TestHelper<T>(ftShortName, message, ftExpected, false);
    }

    template<MessageType::Enum T>
    void TestHelper(
        std::wstring const & ftShortName,
        std::wstring const & message,
        std::wstring const & ftExpected,
        bool isFM)
    {
        ScenarioTestHolder holder;
        ScenarioTest & scenarioTest = holder.ScenarioTestObj;

        if (isFM)
        {
            scenarioTest.ProcessFMMessageAndDrain<T>(ftShortName, message);
        }
        else
        {
            scenarioTest.ProcessRemoteRAMessageAndDrain<T>(2, ftShortName, message);
        }

        if (!ftExpected.empty())
        {
            scenarioTest.ValidateFT(ftShortName, ftExpected);
        }
        else
        {
            scenarioTest.ValidateFTIsNull(ftShortName);
        }
    }

};

namespace StateMachine
{

namespace TestStateMachine_NullFTSuite
{
struct Cases : TestStateMachine_NullFT
{
    void AddInstance();
    void CreateReplica();
    void AddPrimary();
    void RemoveInstance();
    void DeleteReplica();
    void GetLSN();
};

void Cases::AddInstance()
{
    TestHelperForFMMessage<MessageType::AddInstance>(L"SL1", L"000/411 [N/N RD U 1:1]", L"O None 000/000/411 {000:-1} 1:1 S [N/N/N IC U N F 1:1]");
}

void Cases::CreateReplica()
{
    TestHelperForRAMessage<MessageType::CreateReplica>(L"SV1", L"000/411 [N/I RD U 1:1]", L"O None 000/000/411 1:1 S (sender:2) [N/N/I IC U N F 1:1]");
}

void Cases::AddPrimary()
{
    TestHelperForFMMessage<MessageType::AddPrimary>(L"SV1", L"000/411 [N/P RD U 1:1]", L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]");
}

void Cases::RemoveInstance()
{
    TestHelperForFMMessage<MessageType::RemoveInstance>(L"SL1", L"000/411 [N/N RD U 1:1]", L"C None 000/000/411 1:1 LP");
}

void Cases::DeleteReplica()
{
    TestHelperForFMMessage<MessageType::DeleteReplica>(L"SP1", L"000/411 [N/P RD U 1:1]", L"C None 000/000/411 1:1 LP");
}

void Cases::GetLSN()
{
    TestHelperForRAMessage<MessageType::GetLSN>(L"SP1", L"000/411 [N/S RD U 1:1]", L"");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_NullFTSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_NullFTSuite/AddInstance"_test = [] { Cases().AddInstance(); };
    "StateMachine/TestStateMachine_NullFTSuite/CreateReplica"_test = [] { Cases().CreateReplica(); };
    "StateMachine/TestStateMachine_NullFTSuite/AddPrimary"_test = [] { Cases().AddPrimary(); };
    "StateMachine/TestStateMachine_NullFTSuite/RemoveInstance"_test = [] { Cases().RemoveInstance(); };
    "StateMachine/TestStateMachine_NullFTSuite/DeleteReplica"_test = [] { Cases().DeleteReplica(); };
    "StateMachine/TestStateMachine_NullFTSuite/GetLSN"_test = [] { Cases().GetLSN(); };
};
}

}

#pragma endregion

namespace UpdateReplicatorConfiguration
{
    class TestStateMachine_UpdateReplicatorConfiguration
    {
    protected:
        TestStateMachine_UpdateReplicatorConfiguration() { expect(TestSetup()) << fatal; }
        bool TestSetup();
        ~TestStateMachine_UpdateReplicatorConfiguration() { expect(TestCleanup()) << fatal; }
        bool TestCleanup();

        void RunRemoteReplicaComparisonTest(std::wstring const & ftRemoteReplicas, std::wstring const & replicatorRemoteReplicas, bool expected);
        void RunRemoteReplicaComparisonTestInner(std::wstring const & ftPrefix, std::wstring const & msg, bool expected);

        ScenarioTestHolderUPtr holder_;
    };

    bool TestStateMachine_UpdateReplicatorConfiguration::TestSetup()
    {
        holder_ = ScenarioTestHolder::Create();
        return true;
    }

    bool TestStateMachine_UpdateReplicatorConfiguration::TestCleanup()
    {
        holder_.reset();
        return true;
    }

    void TestStateMachine_UpdateReplicatorConfiguration::RunRemoteReplicaComparisonTest(std::wstring const & ftRemoteReplicas, std::wstring const & replicatorRemoteReplicas, bool expected)
    {
        auto ftStr = wformatString("O Phase4_Activate 411/412/412 1:1 BM [P/P/P RD U N F 1:1] {0}", ftRemoteReplicas);
        auto msgStr = wformatString("411/412 [P/P RD U 1:1] [P/P RD U 1:1] {0} Success -", replicatorRemoteReplicas);

        RunRemoteReplicaComparisonTestInner(ftStr, msgStr, expected);
    }

    void TestStateMachine_UpdateReplicatorConfiguration::RunRemoteReplicaComparisonTestInner(std::wstring const & ft, std::wstring const & msg, bool expected)
    {
        auto & test = holder_->Recreate();
        test.AddFT(L"SP1", ft);

        test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", msg);

        test.DumpFT(L"SP1");

        Verify::AreEqualLogOnError(expected, test.GetFT(L"SP1").IsUpdateReplicatorConfiguration, L"IsUpdateReplicatorConfiguration");
    }

    namespace StateMachine
    {

namespace TestStateMachine_UpdateReplicatorConfigurationSuite
{
struct Cases : TestStateMachine_UpdateReplicatorConfiguration
{
    void Success();
    void CatchupReplyMarksItAsUpdated();
    void Replicator_ReplicaId_IsNotEqual_RA_ReplicaId();
    void Replicator_InstanceId_IsNotEqual_RA_InstanceId();
    void Replicator_IsUp_RA_IsDown();
    void Replicator_IsOther_RA_IsDropped();
    void Replicator_IsOther_RA_IsInBuild();
};

    void Cases::Success()
    {
        RunRemoteReplicaComparisonTest(
            L"[S/S/S RD U N F 2:1]",
            L"[S/S RD U 2:1]",
            false);
    }

    void Cases::CatchupReplyMarksItAsUpdated()
    {
        RunRemoteReplicaComparisonTestInner(
            L"O Phase0_Demote 411/000/422 1:1 CMB [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:2]",
            L"411/422 [P/P RD U 1:1] [P/S RD U 1:1] [S/S IB U 2:2] Success C",
            false);
    }

    void Cases::Replicator_ReplicaId_IsNotEqual_RA_ReplicaId()
    {
        // Replicator has a different replica id for the same node as the RA
        RunRemoteReplicaComparisonTest(
            L"[S/S/S RD U N F 2:1:3:1]",
            L"[S/S RD U 2:1:2:1]",
            true);
    }

    void Cases::Replicator_InstanceId_IsNotEqual_RA_InstanceId()
    {
        // Replicator has a different replica id for the same node as the RA
        RunRemoteReplicaComparisonTest(
            L"[S/S/S RD U N F 2:2]",
            L"[S/S RD U 2:1]",
            true);
    }

    void Cases::Replicator_IsUp_RA_IsDown()
    {
        RunRemoteReplicaComparisonTest(
            L"[S/S/S RD D N F 2:1]",
            L"[S/S RD U 2:1]",
            true);
    }

    void Cases::Replicator_IsOther_RA_IsDropped()
    {
        RunRemoteReplicaComparisonTest(
            L"[S/S/S DD D N F 2:1]",
            L"[S/S RD U 2:1]",
            true);

        RunRemoteReplicaComparisonTest(
            L"[S/S/S DD D N F 2:1]",
            L"[S/S IB U 2:1]",
            true);

        RunRemoteReplicaComparisonTest(
            L"[S/S/S DD D N F 2:1]",
            L"[S/S SB U 2:1]",
            true);

        RunRemoteReplicaComparisonTest(
            L"[S/S/S DD D N F 2:1]",
            L"[S/S RD D 2:1]",
            true);
    }

    void Cases::Replicator_IsOther_RA_IsInBuild()
    {
        RunRemoteReplicaComparisonTest(
            L"[S/S/S RD U N F 2:1]",
            L"[S/S IB U 2:1]",
            true);

        RunRemoteReplicaComparisonTest(
            L"[S/S/S RD U N F 2:1]",
            L"[S/S SB U 2:1]",
            true);
    }

static const boost::ut::suite<"StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite/Success"_test = [] { Cases().Success(); };
    "StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite/CatchupReplyMarksItAsUpdated"_test = [] { Cases().CatchupReplyMarksItAsUpdated(); };
    "StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite/Replicator_ReplicaId_IsNotEqual_RA_ReplicaId"_test = [] { Cases().Replicator_ReplicaId_IsNotEqual_RA_ReplicaId(); };
    "StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite/Replicator_InstanceId_IsNotEqual_RA_InstanceId"_test = [] { Cases().Replicator_InstanceId_IsNotEqual_RA_InstanceId(); };
    "StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite/Replicator_IsUp_RA_IsDown"_test = [] { Cases().Replicator_IsUp_RA_IsDown(); };
    "StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite/Replicator_IsOther_RA_IsDropped"_test = [] { Cases().Replicator_IsOther_RA_IsDropped(); };
    "StateMachine/TestStateMachine_UpdateReplicatorConfigurationSuite/Replicator_IsOther_RA_IsInBuild"_test = [] { Cases().Replicator_IsOther_RA_IsInBuild(); };
};
}

    }
}

# pragma region Public API Report Fault

class TestStateMachine_ClientReportFault
{
protected:
    TestStateMachine_ClientReportFault() { expect(TestSetup()) << fatal; }

    bool TestSetup();
    ~TestStateMachine_ClientReportFault() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void ObliterateWithAppHostDownTestHelper(std::wstring const & initial);
    void ObliterateDirectTestHelper(std::wstring const & shortName);

    void TestNotReadyScenario(std::wstring const & ftShortName, std::wstring const & initial, std::wstring const & message)
    {
        TestScenarioWithError(ftShortName, initial, message, ErrorCodeValue::InvalidReplicaStateForReplicaOperation, L"Cannot close replica that is not open or has close in progress.");
    }

    void TestScenarioWithError(std::wstring const & ftShortName, std::wstring const & initial, std::wstring const & message, ErrorCode error, std::wstring errorMessage)
    {
        TestScenario(ftShortName, initial, message, error, initial, errorMessage);
    }

    void TestSuccessScenario(std::wstring const & ftShortName, std::wstring const & initial, std::wstring const & message, std::wstring const & final)
    {
        TestScenario(ftShortName, initial, message, ErrorCodeValue::Success, final);
    }

    void TestScenario(
        std::wstring const & ftShortName,
        std::wstring const & initial,
        std::wstring const & message,
        ErrorCode reply,
        std::wstring const & final);

    void TestScenario(
        std::wstring const & ftShortName,
        std::wstring const & initial,
        std::wstring const & message,
        ErrorCode reply,
        std::wstring const & final,
        std::wstring errorMessage);

    void TestScenario(
        std::wstring const & ftShortName,
        std::wstring const & initial,
        std::wstring const & message,
        ErrorCode reply);

    void TestScenarioInternal(
        std::wstring const & ftShortName,
        std::wstring const & initial,
        std::wstring const & message,
        ErrorCode reply,
        std::wstring errorMessage);

    ScenarioTest & GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_ClientReportFault::TestSetup()
{
    holder_ = std::make_unique<ScenarioTestHolder>();
    return true;
}

bool TestStateMachine_ClientReportFault::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_ClientReportFault::TestScenario(
    std::wstring const & ftShortName,
    std::wstring const & initial,
    std::wstring const & message,
    ErrorCode reply)
{
    TestScenarioInternal(ftShortName, initial, message, reply, L"");
}

void TestStateMachine_ClientReportFault::TestScenarioInternal(
    std::wstring const & ftShortName,
    std::wstring const & initial,
    std::wstring const & message,
    ErrorCode reply,
    std::wstring errorMessage)
{
    holder_->Recreate();
    auto & scenarioTest = GetScenarioTest();

    scenarioTest.AddFT(ftShortName, initial);

    auto msgReply = wformatString("{0} {1}", reply, errorMessage);

    scenarioTest.ProcessRequestReceiverContextAndDrain<MessageType::ClientReportFaultRequest>(L"z", message);
    scenarioTest.ValidateRequestReceiverContextReply<MessageType::ClientReportFaultReply>(L"z", msgReply);
}

void TestStateMachine_ClientReportFault::TestScenario(
    std::wstring const & ftShortName,
    std::wstring const & initial,
    std::wstring const & message,
    ErrorCode reply,
    std::wstring const & final)
{
    TestScenario(ftShortName, initial, message, reply, final, L"");
}

void TestStateMachine_ClientReportFault::TestScenario(
    std::wstring const & ftShortName,
    std::wstring const & initial,
    std::wstring const & message,
    ErrorCode reply,
    std::wstring const & final,
    std::wstring errorMessage)
{
    TestScenarioInternal(ftShortName, initial, message, reply, errorMessage);

    GetScenarioTest().ValidateFT(ftShortName, final);
}

void TestStateMachine_ClientReportFault::ObliterateWithAppHostDownTestHelper(std::wstring const & initial)
{
    TestScenario(
        L"SP1",
        initial,
        L"Node1 SP1 1 Permanent true",
        ErrorCodeValue::Success);

    auto & test = GetScenarioTest();
    test.ProcessAppHostClosedAndDrain(L"SP1");
    Verify::IsTrueLogOnError(test.GetFT(L"SP1").IsClosed, L"Closed");
    test.ValidateFMMessage<MessageType::ReplicaUp>();
}

void TestStateMachine_ClientReportFault::ObliterateDirectTestHelper(std::wstring const & ftShortName)
{
    TestScenario(
        ftShortName,
        L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]",
        wformatString("Node1 {0} 1 Permanent true", ftShortName),
        ErrorCodeValue::Success);

    auto & test = GetScenarioTest();
    Verify::IsTrueLogOnError(test.GetFT(ftShortName).IsClosed, L"Closed");

    if (ftShortName == L"FM")
    {
        test.ValidateFmmMessage<MessageType::ReplicaUp>();
    }
    else
    {
        test.ValidateFMMessage<MessageType::ReplicaUp>();
    }
}

namespace StateMachine
{

namespace TestStateMachine_ClientReportFaultSuite
{
struct Cases : TestStateMachine_ClientReportFault
{
    void MissingPartitionReturnsReplicaNotFound();
    void MissingReplicaReturnsReplicaNotFound();
    void TransientFaultForStatelessCompletesWithUnsupported();
    void TransientFaultForStatefulVolatileCompletesWithUnsupported();
    void ForceNotSupportedForRestart();
    void ForceNotSupportedForAdHoc();
    void NotReadyTests();
    void SuccessTests();
    void Obliterate_DownReplicaTest();
    void Obliterate_UpReplicaTest();
    void Obliterate_ClosingReplicaTest();
    void Obliterate_ICReplicaTest();
    void Obliterate_SystemReplicaTest();
    void FTDeleteRacingWithReportFaultCompletesContext();
};

void Cases::MissingPartitionReturnsReplicaNotFound()
{
    auto & scenarioTest = GetScenarioTest();
    scenarioTest.ProcessRequestReceiverContextAndDrain<MessageType::ClientReportFaultRequest>(L"z", L"Node1 SL1 1 Permanent");
    scenarioTest.ValidateRequestReceiverContextReply<MessageType::ClientReportFaultReply>(L"z", L"FABRIC_E_REPLICA_DOES_NOT_EXIST Cannot close replica as provided partition does not exist.");
}

void Cases::MissingReplicaReturnsReplicaNotFound()
{
    // Replica Id on node = 1
    // Replica Id in message = 2
    // Return NOT FOUND
    TestScenarioWithError(
        L"SP1",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"Node1 SP1 2 Permanent",
        ErrorCodeValue::REReplicaDoesNotExist,
        L"Cannot close replica as provided ReplicaId do not match.");
}

void Cases::TransientFaultForStatelessCompletesWithUnsupported()
{
    TestScenarioWithError(
        L"SL1",
        L"C None 000/000/411 1:1 -",
        L"Node1 SL1 1 Transient",
        ErrorCodeValue::InvalidReplicaOperation,
        L"Non persisted replica cannot be restarted. Please remove this replica.");
}

void Cases::TransientFaultForStatefulVolatileCompletesWithUnsupported()
{
    TestScenarioWithError(
        L"SV1",
        L"C None 000/000/411 1:1 -",
        L"Node1 SV1 1 Transient",
        ErrorCodeValue::InvalidReplicaOperation,
        L"Non persisted replica cannot be restarted. Please remove this replica.");
}

void Cases::ForceNotSupportedForRestart()
{
    TestScenarioWithError(
        L"SP1",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"Node1 SP1 1 Transient true",
        ErrorCodeValue::ForceNotSupportedForReplicaOperation,
        L"Force parameter not supported for restarting replica.");
}

void Cases::ForceNotSupportedForAdHoc()
{
    TestScenarioWithError(
        L"ASP1",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"Node1 ASP1 1 Permanent true",
        ErrorCodeValue::ForceNotSupportedForReplicaOperation,
        L"Cannot close replica using Force for AdHoc type replica.");
}

void Cases::NotReadyTests()
{
    // Stateless
    // Only Ready and Up and !Closing replicas can be report faulted on
    TestNotReadyScenario(L"SL1", L"C None 000/000/411 1:1 -", L"Node1 SL1 1 Permanent");
    TestNotReadyScenario(L"SL1", L"O None 000/000/411 1:1 S [N/N/N IC U N F 1:1]", L"Node1 SL1 1 Permanent");
    TestNotReadyScenario(L"SL1", L"O None 000/000/411 1:1 CHd [N/N/N ID U N F 1:1]", L"Node1 SL1 1 Permanent");
    TestNotReadyScenario(L"SL1", L"O None 000/000/411 1:1 CHc [N/N/N RD U N F 1:1]", L"Node1 SL1 1 Permanent");

    // Stateful Volatile
    TestNotReadyScenario(L"SV1", L"C None 000/000/411 1:1 -", L"Node1 SV1 1 Permanent");
    TestNotReadyScenario(L"SV1", L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]", L"Node1 SV1 1 Permanent");
    TestNotReadyScenario(L"SV1", L"O None 000/000/411 1:1 CHd [N/N/P ID U N F 1:1]", L"Node1 SV1 1 Permanent");
    TestNotReadyScenario(L"SV1", L"O None 000/000/411 1:1 CHc [N/N/P RD U N F 1:1]", L"Node1 SV1 1 Permanent");

    // Stateful Persisted
    TestNotReadyScenario(L"SP1", L"C None 000/000/411 1:1 -", L"Node1 SP1 1 Permanent");
    TestNotReadyScenario(L"SP1", L"O None 000/000/411 1:1 S [N/N/P IC U N F 1:1]", L"Node1 SP1 1 Permanent");
    TestNotReadyScenario(L"SP1", L"O None 000/000/411 1:1 CHd [N/N/P ID U N F 1:1]", L"Node1 SP1 1 Permanent");
    TestNotReadyScenario(L"SP1", L"O None 000/000/411 1:1 CHc [N/N/P RD U N F 1:1]", L"Node1 SP1 1 Permanent");
    TestNotReadyScenario(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]", L"Node1 SP1 1 Permanent");
    TestNotReadyScenario(L"SP1", L"O None 000/000/411 1:1 1 S [N/N/P SB U N F 1:1]", L"Node1 SP1 1 Permanent");
}

void Cases::SuccessTests()
{
    TestSuccessScenario(
        L"SL1",
        L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]",
        L"Node1 SL1 1 Permanent",
        L"O None 000/000/411 1:1 CMHa [N/N/N ID U N F 1:1");

    TestSuccessScenario(
        L"SV1",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"Node1 SV1 1 Permanent",
        L"O None 000/000/411 1:1 CMHa [N/N/P ID U N F 1:1");

    TestSuccessScenario(
        L"SP1",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"Node1 SP1 1 Permanent",
        L"O None 000/000/411 1:1 CMHa [N/N/P ID U N F 1:1");

    TestSuccessScenario(
        L"SP1",
        L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]",
        L"Node1 SP1 1 Transient",
        L"O None 000/000/411 1:1 CMHr [N/N/P RD U N F 1:1");
}

void Cases::Obliterate_DownReplicaTest()
{
    ObliterateWithAppHostDownTestHelper(L"O None 000/000/411 1:1 - [N/N/P RD D N F 1:1]");
}

void Cases::Obliterate_UpReplicaTest()
{
    ObliterateWithAppHostDownTestHelper(L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
}

void Cases::Obliterate_ClosingReplicaTest()
{
    ObliterateWithAppHostDownTestHelper(L"O None 000/000/411 1:1 CMHd [N/N/P ID U N F 1:1]");
}

void Cases::Obliterate_ICReplicaTest()
{
    ObliterateDirectTestHelper(L"SP1");
}

void Cases::Obliterate_SystemReplicaTest()
{
    ObliterateDirectTestHelper(L"FM");
}

void Cases::FTDeleteRacingWithReportFaultCompletesContext()
{
    // TODO: File bug to fix this
    //// In this test enqueue a job item but delete the FT before the job item runs
    //// RA should send a reply for the context
    //auto & scenarioTest = GetScenarioTest();

    //scenarioTest.AddFT(L"SP1", L"O None 000/000/411 1:1 MD [N/N/P SB U N F 1:1]");

    //// Create the context but don't execute
    //scenarioTest.ProcessRequestReceiverContext<MessageType::ClientReportFaultRequest>(L"z", L"Node1 SP1 1 Permanent");
    //scenarioTest.ValidateNoMessages();

    //auto entry = scenarioTest.GetLFUMEntry(L"SP1");
    //entry->OnDeleted();

    //// Now process the job item and verify that the reply is saying as replica not found
    //scenarioTest.DrainJobQueues();
    //scenarioTest.ValidateRequestReceiverContextReply<MessageType::ClientReportFaultReply>(L"z", L"FABRIC_E_REPLICA_DOES_NOT_EXIST");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ClientReportFaultSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ClientReportFaultSuite/MissingPartitionReturnsReplicaNotFound"_test = [] { Cases().MissingPartitionReturnsReplicaNotFound(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/MissingReplicaReturnsReplicaNotFound"_test = [] { Cases().MissingReplicaReturnsReplicaNotFound(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/TransientFaultForStatelessCompletesWithUnsupported"_test = [] { Cases().TransientFaultForStatelessCompletesWithUnsupported(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/TransientFaultForStatefulVolatileCompletesWithUnsupported"_test = [] { Cases().TransientFaultForStatefulVolatileCompletesWithUnsupported(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/ForceNotSupportedForRestart"_test = [] { Cases().ForceNotSupportedForRestart(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/ForceNotSupportedForAdHoc"_test = [] { Cases().ForceNotSupportedForAdHoc(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/NotReadyTests"_test = [] { Cases().NotReadyTests(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/SuccessTests"_test = [] { Cases().SuccessTests(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/Obliterate_DownReplicaTest"_test = [] { Cases().Obliterate_DownReplicaTest(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/Obliterate_UpReplicaTest"_test = [] { Cases().Obliterate_UpReplicaTest(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/Obliterate_ClosingReplicaTest"_test = [] { Cases().Obliterate_ClosingReplicaTest(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/Obliterate_ICReplicaTest"_test = [] { Cases().Obliterate_ICReplicaTest(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/Obliterate_SystemReplicaTest"_test = [] { Cases().Obliterate_SystemReplicaTest(); };
    "StateMachine/TestStateMachine_ClientReportFaultSuite/FTDeleteRacingWithReportFaultCompletesContext"_test = [] { Cases().FTDeleteRacingWithReportFaultCompletesContext(); };
};
}

}


# pragma endregion

namespace RuntimeDown
{
    class TestStateMachine_RuntimeDown
    {
    protected:
        TestStateMachine_RuntimeDown() { expect(TestSetup()) << fatal; }
        bool TestSetup();
        ~TestStateMachine_RuntimeDown() { expect(TestCleanup()) << fatal; }
        bool TestCleanup();

        ScenarioTestHolderUPtr holder_;
    };

    bool TestStateMachine_RuntimeDown::TestSetup()
    {
        holder_ = ScenarioTestHolder::Create();
        return true;
    }

    bool TestStateMachine_RuntimeDown::TestCleanup()
    {
        holder_.reset();
        return true;
    }
    namespace StateMachine
    {

namespace TestStateMachine_RuntimeDownSuite
{
struct Cases : TestStateMachine_RuntimeDown
{
    void RuntimeDownSanityTest();
};

    void Cases::RuntimeDownSanityTest()
    {
        auto & test = holder_->ScenarioTestObj;

        test.AddFT(L"SV1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
        test.AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

        test.ProcessRuntimeClosedAndDrain(L"SP1");

        auto & volatileFT = test.GetFT(L"SV1");
        auto & persistedFT = test.GetFT(L"SP1");
        Verify::IsTrueLogOnError(volatileFT.IsOpen && volatileFT.LocalReplicaClosePending.IsSet, wformatString("Volatile should not be closed {0}", volatileFT));
        Verify::IsTrueLogOnError(persistedFT.LocalReplicaClosePending.IsSet, wformatString("Persisted should close {0}", persistedFT));
        test.ValidateNoFMMessages();
    }
static const boost::ut::suite<"StateMachine/TestStateMachine_RuntimeDownSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_RuntimeDownSuite/RuntimeDownSanityTest"_test = [] { Cases().RuntimeDownSanityTest(); };
};
}

    }
}

namespace Deactivate
{
    class TestStateMachine_Deactivate
    {
    protected:
        TestStateMachine_Deactivate() { expect(TestSetup()) << fatal; }
        bool TestSetup();
        ~TestStateMachine_Deactivate() { expect(TestCleanup()) << fatal; }
        bool TestCleanup();

        void AddFT(std::wstring const & deactivationInfo);
        void ValidateDeactivationInfo(std::wstring const & expected);
        void ProcessDeactivateWithDeactivationEpochAndDrain();
        void ProcessDeactivateWithoutDeactivationEpochAndDrain();

        ScenarioTestHolderUPtr holder_;
    };

    bool TestStateMachine_Deactivate::TestSetup()
    {
        holder_ = ScenarioTestHolder::Create();
        return true;
    }

    bool TestStateMachine_Deactivate::TestCleanup()
    {
        holder_.reset();
        return true;
    }

    void TestStateMachine_Deactivate::AddFT(std::wstring const & deactivationInfo)
    {
        auto ftString = wformatString("O None 000/000/411 {0} 1:1 CM [N/N/S RD U N F 1:1] [N/N/P RD U N F 2:1] [N/N/S RD U N F 3:1]", deactivationInfo);
        holder_->ScenarioTestObj.AddFT(L"SP1", ftString);
    }

    void TestStateMachine_Deactivate::ValidateDeactivationInfo(std::wstring const & expectedStr)
    {
        auto expected = Reader::ReadHelper<ReplicaDeactivationInfo>(expectedStr);

        auto const & ft = holder_->ScenarioTestObj.GetFT(L"SP1");
        Verify::AreEqualLogOnError(wformatString(expected), wformatString(ft.DeactivationInfo), wformatString("Expected {0}. Actual {1}. FT {2}", expected, ft.DeactivationInfo, ft));
    }
    void TestStateMachine_Deactivate::ProcessDeactivateWithDeactivationEpochAndDrain()
    {
        holder_->ScenarioTestObj.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, L"SP1", L"411/633 {522:7} false [S/S RD U 1:1 3 3] [P/S RD U 2:1 3 3] [S/P RD U 3:1 3 3]");
    }

    void TestStateMachine_Deactivate::ProcessDeactivateWithoutDeactivationEpochAndDrain()
    {
        holder_->ScenarioTestObj.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, L"SP1", L"411/633 {000:-1} false [S/S RD U 1:1 3 3] [P/S RD U 2:1 3 3] [S/P RD U 3:1 3 3]");
    }

    namespace StateMachine
    {

namespace TestStateMachine_DeactivateSuite
{
struct Cases : TestStateMachine_Deactivate
{
    void DeactivationEpoch_BackwardCompatibility_SwapPrimary_SetsForReadyReplicaIfNotSet();
    void DeactivationEpoch_BackwardCompatibility_SwapPrimary_UpdatesForReadyReplicaIfSet();
    void DeactivationEpoch_SwapPrimary_SetsFromDeactivationInfo();
    void Deactivate_SI_Replica();
    void Deactivate_NI_Replica_IS_Reconfig();
    void Deactivate_NI_Replica_SS_Reconfig();
};

    void Cases::DeactivationEpoch_BackwardCompatibility_SwapPrimary_SetsForReadyReplicaIfNotSet()
    {
        holder_->Recreate();

        AddFT(L"{000:-1}");

        ProcessDeactivateWithoutDeactivationEpochAndDrain();

        ValidateDeactivationInfo(L"633:3");
    }

    void Cases::DeactivationEpoch_BackwardCompatibility_SwapPrimary_UpdatesForReadyReplicaIfSet()
    {
        holder_->Recreate();

        AddFT(L"{411:1}");

        ProcessDeactivateWithoutDeactivationEpochAndDrain();

        ValidateDeactivationInfo(L"633:3");
    }

    void Cases::DeactivationEpoch_SwapPrimary_SetsFromDeactivationInfo()
    {
        holder_->Recreate();

        AddFT(L"{411:1}");

        ProcessDeactivateWithDeactivationEpochAndDrain();

        ValidateDeactivationInfo(L"522:7");
    }

    void Cases::Deactivate_SI_Replica()
    {
        auto & test = holder_->Recreate();

        test.AddFT(L"SP1", L"O None 522/000/522 {411:1} 1:1 CM [S/N/I IB U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, L"SP1", L"522/522 {522:2} false [P/P RD U 2:2] [S/S RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 522/522/522 {522:2} 1:1 CM [S/S/I RD U N F 1:1] [P/P/P RD U N F 2:2]");
    }

    void Cases::Deactivate_NI_Replica_IS_Reconfig()
    {
        auto & test = holder_->Recreate();

        test.AddFT(L"SP1", L"O None 000/000/522 {411:1} 1:1 CM [N/N/I IB U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, L"SP1", L"522/522 {522:2} false [P/P RD U 2:2] [I/S RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 000/000/522 {522:2} 1:1 CM [N/N/I IB U N F 1:1]");
    }

    void Cases::Deactivate_NI_Replica_SS_Reconfig()
    {
        auto & test = holder_->Recreate();

        test.AddFT(L"SP1", L"O None 000/000/522 {411:1} 1:1 CM [N/N/I IB U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, L"SP1", L"522/522 {522:2} false [P/P RD U 2:2] [S/S RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 522/522/522 {522:2} 1:1 CM [S/S/I RD U N F 1:1] [P/P/P RD U N F 2:2]");
    }

static const boost::ut::suite<"StateMachine/TestStateMachine_DeactivateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_DeactivateSuite/DeactivationEpoch_BackwardCompatibility_SwapPrimary_SetsForReadyReplicaIfNotSet"_test = [] { Cases().DeactivationEpoch_BackwardCompatibility_SwapPrimary_SetsForReadyReplicaIfNotSet(); };
    "StateMachine/TestStateMachine_DeactivateSuite/DeactivationEpoch_BackwardCompatibility_SwapPrimary_UpdatesForReadyReplicaIfSet"_test = [] { Cases().DeactivationEpoch_BackwardCompatibility_SwapPrimary_UpdatesForReadyReplicaIfSet(); };
    "StateMachine/TestStateMachine_DeactivateSuite/DeactivationEpoch_SwapPrimary_SetsFromDeactivationInfo"_test = [] { Cases().DeactivationEpoch_SwapPrimary_SetsFromDeactivationInfo(); };
    "StateMachine/TestStateMachine_DeactivateSuite/Deactivate_SI_Replica"_test = [] { Cases().Deactivate_SI_Replica(); };
    "StateMachine/TestStateMachine_DeactivateSuite/Deactivate_NI_Replica_IS_Reconfig"_test = [] { Cases().Deactivate_NI_Replica_IS_Reconfig(); };
    "StateMachine/TestStateMachine_DeactivateSuite/Deactivate_NI_Replica_SS_Reconfig"_test = [] { Cases().Deactivate_NI_Replica_SS_Reconfig(); };
};
}

    }
}

namespace RefreshConfiguration
{
    class TestStateMachine_RefreshConfiguration
    {
    protected:
        TestStateMachine_RefreshConfiguration() { expect(TestSetup()) << fatal; }
        bool TestSetup();
        ~TestStateMachine_RefreshConfiguration() { expect(TestCleanup()) << fatal; }
        bool TestCleanup();

        ScenarioTestHolderUPtr holder_;
    };

    bool TestStateMachine_RefreshConfiguration::TestSetup()
    {
        holder_ = ScenarioTestHolder::Create();
        return true;
    }

    bool TestStateMachine_RefreshConfiguration::TestCleanup()
    {
        holder_.reset();
        return true;
    }

    namespace StateMachine
    {

namespace TestStateMachine_RefreshConfigurationSuite
{
struct Cases : TestStateMachine_RefreshConfiguration
{
    void Deactivate_SI_Replica();
    void Deactivate_SwapPrimary_Sanity();
    void Deactivate_PSInBuild();
    void Activate_PSInBuild();
    void Activate_IS_Sanity();
    void Activate_SS_Sanity();
};

    void Cases::Deactivate_SI_Replica()
    {
        auto & test = holder_->Recreate();

        test.AddFT(L"SP1", L"O None 522/000/522 {411:1} 1:1 CM [S/N/I IB U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, L"SP1", L"522/522 {522:2} false [P/P RD U 2:2] [S/S RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 522/522/522 {522:2} 1:1 CM [S/S/I RD U N F 1:1] [P/P/P RD U N F 2:2]");
    }

    void Cases::Deactivate_SwapPrimary_Sanity()
    {
        auto & test = holder_->Recreate();
        test.AddFT(L"SP1", L"O None 000/000/411 2:1 CM [N/N/S RD U N F 2:1] [N/N/P RD U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(1, L"SP1", L"411/522 {411:0} false [P/S RD U 1:1 -1 0] [S/P RD U 2:1 -1 0]");

        test.ValidateFT(L"SP1", L"O None 411/522/522 {411:0} 2:1 CM [S/P/P RD U N F 2:1] [P/S/S RD U N F 1:1]");
    }

    void Cases::Deactivate_PSInBuild()
    {
        auto & test = holder_->Recreate();

        test.AddFT(L"SP1", L"O None 411/000/422 {411:0} 2:1 CM [P/N/I IB U N F 2:1] [S/N/S RD U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(1, L"SP1", L"411/422 {411:0} false [P/S RD U 2:1] [S/P RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 411/422/422 {411:0} 2:1 CM [P/S/I RD U N F 2:1] [S/P/P RD U N F 1:1]");
    }

    void Cases::Activate_PSInBuild()
    {
        auto & test = holder_->Recreate();

        test.AddFT(L"SP1", L"O None 411/422/422 {411:0} 2:1 CM [P/S/I RD U N F 2:1] [S/P/P RD U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(1, L"SP1", L"411/422 {411:0} [P/S RD U 2:1] [S/P RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 411/000/422 {411:0} 2:1 CM [P/N/S RD U RAP F 2:1] [S/N/P RD U N F 1:1]");

        test.ValidateRAPMessage<MessageType::UpdateConfiguration>(L"SP1");
        test.ValidateNoRAMessage(1);
    }

    void Cases::Activate_IS_Sanity()
    {
        auto & test = holder_->Recreate();
        test.AddFT(L"SP1", L"O None 000/000/411 2:1 CM [N/N/I IB U N F 2:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(1, L"SP1", L"411/412 {411:0} [I/S RD U 2:1] [P/P RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 411/000/412 {411:0} 2:1 CM [I/N/S RD U RAP F 2:1] [P/N/P RD U N F 1:1]");
    }

    void Cases::Activate_SS_Sanity()
    {
        auto & test = holder_->Recreate();

        test.AddFT(L"SP1", L"O None 411/412/412 2:1 CM [S/S/I IB U N F 2:1] [P/P/P RD U N F 1:1]");

        test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(1, L"SP1", L"411/412 {411:0} [S/S RD U 2:1] [P/P RD U 1:1]");

        test.ValidateFT(L"SP1", L"O None 411/000/412 2:1 CM [S/N/S RD U RAP F 2:1] [P/N/P RD U N F 1:1]");

        test.ValidateRAPMessage<MessageType::UpdateConfiguration>(L"SP1");
        test.ValidateNoRAMessage(1);
    }

static const boost::ut::suite<"StateMachine/TestStateMachine_RefreshConfigurationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_RefreshConfigurationSuite/Deactivate_SI_Replica"_test = [] { Cases().Deactivate_SI_Replica(); };
    "StateMachine/TestStateMachine_RefreshConfigurationSuite/Deactivate_SwapPrimary_Sanity"_test = [] { Cases().Deactivate_SwapPrimary_Sanity(); };
    "StateMachine/TestStateMachine_RefreshConfigurationSuite/Deactivate_PSInBuild"_test = [] { Cases().Deactivate_PSInBuild(); };
    "StateMachine/TestStateMachine_RefreshConfigurationSuite/Activate_PSInBuild"_test = [] { Cases().Activate_PSInBuild(); };
    "StateMachine/TestStateMachine_RefreshConfigurationSuite/Activate_IS_Sanity"_test = [] { Cases().Activate_IS_Sanity(); };
    "StateMachine/TestStateMachine_RefreshConfigurationSuite/Activate_SS_Sanity"_test = [] { Cases().Activate_SS_Sanity(); };
};
}

    }
}

namespace Regression
{
    class TestStateMachine_Regression : public StateMachineTestBase
    {
    protected:
        TestStateMachine_Regression() : StateMachineTestBase(static_cast<int>(UnitTestContext::Option::StubJobQueueManager)) {}
    };

    namespace StateMachine
    {

namespace TestStateMachine_RegressionSuite
{
struct Cases : TestStateMachine_Regression
{
    void AddReplica();
    void FMNotReachingTargetReplicaSetSizeAfterRebuild();
    void StaleActivateReplyShouldNotBeProcessed();
    void AddPrimaryIsProcessed_LowerEpoch_ReplicaDeleted();
    void CreateReplicaIsProcessed_LowerEpoch_ReplicaDeleted();
    void StaleUCReplyShouldNotResetUpdateReplicatorConfiguration();
    void RefreshConfigurationShouldTakeTheCorrectPC();
    void RefreshConfigurationShouldConsiderCCIfIncomingMessageHasNoPC();
    void DeactivateShouldNotHaveMultiplePrimaries();
    void DeactivateShouldNotHaveMultiplePrimaries2();
    void ActivateShouldClearConfiguration();
    void RefreshConfigurationIdleReplicaActivate();
    void DoReconfigurationShouldNotAddStaleReplicas();
    void SwapPrimaryActivateShouldNotSendLSN();
    void DeactivateShouldClearLocalPCIfItIsStale();
    void DeactivateShouldUpdateInstanceOfDownReplica();
    void PCRoleTest();
    void StaleDeactivateAfterUCFailure();
    void ReplicaDownShouldNotBeSentIfReplicaIsBeingDeleted();
};

    void Cases::AddReplica()
    {
        Test.AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

        Test.ProcessFMMessageAndDrain<MessageType::AddReplica>(L"SP1", L"000/411 [N/I IB U 2:1]");

        Test.ValidateFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/I IC U N F 2:1]");
    }

    void Cases::FMNotReachingTargetReplicaSetSizeAfterRebuild()
    {
        // Regression test for 2101495
        /*
        RA on node 40 : 130526528450753792 received NodeUpAck from FMM : NodeVersionInstance = 1.0.960.0 : __default__ : 0. IsNodeActivated = true.ActivationSequenceNumber = 0
        [ActivityId:a1352206 - 2188 - 4c5c - bc99 - b675ec12ab01 : 18729]


        RA on node 40 : 130526528450753792 ActivationStateChange.IsActivated = true.CurrentSequenceNumber = 0. IsFmm = true

        2014 - 8 - 16 08 : 54 : 05.497 RA.FT@00000000 - 0000 - 0000 - 0000 - 000000000001 3456 RA on node 40:130526528450753792 NodeUpAck
        [New] 00000000 - 0000 - 0000 - 0000 - 000000000001 Opening None 0 : 0 / 0 : 0 / 130526527380565876 : 200000007 130526527400716870 : 130526527400716871 7 3 0 | [RO N N 0] 0 0 0 0[0 / 40320] 2014 - 08 - 16 08 : 52 : 35.551
        N / N / P SB U N 0 0 0 40 : 130526528450753792 130526527400716870 : 130526527400716871 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 50 : 130526527441018768 130526527471323313 : 130526527471323313 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 60 : 130526527441331177 130526527471323314 : 130526527471323314 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 5 : 130526527484288660 130526527543648119 : 130526527543648119 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 10 : 130526527483820031 130526527543648120 : 130526527543648120 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 20 : 130526527483351403 130526527543648121 : 130526527543648121 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 30 : 130526527483047306 130526527543648122 : 130526527543648122 1.0 : 1.0 : 0 - 1 - 1
        [Old] 00000000 - 0000 - 0000 - 0000 - 000000000001 Down None 0 : 0 / 0 : 0 / 130526527380565876 : 200000007 130526527400716870 : 130526527400716870 7 3 0 | [N N N 0] 0 0 0 0  2014 - 08 - 16 08 : 52 : 35.551
        N / N / P SB D N 0 0 0 40 : 130526528450753792 130526527400716870 : 130526527400716870 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 50 : 130526527441018768 130526527471323313 : 130526527471323313 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 60 : 130526527441331177 130526527471323314 : 130526527471323314 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 5 : 130526527484288660 130526527543648119 : 130526527543648119 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 10 : 130526527483820031 130526527543648120 : 130526527543648120 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 20 : 130526527483351403 130526527543648121 : 130526527543648121 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 30 : 130526527483047306 130526527543648122 : 130526527543648122 1.0 : 1.0 : 0 - 1 - 1

        [Activity:NodeUpAck_FMM]

        RA on node 40 : 130526528450753792 ReplicaUpSender Fmm - initial replica list 1 items.
        (00000000 - 0000 - 0000 - 0000 - 000000000001)

        RA on node 40:130526528450753792 processed message StatefulServiceReopenReply :
        00000000 - 0000 - 0000 - 0000 - 000000000001 0 : 0 / 130526527380565876 : 200000007
        N / P SB U 40 : 130526528450753792 130526527400716870 : 130526527400716871 - 1 - 1 1.0 : 1.0 : 0
        EC : S_OK State : -
        [New] 00000000 - 0000 - 0000 - 0000 - 000000000001 Open None 0 : 0 / 0 : 0 / 130526527380565876 : 200000007 130526527400716870 : 130526527400716871 7 3 0 | [N N ReplicaUp 0] 0 0 0 0  2014 - 08 - 16 08 : 52 : 35.551
        N / N / P SB U N 0 0 0 40 : 130526528450753792 130526527400716870 : 130526527400716871 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 50 : 130526527441018768 130526527471323313 : 130526527471323313 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 60 : 130526527441331177 130526527471323314 : 130526527471323314 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 5 : 130526527484288660 130526527543648119 : 130526527543648119 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 10 : 130526527483820031 130526527543648120 : 130526527543648120 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 20 : 130526527483351403 130526527543648121 : 130526527543648121 1.0 : 1.0 : 0 - 1 - 1
        N / N / S RD U N 0 0 0 30 : 130526527483047306 130526527543648122 : 130526527543648122 1.0 : 1.0 : 0 - 1 - 1

        [Activity:a1352206 - 2188 - 4c5c - bc99 - b675ec12ab01 : 19161]


        RA on node 40:130526528450753792 processed message ReplicaCloseReply :
        00000000 - 0000 - 0000 - 0000 - 000000000001 0 : 0 / 130526527380565876 : 200000007
        N / N RD U 40 : 130526528450753792 130526527400716870 : 130526527400716871 - 1 - 1 0.0 : 0.0 : 0
        EC : S_OK State : D |
        [New] 00000000 - 0000 - 0000 - 0000 - 000000000001 Closed None 0 : 0 / 0 : 0 / 130526527380565876 : 200000007 130526527400716870 : 130526527400716871 7 3 0 | [N N N 1] 0 0 0 0  2014 - 08 - 16 08 : 52 : 35.551

        [Activity:a1352206 - 2188 - 4c5c - bc99 - b675ec12ab01 : 19467]


        RA on node 40:130526528450753792 sending message DeleteReplicaReply to FMM, body :
        00000000 - 0000 - 0000 - 0000 - 000000000001 0 : 0 / 130526527380565876 : 200000007 N / N DD D 40 : 130526528450753792 130526527400716870 : 130526527400716871 - 1 - 1 0.0 : 0.0 : 0
        EC : S_OK
        [Activity:a1352206 - 2188 - 4c5c - bc99 - b675ec12ab01

        */

        // Regression test for RDBug 2237778: LastReplicaUp does not complete for replicas that are dropped due to FM rebuild if the FM has forgotten about the replica

        /* GenerationUpdate if it causes a drop of the FM replica should mark that it has been processed for LastReplicaUp */
        Test.SetNodeUpAckProcessed(false, false);
        Test.SetFindServiceTypeRegistrationSuccess(L"FM");
        Test.UTContext.Config.PerNodeMinimumIntervalBetweenMessageToFM = TimeSpan::Zero;

        Test.AddFT(L"FM", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
        Test.DumpFT(L"FM");

        Test.ExecuteUpdateStateOnLfumLoad(L"FM");
        Test.DumpFT(L"FM");

        Test.ProcessNodeUpAckAndDrain(L"true 2", true);
        Test.DumpFT(L"FM");

        Test.RequestWorkAndDrain(Test.StateItemHelpers.ReplicaOpenRetryHelper);

        Test.ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(L"FM", L"000/411 [N/P SB U 1:2] Success");
        Test.DumpFT(L"FM");

        int initialProposedGeneration = 4, initialSendGeneration = 2, initialReceiveGeneration = 3;
        Test.GenerationStateHelper.SetGeneration(GenerationNumberSource::FM, 1, initialSendGeneration, initialReceiveGeneration, initialProposedGeneration);
        Test.GenerationStateHelper.SetGeneration(GenerationNumberSource::FMM, 1, initialSendGeneration, initialReceiveGeneration, initialProposedGeneration);

        Test.ProcessFMMessageAndDrain<MessageType::GenerationUpdate>(L"g:1:4,fm 633", CreateNodeInstanceEx(2, 1));
        Test.DumpFT(L"FM");

        Test.ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(L"FM", L"000/411 [N/P SB U 1:2] Success D");
        Test.DumpFT(L"FM");

        // in the original test a delete replica was received
        // just directly invoke delete        
        Test.ExecuteJobItemHandler<JobItemContextBase>(
            L"FM",
            [&](HandlerParameters & handlerParameters, JobItemContextBase &)
        {            
            handlerParameters.RA.CloseLocalReplica(handlerParameters, ReplicaCloseMode::Delete, ReconfigurationAgent::InvalidNode, ActivityDescription::Empty);
            return true;
        });

        Test.DrainJobQueues();
        Test.DumpFT(L"FM");

        Test.StateItemHelpers.LastReplicaUpHelper.ValidateToBeUploadedReplicaSetIsEmpty(*FailoverManagerId::Fmm);
    }

    void Cases::StaleActivateReplyShouldNotBeProcessed()
    {
        /*
            Regression Test: 1982577
            1. Swap primary gets cancelled because the new primary restarts and FM keeps it as SB
            2. Activate reply for P/S SB is delayed
            3. FM builds it as a secondary
            4. Old activate reply should not be processed
        */

        Test.AddFT(L"SP1", L"O Phase4_Activate 411/422/422 1:1 CM [S/P/P RD U N F 1:1] [P/S/S SB U RA F 2:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::ActivateReply>(2, L"SP1", L"000/422 [N/S SB U 2:1] Success");
        Test.DumpFT(L"SP1");

        Test.ProcessFMMessageAndDrain<MessageType::AddReplica>(L"SP1", L"000/422 [N/S IB U 2:1]");
        Test.DumpFT(L"SP1");

        // CreateReplicaReply
        Test.ProcessFMMessageAndDrain<MessageType::CreateReplicaReply>(L"SP1", L"422/422 [S/I IB U 2:1] Success");
        Test.DumpFT(L"SP1");

        // BuildIdle reply
        Test.ProcessRAPMessageAndDrain<MessageType::ReplicatorBuildIdleReplicaReply>(L"SP1", L"000/422 [N/P RD U 1:1] [N/I IB U 2:1] Success -");
        Test.DumpFT(L"SP1");

        // This message should be dropped
        Test.ProcessRemoteRAMessageAndDrain<MessageType::ActivateReply>(2, L"SP1", L"000/422 [N/S SB U 2:1] Success");
        Test.ValidateFT(L"SP1", L"O None 000/000/422 1:1 CM [N/N/P RD U N F 1:1] [N/N/S IB U RA A 2:1]");
    }

    void Cases::AddPrimaryIsProcessed_LowerEpoch_ReplicaDeleted()
    {
        // Regression test: 1227380
        Test.AddFT(L"SP1", L"C None 000/000/633 1:1 PL");

        Test.ProcessFMMessageAndDrain<MessageType::AddPrimary>(L"SP1", L"411/422 [N/P IB U 1:1:2:2]");

        Test.ValidateFT(L"SP1", L"O None 411/000/422 2:2 S [N/N/P IC U N F 1:1:2:2]");
    }

    void Cases::CreateReplicaIsProcessed_LowerEpoch_ReplicaDeleted()
    {
        Test.AddFT(L"SP1", L"C None 000/000/522 1:1 PL");

        Test.ProcessFMMessageAndDrain<MessageType::CreateReplica>(L"SP1", L"000/411 [N/I IB U 1:1:2:2]");

        Test.ValidateFT(L"SP1", L"O None 000/000/411 2:2 S [N/N/I IC U N F 1:1:2:2]");
    }

    void Cases::StaleUCReplyShouldNotResetUpdateReplicatorConfiguration()
    {
        Test.AddFT(L"SP1", L"O Phase4_Activate 411/412/412 1:1 CMB [P/P/P RD U RAP F 1:1] [S/S/S RD U N F 2:1] [S/S/S RD U N F 3:1]");

        Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/412 [P/P RD U 1:1] [P/P RD U 1:1] [S/S IB U 2:1] [S/S RD U 3:1] Success ER");

        // The bug was that the S/S IB would be treated as the replicator config being updated
        Test.ValidateFT(L"SP1", L"O Phase4_Activate 411/412/412 1:1 CMB [P/P/P RD U N F 1:1] [S/S/S RD U N F 2:1] [S/S/S RD U N F 3:1]");

        // Subsequent retry should complete the reconfig
        Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/412 [P/P RD U 1:1] [P/P RD U 1:1] [S/S RD U 2:1] [S/S RD U 3:1] Success ER");
        Test.ValidateFT(L"SP1", L"O None 000/000/412 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/S RD U N F 3:1]");
    }

    void Cases::RefreshConfigurationShouldTakeTheCorrectPC()
    {

        /*
            1. Replica set is stable
            2. FM starts reconfig from 20006/30007
            [P/I 40 D] [S/S 20] [S/P 60] [S/S 10] [S/S 30]
            3. This reconfiguration completes on node 30. Node 30 state is:
            0000/30007 [N/S 20] [N/P 60] [N/S 10] [N/S 30]
            4. 60 goes down before the reconfiguration is fully completed.
            FM starts reconfiguraiton from 20006/30007
            [P/I 40 D] [S/P 20] [S/S 60 D] [S/S 10] [S/S 30]
            this reconfiguration completes catchup and then enters phase3 deactivate
            On node 30, deactivate is processed as below

            RA on node 30:130735978923460755 processed message Deactivate:
            00000000-0000-0000-0000-000000000001 130735978993505201:200000006/130735978993505201:400000008 1
            S/P RD U 20:130735978920767698 130735979042260037:130735979042260037 115 178 1.0:1.0:0
            P/I RD D 40:130735978924413265 130735979027942524:130735979027942524 -1 -1 1.0:1.0:0
            S/S RD D 60:130735978926921169 130735979042260038:130735979042260038 -1 -1 1.0:1.0:0
            S/S RD U 10:130735978920298889 130735979846624064:130735979846624064 118 178 1.0:1.0:0
            S/S RD U 30:130735978923460755 130735979846624065:130735979846624065 119 178 1.0:1.0:0
            0
            [New] 00000000-0000-0000-0000-000000000001 Available None 130735978993505201:300000007/130735978993505201:400000008/130735978993505201:400000008 130735979846624065:130735979846624065 5 3 1 | [N N N 0] 0 0 0 0  [130735978993505201:400000008] 2015-04-15 18:59:44.724
            S/S/S RD U N 0 0 0 30:130735978923460755 130735979846624065:130735979846624065 1.0:1.0:0 -1 -1 0:0
            S/P/P RD U N 0 0 0 20:130735978920767698 130735979042260037:130735979042260037 1.0:1.0:0 -1 -1 0:0
            P/S/S RD D N 0 0 0 60:130735978926921169 130735979042260038:130735979042260038 1.0:1.0:0 -1 -1 0:0
            S/S/S RD U N 0 0 0 10:130735978920298889 130735979846624064:130735979846624064 1.0:1.0:0 -1 -1 0:0
            P/I/I RD D N 0 0 0 40:130735978924413265 130735979027942524:130735979027942524 1.0:1.0:0 -1 -1 0:0
            [Old] 00000000-0000-0000-0000-000000000001 Available None 0:0/0:0/130735978993505201:300000007 130735979846624065:130735979846624065 5 3 1 | [N N N 0] 0 0 0 0  [0:0] 2015-04-15 18:59:44.724
            N/N/S RD U N 0 0 0 30:130735978923460755 130735979846624065:130735979846624065 1.0:1.0:0 -1 -1 0:0
            N/N/S RD U N 0 0 0 20:130735978920767698 130735979042260037:130735979042260037 1.0:1.0:0 -1 -1 0:0
            N/N/P RD U N 0 0 0 60:130735978926921169 130735979042260038:130735979042260038 1.0:1.0:0 -1 -1 0:0
            N/N/S RD U N 0 0 0 10:130735978920298889 130735979846624064:130735979846624064 1.0:1.0:0 -1 -1 0:0

            [Activity: 2f678d90-70ed-4f3c-bb8a-a878b837c47a:37042]
        */
        Test.AddFT(L"SP1", L"O None 000/000/422 3:1 CM [N/N/S RD U N F 3:1] [N/N/S RD U N F 2:1] [N/N/P RD U N F 6:1] [N/N/S RD U N F 1:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, L"SP1", L"311/533 {533:0} false [S/P RD U 2:1] [P/I RD D 4:1] [S/S RD D 6:1] [S/S RD U 1:1] [S/S RD U 3:1]");

        Test.DumpFT(L"SP1");

        Test.ValidateFT(L"SP1", L"O None 311/533/533 3:1 CM [S/S/S RD U N F 3:1] [S/P/P RD U N F 2:1] [P/I/I RD D N F 4:1] [S/S/S RD D N F 6:1] [S/S/S RD U N F 1:1]");
    }

    void Cases::RefreshConfigurationShouldConsiderCCIfIncomingMessageHasNoPC()
    {
        /*
        1. Node has an older epoch 2f00056 and comes up. 
           RA on node 190:130931340076428050 NodeUpAck
	            [New] 983904a4-8125-45c1-aa72-db5cf65bbe39 Opening None 0:0/0:0/130931160133391274:2f00000056 130931160133391274:2f0000004e:0 130931295494215883:130931295494215885 5 5 0 | [RO N N 0] 0 0 0  2015-11-27 21:40:07.892
	            N/N/S SB U N 0 0 0 190:130931340076428050 130931295494215883:130931295494215885 1.0:1.0:0 -1 -1 0:0:-1
	            N/N/P RD U N 0 0 0 1b0:130931157572761370 130931275016069619:130931275016069620 1.0:1.0:0 -1 -1 0:0:-1
	            N/N/S RD U N 0 0 0 70:130931157572917596 130931160160395009:130931160160395010 1.0:1.0:0 -1 -1 0:0:-1
	            N/N/S RD U N 0 0 0 160:130931316318548242 130931266543090407:130931266543090410 1.0:1.0:0 -1 -1 0:0:-1
	            N/N/S RD U N 0 0 0 1f0:130931325607357039 130931328124007739:130931328124007739 1.0:1.0:0 -1 -1 0:0:-1
        
        2. Primary performs the following reconfig in which 190 is down
            RA on node 1b0:130931157572761370 processed message DoReconfiguration:
            983904a4-8125-45c1-aa72-db5cf65bbe39 130931160133391274:2f00000056/130931160133391274:2f00000057 0
            I/S RD U 120:130931328202206911 130931295494215882:130931295494215885 -1 -1 1.0:1.0:0
            S/S RD U 70:130931157572917596 130931160160395009:130931160160395010 -1 -1 1.0:1.0:0
            P/P RD U 1b0:130931157572761370 130931275016069619:130931275016069620 -1 -1 1.0:1.0:0
            S/I RD D 160:130931316318548242 130931266543090407:130931266543090410 -1 -1 1.0:1.0:0
            S/S RD D 190:130931325365675419 130931295494215883:130931295494215884 -1 -1 1.0:1.0:0
            S/S RD D 1f0:130931325607357039 130931328124007739:130931328124007739 -1 -1 1.0:1.0:0

            [New] 983904a4-8125-45c1-aa72-db5cf65bbe39 Available Phase3_Deactivate 130931160133391274:2f00000056/130931160133391274:2f00000057/130931160133391274:2f00000057 130931160133391274:2f0000004e:0 130931275016069619:130931275016069620 5 5 0 | [N N N 0] 0 0 0  2015-11-27 21:39:51.131
            P/P/P RD U N 0 0 0 1b0:130931157572761370 130931275016069619:130931275016069620 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD U N 0 0 0 70:130931157572917596 130931160160395009:130931160160395010 1.0:1.0:0 -1 -1 0:0:-1
            S/I/I RD D RA 0 0 0 160:130931316318548242 130931266543090407:130931266543090410 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD D RA 0 0 0 190:130931325365675419 130931295494215883:130931295494215884 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD D RA 0 0 0 1f0:130931325607357039 130931328124007739:130931328124007739 1.0:1.0:0 -1 -1 0:0:-1
            I/S/S RD U N 0 0 0 120:130931328202206911 130931295494215882:130931295494215885 1.0:1.0:0 -1 -1 0:0:-1


        2. Primary has moved on to epoch 2f00057 where it removed a down replica from 160 its view.
                [New] 983904a4-8125-45c1-aa72-db5cf65bbe39 Available None 0:0/0:0/130931160133391274:2f00000057 130931160133391274:2f0000004e:0 130931275016069619:130931275016069620 5 5 0 | [N N N 0] 0 0 0  2015-11-27 21:40:13.051
                N/N/P RD U N 0 0 0 1b0:130931157572761370 130931275016069619:130931275016069620 1.0:1.0:0 -1 -1 0:0:-1
                N/N/S RD U N 0 0 0 70:130931157572917596 130931160160395009:130931160160395010 1.0:1.0:0 -1 -1 0:0:-1
                N/N/S RD D N 0 0 0 190:130931325365675419 130931295494215883:130931295494215884 1.0:1.0:0 -1 -1 0:0:-1
                N/N/S SB U N 0 0 0 1f0:130931340062713476 130931328124007739:130931328124007740 1.0:1.0:0 -1 -1 0:0:-1
                N/N/S RD U N 0 0 0 120:130931328202206911 130931295494215882:130931295494215885 1.0:1.0:0 -1 -1 0:0:-1

        3. FM now performs AddSecondary and replica on 190 receives the following
                RA on node 190:130931340076428050 processed message Activate:
                983904a4-8125-45c1-aa72-db5cf65bbe39 0:0/130931160133391274:2f00000057 0
                N/P RD U 1b0:130931157572761370 130931275016069619:130931275016069620 -1 -1 1.0:1.0:0
                N/S RD U 70:130931157572917596 130931160160395009:130931160160395010 -1 -1 1.0:1.0:0
                N/S RD U 190:130931340076428050 130931295494215883:130931295494215885 -1 -1 1.0:1.0:0
                N/S RD U 1f0:130931340062713476 130931328124007739:130931328124007740 -1 -1 1.0:1.0:0
                N/S RD U 120:130931328202206911 130931295494215882:130931295494215885 -1 -1 1.0:1.0:0
                130931160133391274:2f0000004e:0
                [New] 983904a4-8125-45c1-aa72-db5cf65bbe39 Available None 130931160133391274:2f00000056/0:0/130931160133391274:2f00000057 130931160133391274:2f0000004e:0 130931295494215883:130931295494215885 5 5 0 | [N N N 0] 0 0 0  2015-11-27 21:40:07.892
                I/N/S RD U RAP 0 0 0 190:130931340076428050 130931295494215883:130931295494215885 1.0:1.0:0 -1 -1 0:0:-1
                P/N/P RD U N 0 0 0 1b0:130931157572761370 130931275016069619:130931275016069620 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 70:130931157572917596 130931160160395009:130931160160395010 1.0:1.0:0 -1 -1 0:0:-1
                S/N/N RD U N 0 0 0 160:130931316318548242 130931266543090407:130931266543090410 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 1f0:130931340062713476 130931328124007739:130931328124007740 1.0:1.0:0 -1 -1 0:0:-1
                [Old] 983904a4-8125-45c1-aa72-db5cf65bbe39 Available None 130931160133391274:2f00000056/0:0/130931160133391274:2f00000057 130931160133391274:2f0000004e:0 130931295494215883:130931295494215885 5 5 0 | [N N N 0] 0 0 0  2015-11-27 21:40:07.892
                S/N/I IB U N 0 0 0 190:130931340076428050 130931295494215883:130931295494215885 1.0:1.0:0 -1 -1 0:0:-1
                P/N/P RD U N 0 0 0 1b0:130931157572761370 130931275016069619:130931275016069620 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 70:130931157572917596 130931160160395009:130931160160395010 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 160:130931316318548242 130931266543090407:130931266543090410 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 1f0:130931325607357039 130931328124007739:130931328124007739 1.0:1.0:0 -1 -1 0:0:-1

                [Activity: c3c40ddc-6110-4021-a7da-7a0c22863b2f:4344102]

        In the above state transition the replica has pc 2f0056 and the incoming message has cc 2f00057. It should update its cc to include the replica on node 

        */
        // 1b0 - 1, 190 - 2, 70 - 3, 160 - 4, 1f0 -> 5, 120 - 6

        Test.AddFT(L"SP1", L"O None 411/000/412 2:1 CM [S/N/I IB U N F 2:1] [P/N/P RD U N F 1:1] [S/N/S RD U N F 3:1] [S/N/S RD U N F 4:1] [S/N/S RD U N F 5:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(1, L"SP1", L"000/412 {411:1} [N/P RD U 1:1] [N/S RD U 3:1] [N/S RD U 2:1] [N/S RD U 5:1] [N/S RD U 6:1]");

        Test.ValidateFT(L"SP1", L"O None 412/000/412 2:1 CM (sender:1) [S/N/S RD U RAP F 2:1] [P/N/P RD U N F 1:1] [S/N/S RD U N F 3:1] [S/N/S RD U N F 5:1] [S/N/S RD U N F 6:1]");
    }

    void Cases::DeactivateShouldNotHaveMultiplePrimaries()
    {
        //00000000 - 0000 - 0000 - 0000 - 000000000001 130853853049714047:200000006 / 130853853049714047 : 400000008 1
        //    S / P RD U 30 : 130853852887320265 130853854030623385 : 130853854030623385 128 185 1.0 : 1.0 : 0
        //    P / I RD D 40 : 130853852887947382 130853853055718382 : 130853853055718382 - 1 - 1 1.0 : 1.0 : 0
        //    S / S RD U 20 : 130853852886194671 130853853119387457 : 130853853119387457 122 185 1.0 : 1.0 : 0
        //    S / S RD D 60 : 130853852895569512 130853853119387458 : 130853853119387458 - 1 - 1 1.0 : 1.0 : 0
        //    S / S RD U 10 : 130853852883520432 130853854030623384 : 130853854030623384 128 185 1.0 : 1.0 : 0
        //    0 130853853049714047 : 400000008 : 185
        //    [New] 00000000 - 0000 - 0000 - 0000 - 000000000001 Available None 130853853049714047 : 300000007 / 130853853049714047 : 400000008 / 130853853049714047 : 400000008 130853853049714047 : 400000008 : 185 130853853119387457 : 130853853119387457 5 3 1 | [N N N 0] 0 0 0  2015 - 08 - 30 05 : 15 : 12.174
        //    S / S / S RD U N 0 0 0 20 : 130853852886194671 130853853119387457 : 130853853119387457 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    P / S / S RD D N 0 0 0 60 : 130853852895569512 130853853119387458 : 130853853119387458 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    S / P / P RD U N 0 0 0 30 : 130853852887320265 130853854030623385 : 130853854030623385 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    S / S / S RD U N 0 0 0 10 : 130853852883520432 130853854030623384 : 130853854030623384 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    P / I / I RD D N 0 0 0 40 : 130853852887947382 130853853055718382 : 130853853055718382 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    [Old] 00000000 - 0000 - 0000 - 0000 - 000000000001 Available None 130853853049714047 : 300000007 / 0 : 0 / 130853853049714047 : 400000008 130853853049714047 : 300000007 : 185 130853853119387457 : 130853853119387457 5 3 1 | [N N N 0] 0 0 0  2015 - 08 - 30 05 : 15 : 12.174
        //    S / N / S RD U N 0 0 0 20 : 130853852886194671 130853853119387457 : 130853853119387457 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    P / N / P RD U N 0 0 0 60 : 130853852895569512 130853853119387458 : 130853853119387458 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    S / N / S RD U N 0 0 0 30 : 130853852887320265 130853854030623385 : 130853854030623385 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1
        //    S / N / S RD U N 0 0 0 10 : 130853852883520432 130853854030623384 : 130853854030623384 1.0 : 1.0 : 0 - 1 - 1 0 : 0 : -1

        Test.AddFT(L"SP1", L"O None 533/000/644 2:1 CM [S/N/S RD U N F 2:1] [P/N/P RD U N F 6:1] [S/N/S RD U N F 3:1] [S/N/S RD U N F 1:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(3, L"SP1", L"422/644 {422:0} false [S/P RD U 3:1] [P/I RD D 4:1] [S/S RD U 2:1] [S/S RD U 6:1] [S/S RD U 1:1]");

        Test.DumpFT(L"SP1");

        Test.ValidateFT(L"SP1", L"O None 422/644/644 2:1 CM [S/S/S RD U N F 2:1] [S/P/P RD U N F 3:1] [P/I/I RD D N F 4:1] [S/S/S RD U N F 6:1] [S/S/S RD U N F 1:1]");
    }

    void Cases::DeactivateShouldNotHaveMultiplePrimaries2()
    {
        /*
        RA on node 500:130883124622673835 start processing message GetLSN [d44830e2-b145-479d-8e67-e6e375b06623:20347] with body 
	        2109b6db-7cea-4335-83c0-80865f3338de 130883124359825645:200000004/130883124359825645:400000006 0 
	        N/N RD U 500:130883124622673835 130883124378289413:130883124378289414 -1 -1 0.0:0.0:0
	        fabric:/test:TestPersistedStoreServiceType@ (1.0:1.0:0) [1]/3/1 SP 130883124359694254:0 05.000 Infinite 7:0:00:00.000 ()  0 () 1 () false FT: 
	        [New] 2109b6db-7cea-4335-83c0-80865f3338de Open None 130883124359825645:300000005/0:0/130883124359825645:400000006 130883124359825645:300000005:0 130883124378289413:130883124378289414 3 1 0 | [N N N 0] 0 0 0  2015-10-03 02:21:03.201
	        P/N/P SB U N 0 0 0 500:130883124622673835 130883124378289413:130883124378289414 1.0:1.0:0 -1 -1 0:0:-1
	        S/N/S RD U N 0 0 0 400:130883124207209111 130883124378289412:130883124378289412 1.0:1.0:0 -1 -1 0:0:-1
	        [Old] 2109b6db-7cea-4335-83c0-80865f3338de Open None 0:0/0:0/130883124359825645:300000005 130883124359825645:300000005:0 130883124378289413:130883124378289414 3 1 0 | [N N N 0] 0 0 0  2015-10-03 02:21:03.201
	        N/N/P SB U N 0 0 0 500:130883124622673835 130883124378289413:130883124378289414 1.0:1.0:0 -1 -1 0:0:-1
	        N/N/S RD U N 0 0 0 400:130883124207209111 130883124378289412:130883124378289412 1.0:1.0:0 -1 -1 0:0:-1
	

        RA on node 500:130883124622673835 start processing message CreateReplica [d44830e2-b145-479d-8e67-e6e375b06623:20439] with body 
	        2109b6db-7cea-4335-83c0-80865f3338de 130883124359825645:200000004/130883124359825645:400000006 0 
	        S/S IB U 500:130883124622673835 130883124378289413:130883124378289414 0 0 1.0:1.0:0
	        fabric:/test:TestPersistedStoreServiceType@ (1.0:1.0:0) [1]/3/1 SP 130883124359694254:0 05.000 Infinite 7:0:00:00.000 ()  0 () 1 () false 130883124359825645:300000005:0 FT: 
	        [New] 2109b6db-7cea-4335-83c0-80865f3338de Opening None 130883124359825645:300000005/0:0/130883124359825645:400000006 130883124359825645:300000005:0 130883124378289413:130883124378289414 3 1 0 | [CR N N 0] 0 0 0  2015-10-03 02:21:03.201
	        P/N/I IC U N 0 0 0 500:130883124622673835 130883124378289413:130883124378289414 1.0:1.0:0 -1 -1 0:0:-1
	        S/N/S RD U N 0 0 0 400:130883124207209111 130883124378289412:130883124378289412 1.0:1.0:0 -1 -1 0:0:-1
	        [Old] 2109b6db-7cea-4335-83c0-80865f3338de Open None 130883124359825645:300000005/0:0/130883124359825645:400000006 130883124359825645:300000005:0 130883124378289413:130883124378289414 3 1 0 | [N N N 0] 0 0 0  2015-10-03 02:21:03.201
	        P/N/P SB U N 0 0 0 500:130883124622673835 130883124378289413:130883124378289414 1.0:1.0:0 -1 -1 0:0:-1
	        S/N/S RD U N 0 0 0 400:130883124207209111 130883124378289412:130883124378289412 1.0:1.0:0 -1 -1 0:0:-1
	


        RA on node 500:130883124622673835 start processing message Deactivate [d44830e2-b145-479d-8e67-e6e375b06623:22043] with body 
	        2109b6db-7cea-4335-83c0-80865f3338de 130883124359825645:200000004/130883124359825645:400000006 0 
	        S/P RD U 400:130883124207209111 130883124378289412:130883124378289412 0 0 1.0:1.0:0
	        P/I RD D 600:130883124207334705 130883124368280451:130883124368280451 -1 -1 1.0:1.0:0
	        S/S RD U 500:130883124622673835 130883124378289413:130883124378289414 0 0 1.0:1.0:0
	        0 130883124359825645:300000005:0 FT: 
	        [New] 2109b6db-7cea-4335-83c0-80865f3338de Available None 130883124359825645:300000005/130883124359825645:400000006/130883124359825645:400000006 130883124359825645:300000005:0 130883124378289413:130883124378289414 3 1 0 | [N N N 0] 0 0 0  2015-10-03 02:21:03.201
	        P/S/I RD U N 0 0 0 500:130883124622673835 130883124378289413:130883124378289414 1.0:1.0:0 -1 -1 0:0:-1
	        S/P/P RD U N 0 0 0 400:130883124207209111 130883124378289412:130883124378289412 1.0:1.0:0 -1 -1 0:0:-1
	        P/I/I RD D N 0 0 0 600:130883124207334705 130883124368280451:130883124368280451 1.0:1.0:0 -1 -1 0:0:-1
	        [Old] 2109b6db-7cea-4335-83c0-80865f3338de Available None 130883124359825645:300000005/0:0/130883124359825645:400000006 130883124359825645:300000005:0 130883124378289413:130883124378289414 3 1 0 | [N N N 0] 0 0 0  2015-10-03 02:21:03.201
	        P/N/I IB U N 0 0 0 500:130883124622673835 130883124378289413:130883124378289414 1.0:1.0:0 -1 -1 0:0:-1
	        S/N/S RD U N 0 0 0 400:130883124207209111 130883124378289412:130883124378289412 1.0:1.0:0 -1 -1 0:0:-1
	    */

        Test.AddFT(L"SP1", L"O None 533/000/644 500:1 CM [P/N/I IB U N F 500:1] [S/N/S RD U N F 400:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(3, L"SP1", L"422/644 {422:0} false [S/P RD U 400:1] [P/I RD D 600:1] [S/S RD U 500:1]");

        Test.DumpFT(L"SP1");

        Test.ValidateFT(L"SP1", L"O None 422/644/644 500:1 CM [S/S/I RD U N F 500:1] [S/P/P RD U N F 400:1] [P/I/I RD D N F 600:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(3, L"SP1", L"422/644 {422:0} [S/P RD U 400:1] [P/I RD D 600:1] [S/S RD U 500:1]");

        Test.DumpFT(L"SP1");
    }

    void Cases::ActivateShouldClearConfiguration()
    {
        /*
            2015-12-2 18:40:28.850	RA.FT@0f8ec1f5-4b86-471b-94fa-bb866426f3d5	6712	RA on node 100:130935511391433044 processed message ReplicaOpenReply:
            0f8ec1f5-4b86-471b-94fa-bb866426f3d5 130935550940751528:1100000088/130935550940751528:130000008c
            S/I IB U 100:130935511391433044 130935551047647995:130935551047647996 -1 -1 1.0:1.0:0
            State: - EC: S_OK:''
            [New] 0f8ec1f5-4b86-471b-94fa-bb866426f3d5 Available None 130935550940751528:1100000088/0:0/130935550940751528:130000008c 130935550940751528:1100000087:31626 130935551047647995:130935551047647996 5 1 0 | [N N N 0] 0 0 0  2015-12-02 18:40:16.619
            S/N/I IB U N 0 0 0 100:130935511391433044 130935551047647995:130935551047647996 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 10:130935550599465377 130935495840300056:130935495840300058 1.0:1.0:0 -1 -1 0:0:-1
            P/N/P RD D N 0 0 0 70:130935476462446278 130935532129893072:130935532129893073 1.0:1.0:0 -1 -1 0:0:-1

            [Activity: ad18004e-53a1-41fa-88c4-cde17047015a:11693470]

            2015-12-2 18:40:28.897	RA.FT@0f8ec1f5-4b86-471b-94fa-bb866426f3d5	1924	RA on node 90:130935542867603363 processed message ReplicatorBuildIdleReplicaReply:
            0f8ec1f5-4b86-471b-94fa-bb866426f3d5 130935550940751528:130000008b/130935550940751528:130000008c
            P/P RD U 90:130935542867603363 130935542969209766:130935542969209767 -1 -1 1.0:1.0:0
            S/I IB U 100:130935511391433044 130935551047647995:130935551047647996 -1 -1 1.0:1.0:0
            State: - EC: S_OK:''
            [New] 0f8ec1f5-4b86-471b-94fa-bb866426f3d5 Available Phase4_Activate 130935550940751528:130000008b/130935550940751528:130000008c/130935550940751528:130000008c 130935550940751528:130000008b:31660 130935542969209766:130935542969209767 5 1 0 | [N N N 0] 0 0 0  2015-12-02 18:40:28.819
            P/P/P RD U RAP 0 0 0 90:130935542867603363 130935542969209766:130935542969209767 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD U RA 0 0 0 10:130935550599465377 130935495840300056:130935495840300058 1.0:1.0:0 -1 -1 0:0:-1
            S/I/I RD D N 0 0 0 70:130935476462446278 130935532129893072:130935532129893074 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S IB U RA 0 1 0 100:130935511391433044 130935551047647995:130935551047647996 1.0:1.0:0 -1 -1 0:0:-1

            [Activity: ad18004e-53a1-41fa-88c4-cde17047015a:11693567]

            2015-12-2 18:40:28.913	RA.FT@0f8ec1f5-4b86-471b-94fa-bb866426f3d5	6712	RA on node 100:130935511391433044 processed message Activate:
            0f8ec1f5-4b86-471b-94fa-bb866426f3d5 130935550940751528:130000008b/130935550940751528:130000008c 0
            P/P RD U 90:130935542867603363 130935542969209766:130935542969209767 -1 -1 1.0:1.0:0
            S/S RD U 10:130935550599465377 130935495840300056:130935495840300058 -1 -1 1.0:1.0:0
            S/I RD D 70:130935476462446278 130935532129893072:130935532129893074 -1 -1 1.0:1.0:0
            S/S RD U 100:130935511391433044 130935551047647995:130935551047647996 -1 -1 1.0:1.0:0
            130935550940751528:130000008b:31660
            [New] 0f8ec1f5-4b86-471b-94fa-bb866426f3d5 Available None 130935550940751528:1100000088/0:0/130935550940751528:130000008c 130935550940751528:130000008b:31660 130935551047647995:130935551047647996 5 1 0 | [N N N 0] 0 0 0  2015-12-02 18:40:16.619
            I/N/S RD U RAP 0 0 0 100:130935511391433044 130935551047647995:130935551047647996 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 10:130935550599465377 130935495840300056:130935495840300058 1.0:1.0:0 -1 -1 0:0:-1
            P/N/I RD D N 0 0 0 70:130935476462446278 130935532129893072:130935532129893073 1.0:1.0:0 -1 -1 0:0:-1
            P/N/P RD U N 0 0 0 90:130935542867603363 130935542969209766:130935542969209767 1.0:1.0:0 -1 -1 0:0:-1

        [Activity: ad18004e-53a1-41fa-88c4-cde17047015a:11693639]

        Problematic state transition:
            0f8ec1f5-4b86-471b-94fa-bb866426f3d5 130935550940751528:130000008b/130935550940751528:130000008c 0
            P/P RD U 90:130935542867603363 130935542969209766:130935542969209767 -1 -1 1.0:1.0:0
            S/S RD U 10:130935550599465377 130935495840300056:130935495840300058 -1 -1 1.0:1.0:0
            S/I RD D 70:130935476462446278 130935532129893072:130935532129893074 -1 -1 1.0:1.0:0
            S/S RD U 100:130935511391433044 130935551047647995:130935551047647996 -1 -1 1.0:1.0:0
            130935550940751528:130000008b:31660
            [New] 0f8ec1f5-4b86-471b-94fa-bb866426f3d5 Available None 130935550940751528:1100000088/0:0/130935550940751528:130000008c 130935550940751528:130000008b:31660 130935551047647995:130935551047647996 5 1 0 | [N N N 0] 0 0 0  2015-12-02 18:40:16.619
            I/N/S RD U RAP 0 0 0 100:130935511391433044 130935551047647995:130935551047647996 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 10:130935550599465377 130935495840300056:130935495840300058 1.0:1.0:0 -1 -1 0:0:-1
            P/N/I RD D N 0 0 0 70:130935476462446278 130935532129893072:130935532129893073 1.0:1.0:0 -1 -1 0:0:-1
            P/N/P RD U N 0 0 0 90:130935542867603363 130935542969209766:130935542969209767 1.0:1.0:0 -1 -1 0:0:-1

            [Old] 0f8ec1f5-4b86-471b-94fa-bb866426f3d5 Available None 130935550940751528:1100000088/0:0/130935550940751528:130000008c 130935550940751528:1100000087:31626 130935551047647995:130935551047647996 5 1 0 | [N N N 0] 0 0 0  2015-12-02 18:40:16.619
            S/N/I IB U N 0 0 0 100:130935511391433044 130935551047647995:130935551047647996 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 10:130935550599465377 130935495840300056:130935495840300058 1.0:1.0:0 -1 -1 0:0:-1
            P/N/P RD D N 0 0 0 70:130935476462446278 130935532129893072:130935532129893073 1.0:1.0:0 -1 -1 0:0:-1

        90 - 1, 100 - 2, 10 - 3, 70 - 4
        */
        
        Test.AddFT(L"SP1", L"O None 411/000/433 2:1 CM [S/N/I IB U N F 2:1] [S/N/S RD U N F 3:1] [P/N/P RD D N F 4:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(1, L"SP1", L"432/433 {411:0} [P/P RD U 1:1] [S/S RD U 3:1] [S/I RD D 4:1] [S/S RD U 2:1]");

        Test.ValidateFT(L"SP1", L"O None 432/000/433 2:1 CM (sender:1) [S/N/S RD U RAP F 2:1] [P/N/P RD U N F 1:1] [S/N/S RD U N F 3:1] [S/N/I RD D N F 4:1]");
    }

    void Cases::RefreshConfigurationIdleReplicaActivate()
    {
        /*
            1. Initial state = 0/e0 [N/P] [N/S] [N/I]
            2. FM starts e0/e1 [P/P] [S/S] [I/S] N
            3. Prior to activate P goes down
            4. e0/e2 [P/S D] [S/P] [I/S]
            5. Idle replica now receives Activate with P down. Idle has e2 as CC as it was updated as part of get lsn
        
        */
        Test.AddFT(L"SP1", L"O None 000/000/533 3:1 CM [N/N/I IB U N F 3:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(2, L"SP1", L"412/533 {533:0} [P/S RD D 1:1] [S/P RD U 2:1] [I/S RD U 3:1]");

        Test.DumpFT(L"SP1");
        
        Test.ValidateFT(L"SP1", L"O None 412/000/533 3:1 CM (sender:2) [I/N/S RD U RAP F 3:1] [P/N/S RD D N F 1:1] [S/N/P RD U N F 2:1]");
    }

    void Cases::DoReconfigurationShouldNotAddStaleReplicas()
    {
        /*
        RA on node 3:130889044646747151 processed message DoReconfiguration:
        25d76252-8d2c-47fa-a881-55ca8ec4f711 130889068815603003:9700000204/130889068815603003:9a00000207 2 
        S/S DD D 4:130889061546470616 130889068909595934:130889068909595934 -1 -1 1.0:1.0:0
        S/S RD U 5:130888816934241309 130889068843407857:130889068843407857 -1 -1 1.0:1.0:0
        P/N DD D 2:130889057268717867 130889068843407856:130889068843407856 -1 -1 1.0:1.0:0
        S/S DD D 1:130889057276011610 130889068909595932:130889068909595932 -1 -1 1.0:1.0:0
        S/P RD U 3:130889044646747151 130889068909595933:130889068909595933 -1 -1 1.0:1.0:0
 
        [New] 25d76252-8d2c-47fa-a881-55ca8ec4f711 Available Phase1_GetLSN 130889068815603003:9800000205/0:0/130889068815603003:9a00000207 130889068815603003:9800000205:49 130889068909595933:130889068909595933 5 1 2 | [N N N 0] 0 0 0  2015-10-09 23:28:43.096
        S/N/P RD U RAP 0 0 0 3:130889044646747151 130889068909595933:130889068909595933 1.0:1.0:0 -1 -1 0:0:-1
        S/N/S DD D N 0 0 0 4:130889061546470616 130889068909595934:130889068909595934 1.0:1.0:0 -1 -1 0:0:-1
        S/N/S RD U RA 0 0 0 5:130888816934241309 130889068843407857:130889068843407857 1.0:1.0:0 -1 -1 0:0:-1
        P/N/N DD D N 0 0 0 2:130889057268717867 130889068843407856:130889068843407856 1.0:1.0:0 -1 -1 0:0:-1
        S/N/S DD D N 0 0 0 1:130889057276011610 130889068909595932:130889068909595932 1.0:1.0:0 -1 -1 0:0:-1
 
        [Old] 25d76252-8d2c-47fa-a881-55ca8ec4f711 Available None 130889068815603003:9800000205/0:0/130889068815603003:9900000206 130889068815603003:9800000205:49 130889068909595933:130889068909595933 5 1 2 | [N N N 0] 0 0 0  2015-10-09 23:27:23.609
        S/N/S RD U N 0 0 0 3:130889044646747151 130889068909595933:130889068909595933 1.0:1.0:0 -1 -1 0:0:-1
        S/N/S RD U N 0 0 0 5:130888816934241309 130889068843407857:130889068843407857 1.0:1.0:0 -1 -1 0:0:-1
        P/N/P RD U N 0 0 0 1:130889057276011610 130889068909595932:130889068909595932 1.0:1.0:0 -1 -1 0:0:-1
        S/N/S RD U N 0 0 0 4:130889061546470616 130889068909595934:130889068909595934 1.0:1.0:0 -1 -1 0:0:-1
 
        [Activity: cf7ff3a9-01ec-43aa-8b5a-05aa6bb5bfe8:19910483]
        */
        Test.AddFT(L"SP1", L"O None 533/000/644 3:1 CM [S/N/S RD U N F 3:1] [S/N/S RD U N F 5:1] [P/N/P RD U N F 1:1] [S/N/S RD U N F 4:1]");

        Test.ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"422/755 [S/S DD D 4:1] [S/S RD U 5:1] [P/N DD D 2:1] [S/S DD D 1:1] [S/P RD U 3:1]");

        Test.ValidateFT(L"SP1", L"O Phase1_GetLSN 422/000/755 {644:0} 3:1 CNM [S/N/P RD U RAP F 3:1] [S/N/S DD D N F 4:1] [S/N/S RD U RA F 5:1] [P/N/N DD D N F 2:1] [S/N/S DD D N F 1:1]");
    }

    void Cases::SwapPrimaryActivateShouldNotSendLSN()
    {
        /*
            RA on node 20:130897889617060552 ReconfigurationMessageRetry
	            [New] 42f3fb4a-8be4-4319-855a-d87ada826fd0 Available Phase4_Activate 130897892105886829:1400000170/130897892105886829:1500000171/130897892105886829:1500000171 130897892105886829:1500000171:0 130897892148855860:130897892148855862 5 1 0 | [N N N 0] 0 0 0  2015-10-20 20:46:14.017
	            P/S/S RD U N 0 0 0 20:130897889617060552 130897892148855860:130897892148855862 1.0:1.0:0 -1 0 0:0:-1
	            S/P/P RD U N 0 0 0 220:130897889614404404 130898410431753418:130898410431753418 1.0:1.0:0 -1 0 0:0:-1
	
	            [Activity: MessageRetry:5809]        

            If FM rebuild happens with this state then RA sends LSN to the FM as -1, 0

            FM puts this in its state and then after a rebuild, a subsequent DoReconfiguration contains only last LSN and 
            RA asserts as it has received an inconsistent LSN
        */

        Test.AddFT(L"SP1", L"O Phase4_Activate 411/422/422 1:1 CM [S/P/P RD U N F 1:1 -1 0] [P/S/S RD U N F 2:1 -1 0]");

        auto & ft = Test.GetFT(L"SP1");

        FailoverUnitInfo ftInfo;
        bool rv = ft.TryGetConfiguration(ft.LocalReplica.FederationNodeInstance, false, ftInfo);
        Verify::IsTrue(rv, L"TryGetConfiguration return value");

        TestLog::WriteInfo(wformatString("FTInfo {0}", ftInfo));

        for (auto it : ftInfo.Replicas)
        {
            Verify::AreEqual(FABRIC_INVALID_SEQUENCE_NUMBER, it.Description.FirstAcknowledgedLSN, L"FirstAckLSN");
            Verify::AreEqual(FABRIC_INVALID_SEQUENCE_NUMBER, it.Description.LastAcknowledgedLSN, L"LastAckLSN");
        }
    }

    void Cases::DeactivateShouldClearLocalPCIfItIsStale()
    {
        /*
            RA on node 1:130904316282402562 processed message Deactivate:
            a895b853-d3b4-4c73-a39c-5788ae6fdac1 130903797360428758:2c0000010c/130903797360428758:2d0000010e 0
                S/P RD U 5:130903788138314935 130904246866527872:130904246866527873 68444 68447 1.0:1.0:0
                S/S RD U 1:130904316282402562 130904274957128694:130904274957128695 -1 -1 1.0:1.0:0
                S/S DD D 2:130904280109805487 130904289488506218:130904289488506218 -1 -1 1.0:1.0:0
                P/S RD U 3:130904315694882629 130904293996667420:130904293996667422 0 68444 1.0:1.0:0
                0 130903797360428758:2c0000010b:68439
            [New] a895b853-d3b4-4c73-a39c-5788ae6fdac1 Available None 130903797360428758:2900000107/130903797360428758:2d0000010e/130903797360428758:2d0000010e 130903797360428758:2c0000010b:68439 130904274957128694:130904274957128695 5 4 0 | [N N N 0] 0 0 0  2015-10-27 15:00:31.775
                P/S/I RD U N 0 0 0 1:130904316282402562 130904274957128694:130904274957128695 1.0:1.0:0 -1 -1 0:0:-1
                S/P/P RD U N 0 0 0 5:130903788138314935 130904246866527872:130904246866527873 1.0:1.0:0 -1 -1 0:0:-1
                S/S/S RD D N 0 0 0 2:130904280109805487 130904289488506218:130904289488506218 1.0:1.0:0 -1 -1 0:0:-1
                P/N/N RD U N 0 0 0 4:130904290157333746 130904248853299470:130904248853299472 1.0:1.0:0 -1 -1 0:0:-1
                S/S/S RD U N 0 0 0 3:130904315694882629 130904293996667420:130904293996667422 1.0:1.0:0 -1 -1 0:0:-1
            [Old] a895b853-d3b4-4c73-a39c-5788ae6fdac1 Available None 130903797360428758:2900000107/0:0/130903797360428758:2d0000010e 130903797360428758:2900000101:66398 130904274957128694:130904274957128695 5 4 0 | [N N N 0] 0 0 0  2015-10-27 15:00:31.775
                P/N/I IB U N 0 0 0 1:130904316282402562 130904274957128694:130904274957128695 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 5:130903788138314935 130904246866527872:130904246866527872 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 2:130904280109805487 130904289488506218:130904289488506218 1.0:1.0:0 -1 -1 0:0:-1
                S/N/P RD U N 0 0 0 4:130904290157333746 130904248853299470:130904248853299472 1.0:1.0:0 -1 -1 0:0:-1
                S/N/S RD U N 0 0 0 3:130904286681675385 130904293996667420:130904293996667420 1.0:1.0:0 -1 -1 0:0:-1
        */        

        Test.AddFT(L"SP1", L"O None 411/000/633 1:1 CM [P/N/I IB U N F 1:1] [S/N/S RD U N F 5:1] [S/N/S RD U N F 2:1] [S/N/P RD U N F 4:1] [S/N/S RD U N F 3:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(5, L"SP1", L"522/633 {411:0} false [S/P RD U 5:1] [S/S RD U 1:1] [S/S DD D 2:1] [P/S RD U 3:1]");

        Test.ValidateFT(L"SP1", L"O None 522/633/633 1:1 CM [S/S/I RD U N F 1:1] [S/P/P RD U N F 5:1] [S/S/S DD D N F 2:1] [P/S/S RD U N F 3:1]");
    }

    void Cases::DeactivateShouldUpdateInstanceOfDownReplica()
    {
        /*
            RA on node 1a0:130937992115935007 processed message Deactivate:
            47187803-7fe7-402c-a79c-5c76bd1ff9f6 130937638539244860:320000002b/130937638539244860:3f0000002f 0
            S/P IB U 70:130937981777978107 130937895906930492:130937895906930499 0 0 1.0:1.0:0
            P/S SB D 190:130937958073787001 130937898297928348:130937898297928352 -1 -1 1.0:1.0:0
            S/S RD U 1a0:130937992115935007 130937880032872610:130937880032872616 0 0 1.0:1.0:0
            S/S SB D 40:130937983792701024 130937940830517651:130937940830517653 -1 -1 1.0:1.0:0
            0 130937638539244860:320000002a:0
            [New] 47187803-7fe7-402c-a79c-5c76bd1ff9f6 Available None 130937638539244860:320000002b/130937638539244860:3f0000002f/130937638539244860:3f0000002f 130937638539244860:320000002a:0 130937880032872610:130937880032872616 4 4 0 | [N N N 0] 0 0 0  2015-12-05 14:26:52.156
            S/S/I RD U N 0 0 0 1a0:130937992115935007 130937880032872610:130937880032872616 1.0:1.0:0 -1 -1 0:0:-1
            S/P/P SB U N 0 0 0 70:130937981777978107 130937895906930492:130937895906930499 1.0:1.0:0 -1 -1 0:0:-1
            P/S/S RD D N 0 0 0 190:130937958073787001 130937898297928348:130937898297928351 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD D N 0 0 0 40:130937983792701024 130937940830517651:130937940830517651 1.0:1.0:0 -1 -1 0:0:-1
            [Old] 47187803-7fe7-402c-a79c-5c76bd1ff9f6 Available None 130937638539244860:320000002b/130937638539244860:3b0000002e/130937638539244860:3f0000002f 130937638539244860:320000002a:0 130937880032872610:130937880032872616 4 4 0 | [N N N 0] 0 0 0  2015-12-05 14:26:52.156
            S/S/I IB U N 0 0 0 1a0:130937992115935007 130937880032872610:130937880032872616 1.0:1.0:0 -1 -1 0:0:-1
            S/P/P RD U N 0 0 0 70:130937955432850757 130937895906930492:130937895906930497 1.0:1.0:0 -1 -1 0:0:-1
            P/S/S RD D N 0 0 0 190:130937958073787001 130937898297928348:130937898297928351 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD D N 0 0 0 40:130937954773217800 130937940830517651:130937940830517651 1.0:1.0:0 -1 -1 0:0:-1
        */

        // 70 - 1, 1a0 - 2, 190 - 3, 40 - 4
        Test.AddFT(L"SP1", L"O None 411/422/433 2:1 CM [S/S/I IB U N F 2:1] [S/P/P RD U N F 1:1] [P/S/S RD D N F 3:1] [S/S/S RD D N F 4:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(1, L"SP1", L"411/433 {411:0} false [S/P IB U 1:1] [P/S SB D 3:1] [S/S RD U 2:1] [S/S SB D 4:1:4:2]");

        Test.ValidateFT(L"SP1", L"O None 411/433/433 2:1 CM [S/S/I RD U N F 2:1] [S/P/P IB U N F 1:1] [P/S/S SB D N F 3:1] [S/S/S SB D N F 4:1:4:2]");
    }

    void Cases::PCRoleTest()
    {
        /*
            a0fd6741-e13c-418a-b387-a3f9efde8457 130909442586713288:45000001e9/130909442586713288:47000001eb 7
            S/P RD U 40:130908867315754815 130909447612948750:130909447612948750 51496 51559 1.0:1.0:0
            S/S RD U 230:130909453901749295 130909350204950575:130909350204950579 -1 -1 1.0:1.0:0
            P/I RD D 10:130909440983786986 130909402065748600:130909402065748603 -1 -1 1.0:1.0:0
            S/S RD U 140:130909425733006434 130909452858680927:130909452858680928 0 51559 1.0:1.0:0

            [Old] a0fd6741-e13c-418a-b387-a3f9efde8457 Available None 130909442586713288:45000001e9/0:0/130909442586713288:47000001eb 130909442586713288:45000001e0:50662 130909350204950575:130909350204950579 4 3 7 | [N N N 0] 0 0 0 2015-11-02 13:46:41.902
            S/N/I IB U N 0 0 0 230:130909453901749295 130909350204950575:130909350204950579 1.0:1.0:0 -1 -1 0:0:-1
            P/N/I RD D N 0 0 0 10:130909440983786986 130909402065748600:130909402065748603 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 40:130908867315754815 130909447612948750:130909447612948750 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 140:130909425733006434 130909452858680927:130909452858680927 1.0:1.0:0 -1 -1 0:0:-1

            [New] a0fd6741-e13c-418a-b387-a3f9efde8457 Available None 130909442586713288:45000001e9/0:0/130909442586713288:47000001eb 130909442586713288:47000001eb:51559 130909350204950575:130909350204950579 4 3 7 | [N N N 0] 0 0 0 2015-11-02 13:46:41.902
            I/N/S RD U RAP 0 0 0 230:130909453901749295 130909350204950575:130909350204950579 1.0:1.0:0 -1 -1 0:0:-1
            I/N/I RD D N 0 0 0 10:130909440983786986 130909402065748600:130909402065748603 1.0:1.0:0 -1 -1 0:0:-1
            S/N/P RD U N 0 0 0 40:130908867315754815 130909447612948750:130909447612948750 1.0:1.0:0 -1 51559 0:0:-1
            S/N/S RD U N 0 0 0 140:130909425733006434 130909452858680927:130909452858680928 1.0:1.0:0 -1 51559 0:0:-1
        */

        Test.AddFT(L"SP1", L"O None 411/000/422 230:1 CM [S/N/I IB U N F 230:1] [P/N/I RD D N F 10:1] [S/N/S RD U N F 40:1] [S/N/S RD U N F 140:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(40, L"SP1", L"411/422 {422:0} [S/P RD U 40:1] [S/S RD U 230:1] [P/I RD D 10:1] [S/S RD U 140:1]");

        Test.ValidateFT(L"SP1", L"O None 411/000/422 230:1 CM (sender:40) [S/N/S RD U RAP F 230:1] [S/N/P RD U N F 40:1] [P/N/I RD D N F 10:1] [S/N/S RD U N F 140:1]");
    }

    void Cases::StaleDeactivateAfterUCFailure()
    {
        /*
            Initial State:
        	6385e7f6-aa07-4eee-ba8b-41b0ad741d14 Available None 130981995815155862:160000003d/0:0/130981995815155862:160000003e 130981995815155862:160000003a:933 130981995880004170:130981995880004171 5 5 1 | [N N N 0] 0 0 0 1.0:1.0:0 2016-01-25 12:46:34.854
	        S/N/I IB U N 0 0 0 0 10:130981992088299473 130981995880004170:130981995880004171 1.0:1.0:0 -1 -1 0:0:-1
	        P/N/P RD U N 0 0 0 0 3:130981995545969571 130981939471672026:130981939471672030 1.0:1.0:0 -1 -1 0:0:-1
	        S/N/S DD D N 0 0 0 0 40:130981990777489099 130981939548030712:130981939548030716 1.0:1.0:0 -1 -1 0:0:-1
	        S/N/S RD U N 0 0 0 0 20:130981984450963712 130981938027725187:130981938027725189 1.0:1.0:0 -1 -1 0:0:-1
	        S/N/S RD U N 0 0 0 0 90:130981475133974545 130981995880004169:130981995880004169 1.0:1.0:0 -1 -1 0:0:-1
        
            Activate:
            6385e7f6-aa07-4eee-ba8b-41b0ad741d14 0:0/130981995815155862:160000003e
            N/P RD U 3:130981995545969571 130981939471672026:130981939471672030 -1 -1 1.0:1.0:0
            N/S DD D 40:130981990777489099 130981939548030712:130981939548030716 -1 -1 1.0:1.0:0
            N/S RD U 20:130981984450963712 130981938027725187:130981938027725189 -1 -1 1.0:1.0:0
            N/S RD U 90:130981475133974545 130981995880004169:130981995880004169 -1 -1 1.0:1.0:0
            N/S RD U 10:130981992088299473 130981995880004170:130981995880004171 -1 -1 1.0:1.0:0
            130981995815155862:160000003a:933 FT:
            6385e7f6-aa07-4eee-ba8b-41b0ad741d14 Available None 130981995815155862:160000003d/0:0/130981995815155862:160000003e 130981995815155862:160000003a:933 130981995880004170:130981995880004171 5 5 1 | [N N N 0] 0 0 0 1.0:1.0:0 2016-01-25 12:46:34.854
            I/N/S RD U RAP 0 0 0 0 10:130981992088299473 130981995880004170:130981995880004171 1.0:1.0:0 -1 -1 0:0:-1
            P/N/P RD U N 0 0 0 0 3:130981995545969571 130981939471672026:130981939471672030 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S DD D N 0 0 0 0 40:130981990777489099 130981939548030712:130981939548030716 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 0 20:130981984450963712 130981938027725187:130981938027725189 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 0 90:130981475133974545 130981995880004169:130981995880004169 1.0:1.0:0 -1 -1 0:0:-1

            UC Reply:
            I/S RD U 10:130981992088299473 130981995880004170:130981995880004171 -1 -1 1.0:1.0:0
            I/S RD U 10:130981992088299473 130981995880004170:130981995880004171 -1 -1 1.0:1.0:0
            P/P RD U 3:130981995545969571 130981939471672026:130981939471672030 -1 -1 1.0:1.0:0
            S/S DD D 40:130981990777489099 130981939548030712:130981939548030716 -1 -1 1.0:1.0:0
            S/S RD U 20:130981984450963712 130981938027725187:130981938027725189 -1 -1 1.0:1.0:0
            S/S RD U 90:130981475133974545 130981995880004169:130981995880004169 -1 -1 1.0:1.0:0
            State: - EC: E_FAIL:''
            6385e7f6-aa07-4eee-ba8b-41b0ad741d14 Available None 130981995815155862:160000003d/0:0/130981995815155862:160000003e 130981995815155862:160000003a:933 130981995880004170:130981995880004171 5 5 1 | [N N N 0] 0 0 0 1.0:1.0:0 2016-01-25 12:46:34.854
            I/N/S RD U RAP 0 0 0 0 10:130981992088299473 130981995880004170:130981995880004171 1.0:1.0:0 -1 -1 0:0:-1
            P/N/P RD U N 0 0 0 0 3:130981995545969571 130981939471672026:130981939471672030 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S DD D N 0 0 0 0 40:130981990777489099 130981939548030712:130981939548030716 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 0 20:130981984450963712 130981938027725187:130981938027725189 1.0:1.0:0 -1 -1 0:0:-1
            S/N/S RD U N 0 0 0 0 90:130981475133974545 130981995880004169:130981995880004169 1.0:1.0:0 -1 -1 0:0:-1

            Deactivate:
            6385e7f6-aa07-4eee-ba8b-41b0ad741d14 130981995815155862:160000003e/130981995815155862:160000003f 1
            P/P RD U 3:130981995545969571 130981939471672026:130981939471672030 -1 -1 1.0:1.0:0
            S/N DD D 40:130981990777489099 130981939548030712:130981939548030716 -1 -1 1.0:1.0:0
            S/S RD U 20:130981984450963712 130981938027725187:130981938027725189 -1 -1 1.0:1.0:0
            I/S RD U 60:130981991238868367 130981995880004168:130981995880004168 -1 -1 1.0:1.0:0
            S/S RD U 90:130981475133974545 130981995880004169:130981995880004169 -1 -1 1.0:1.0:0
            S/S RD U 10:130981992088299473 130981995880004170:130981995880004171 -1 -1 1.0:1.0:0
            0 130981995815155862:160000003a:933 FT:
            6385e7f6-aa07-4eee-ba8b-41b0ad741d14 Available None 130981995815155862:160000003e/130981995815155862:160000003f/130981995815155862:160000003f 130981995815155862:160000003a:933 130981995880004170:130981995880004171 5 5 1 | [N N N 0] 0 0 0 1.0:1.0:0 2016-01-25 12:46:34.854
            S/S/S RD U N 0 0 0 0 10:130981992088299473 130981995880004170:130981995880004171 1.0:1.0:0 -1 -1 0:0:-1
            P/P/P RD U N 0 0 0 0 3:130981995545969571 130981939471672026:130981939471672030 1.0:1.0:0 -1 -1 0:0:-1
            S/N/N DD D N 0 0 0 0 40:130981990777489099 130981939548030712:130981939548030716 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD U N 0 0 0 0 20:130981984450963712 130981938027725187:130981938027725189 1.0:1.0:0 -1 -1 0:0:-1
            I/S/S RD U N 0 0 0 0 60:130981991238868367 130981995880004168:130981995880004168 1.0:1.0:0 -1 -1 0:0:-1
            S/S/S RD U N 0 0 0 0 90:130981475133974545 130981995880004169:130981995880004169 1.0:1.0:0 -1 -1 0:0:-1

            Activate:
            6385e7f6-aa07-4eee-ba8b-41b0ad741d14 130981995815155862:160000003e/130981995815155862:160000003f 1
            P/P RD U 3:130981995545969571 130981939471672026:130981939471672030 -1 -1 1.0:1.0:0
            S/N DD D 40:130981990777489099 130981939548030712:130981939548030716 -1 -1 1.0:1.0:0
            S/S RD U 20:130981984450963712 130981938027725187:130981938027725189 -1 -1 1.0:1.0:0
            I/S RD U 60:130981991238868367 130981995880004168:130981995880004168 -1 -1 1.0:1.0:0
            S/S RD U 90:130981475133974545 130981995880004169:130981995880004169 -1 -1 1.0:1.0:0
            S/S RD U 10:130981992088299473 130981995880004170:130981995880004171 -1 -1 1.0:1.0:0
            130981995815155862:160000003a:933 FT:
        */

        Test.AddFT(L"SP1", L"O None 411/000/412 10:1 CM [S/N/I IB U N F 10:1] [P/N/P RD U N F 3:1] [S/N/S DD D N F 40:1] [S/N/S RD U N F 20:1] [S/N/S RD U N F 90:1]");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(3, L"SP1", L"000/412 {411:0} [N/P RD U 3:1] [N/S DD D 40:1] [N/S RD U 20:1] [N/S RD U 90:1] [N/S RD U 10:1]");
        Test.DumpFT(L"SP1");

        Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"412/412 [S/S RD U 10:1] [S/S RD U 10:1] [P/P RD U 3:1] [S/S DD D 40:1] [S/S RD U 20:1] [S/S RD U 90:1] GlobalLeaseLost -");
        Test.DumpFT(L"SP1");

        Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(3, L"SP1", L"412/413 {411:0} false [P/P RD U 3:1] [S/N DD D 40:1] [S/S RD U 20:1] [I/S RD U 60:1] [S/S RD U 90:1] [S/S RD U 10:1]");
        Test.DumpFT(L"SP1");

        Test.ResetAll();
        Test.ProcessRemoteRAMessageAndDrain<MessageType::Activate>(3, L"SP1", L"412/413 {411:0} [P/P RD U 3:1] [S/N DD D 40:1] [S/S RD U 20:1] [I/S RD U 60:1] [S/S RD U 90:1] [S/S RD U 10:1]");
        Test.DumpFT(L"SP1");

        Test.ValidateRAPMessage<MessageType::UpdateConfiguration>(L"SP1");
        Test.ValidateNoRAMessage();
    }

    void Cases::ReplicaDownShouldNotBeSentIfReplicaIsBeingDeleted()
    {
        Test.AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");

        Test.ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SP1", L"000/411 [N/N RD U 1:1]");

        Test.ResetAll();
        Test.ProcessAppHostClosedAndDrain(L"SP1");
        Test.DumpFT(L"SP1");

        Test.ValidateNoFMMessages();
    }
static const boost::ut::suite<"StateMachine/TestStateMachine_RegressionSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_RegressionSuite/AddReplica"_test = [] { Cases().AddReplica(); };
    "StateMachine/TestStateMachine_RegressionSuite/FMNotReachingTargetReplicaSetSizeAfterRebuild"_test = [] { Cases().FMNotReachingTargetReplicaSetSizeAfterRebuild(); };
    "StateMachine/TestStateMachine_RegressionSuite/StaleActivateReplyShouldNotBeProcessed"_test = [] { Cases().StaleActivateReplyShouldNotBeProcessed(); };
    "StateMachine/TestStateMachine_RegressionSuite/AddPrimaryIsProcessed_LowerEpoch_ReplicaDeleted"_test = [] { Cases().AddPrimaryIsProcessed_LowerEpoch_ReplicaDeleted(); };
    "StateMachine/TestStateMachine_RegressionSuite/CreateReplicaIsProcessed_LowerEpoch_ReplicaDeleted"_test = [] { Cases().CreateReplicaIsProcessed_LowerEpoch_ReplicaDeleted(); };
    "StateMachine/TestStateMachine_RegressionSuite/StaleUCReplyShouldNotResetUpdateReplicatorConfiguration"_test = [] { Cases().StaleUCReplyShouldNotResetUpdateReplicatorConfiguration(); };
    "StateMachine/TestStateMachine_RegressionSuite/RefreshConfigurationShouldTakeTheCorrectPC"_test = [] { Cases().RefreshConfigurationShouldTakeTheCorrectPC(); };
    "StateMachine/TestStateMachine_RegressionSuite/RefreshConfigurationShouldConsiderCCIfIncomingMessageHasNoPC"_test = [] { Cases().RefreshConfigurationShouldConsiderCCIfIncomingMessageHasNoPC(); };
    "StateMachine/TestStateMachine_RegressionSuite/DeactivateShouldNotHaveMultiplePrimaries"_test = [] { Cases().DeactivateShouldNotHaveMultiplePrimaries(); };
    "StateMachine/TestStateMachine_RegressionSuite/DeactivateShouldNotHaveMultiplePrimaries2"_test = [] { Cases().DeactivateShouldNotHaveMultiplePrimaries2(); };
    "StateMachine/TestStateMachine_RegressionSuite/ActivateShouldClearConfiguration"_test = [] { Cases().ActivateShouldClearConfiguration(); };
    "StateMachine/TestStateMachine_RegressionSuite/RefreshConfigurationIdleReplicaActivate"_test = [] { Cases().RefreshConfigurationIdleReplicaActivate(); };
    "StateMachine/TestStateMachine_RegressionSuite/DoReconfigurationShouldNotAddStaleReplicas"_test = [] { Cases().DoReconfigurationShouldNotAddStaleReplicas(); };
    "StateMachine/TestStateMachine_RegressionSuite/SwapPrimaryActivateShouldNotSendLSN"_test = [] { Cases().SwapPrimaryActivateShouldNotSendLSN(); };
    "StateMachine/TestStateMachine_RegressionSuite/DeactivateShouldClearLocalPCIfItIsStale"_test = [] { Cases().DeactivateShouldClearLocalPCIfItIsStale(); };
    "StateMachine/TestStateMachine_RegressionSuite/DeactivateShouldUpdateInstanceOfDownReplica"_test = [] { Cases().DeactivateShouldUpdateInstanceOfDownReplica(); };
    "StateMachine/TestStateMachine_RegressionSuite/PCRoleTest"_test = [] { Cases().PCRoleTest(); };
    "StateMachine/TestStateMachine_RegressionSuite/StaleDeactivateAfterUCFailure"_test = [] { Cases().StaleDeactivateAfterUCFailure(); };
    "StateMachine/TestStateMachine_RegressionSuite/ReplicaDownShouldNotBeSentIfReplicaIsBeingDeleted"_test = [] { Cases().ReplicaDownShouldNotBeSentIfReplicaIsBeingDeleted(); };
};
}

    }
}
