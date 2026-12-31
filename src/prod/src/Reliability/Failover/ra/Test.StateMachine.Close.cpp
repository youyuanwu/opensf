// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ScenarioTypes.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;

namespace
{
    std::wstring const Persisted = L"SP1";
    std::wstring const Volatile = L"SV1";
    std::wstring const Stateless = L"SL1";
}

class TestStateMachine_ReplicaClose : public StateMachineTestBase
{
protected:
    TestStateMachine_ReplicaClose() : StateMachineTestBase()
    {
        Test.UTContext.Config.PerNodeMinimumIntervalBetweenMessageToFMEntry.Test_SetValue(TimeSpan::Zero);
    }

    void AddReadyPrimaryFT()
    {
        Test.AddFT(ft_, L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    }

    void SetupFTRetryableErrorStateThreshold(RetryableErrorStateName::Enum state, int warningThreshold, int dropThreshold)
    {
        auto & ft = GetFT();
        ft.RetryableErrorStateObj.Test_SetThresholds(state, warningThreshold, dropThreshold, INT_MAX, INT_MAX);
    }

    void AddReadySecondaryFT()
    {
        Test.AddFT(ft_, L"O None 000/000/411 1:1 CM [N/N/S RD U N F 1:1] [N/N/P RD U N F 2:1]");
    }

    void AddStateless()
    {
        Test.AddFT(ft_, L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]");
    }

    void AddFT(std::wstring const & ftShortName, std::wstring const & ft)
    {
        ft_ = ftShortName;
        Test.AddFT(ftShortName, ft);
    }

    void AddReadyReplica()
    {
        if (ft_ == Stateless)
        {
            AddStateless();
        }
        else
        {
            AddReadyPrimaryFT();
        }
    }

    void TestSetup(std::wstring const & ftShortName)
    {
        ft_ = ftShortName;
    }

    void ProcessReportFault(FaultType::Enum faultType)
    {
        Test.ProcessRAPMessageAndDrain<MessageType::ReportFault>(ft_, wformatString("000/411 [N/P RD U 1:1] {0}", faultType));
    }

    void ProcessDeleteReplica()
    {
        Test.ProcessFMMessageAndDrain<MessageType::DeleteReplica>(ft_, L"000/411 [N/P RD U 1:1]");
    }

    void ProcessRemoveInstance()
    {
        Test.ProcessFMMessageAndDrain<MessageType::RemoveInstance>(ft_, L"000/411 [N/N RD U 1:1]");
    }

    void ProcessObliterate()
    {
        auto & ft = GetFT();

        Test.EntityExecutionContextTestUtilityObj.ExecuteEntityProcessor(
            ft_,
            [&] (EntityExecutionContext & base)
            {
                auto & context = base.As<FailoverUnitEntityExecutionContext>(); 
                ft.StartCloseLocalReplica(ReplicaCloseMode::Obliterate, ReconfigurationAgent::InvalidNode, context, ActivityDescription::Empty);
            });
    }

    void ProcessReplicaCloseReply(ProxyMessageFlags::Enum flags)
    {
        ProcessReplicaCloseReply(flags, 1);        
    }

    void ProcessReplicaCloseReplyWithError(ProxyMessageFlags::Enum flags, ErrorCode errorCode)
    {
        Test.ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(ft_, wformatString("000/411 [N/P RD U 1:{0}] {1} {2}", 1, errorCode.ReadValue(), flags));
    }

    void ProcessReplicaCloseReply(ProxyMessageFlags::Enum flags, std::int64_t instance)
    {
        ProcessReplicaCloseReply(flags, instance, 411);
    }

    void ProcessReplicaCloseReply(ProxyMessageFlags::Enum flags, std::int64_t instance, int epoch)
    {
        Test.ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(ft_, wformatString("000/{2} [N/P RD U 1:{0}] Success {1}", instance, flags, epoch));
    }
    
    void ProcessDeactivateNode()
    {
        Test.ProcessFMMessageAndDrain<MessageType::NodeDeactivateRequest>(L"2 false");
    }

	void ProcessActivateNode()
	{
		Test.ProcessFMMessageAndDrain<MessageType::NodeActivateRequest>(L"3 false");
	}

    void ProcessAppHostDown()
    {
        Test.ProcessAppHostClosedAndDrain(ft_);
    }

    void ProcessServiceTypeRegistered()
    {
        Test.ProcessServiceTypeRegisteredAndDrain(ft_);
    }

    void ProcessReadWriteStatusRevoked()
    {
        Test.ProcessRAPMessageAndDrain<MessageType::ReadWriteStatusRevokedNotification>(ft_, L"000/411 [N/P RD U 1:1]");
    }

    void ProcessReplicaDownReply()
    {
        Test.ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {" + wformatString("{0} 000/000/411 [N/N/N DD D 1:1]", ft_) + L"} |");
    }

    void ProcessDeactivate()
    {
        Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, ft_, L"411/412 {411:0} false [P/P RD U 2:1] [S/N RD U 1:1]");
    }

    void ProcessRuntimeClosed()
    {
        Test.ProcessRuntimeClosedAndDrain(ft_);
    }

    void ReplicaDownRetry()
    {
        Test.RA.GetFMMessageRetryComponent(*FailoverManagerId::Fm).Request(L"A");
    }

    void Reset()
    {
        Test.ResetAll();
    }

    void ValidateDeleteReplicaReply()
    {
        ValidateDeleteReplicaReply(1);
    }

    void ValidateDeleteReplicaReply(std::int64_t instance)
    {
        Test.ValidateFMMessage<MessageType::DeleteReplicaReply>(ft_, wformatString("000/411 [N/N DD D 1:{0} n] Success", instance));
    }

    void ValidateDeactivateReply()
    {
        Test.ValidateRAMessage<MessageType::DeactivateReply>(2, ft_, L"411/412 [N/N DD D 1:1 n] Success");
    }

    void ValidateRemoveInstanceReply()
    {
        Test.ValidateFMMessage<MessageType::RemoveInstanceReply>(ft_, L"000/411 [N/N DD D 1:1 n] Success");
    }

    void ValidateReplicaDown()
    {
        ValidateReplicaDown(Reliability::ReplicaStates::StandBy);
    }

    void ValidateReplicaDown(Reliability::ReplicaStates::Enum state)
    {
        std::wstring role = state == Reliability::ReplicaStates::Dropped ? L"N" : L"P";
        bool isReportFromPrimary = Test.GetFT(ft_).LocalReplica.IsUp;
        if (state == Reliability::ReplicaStates::Dropped)
        {
            Test.ValidateFMMessage<MessageType::ReplicaUp>(L"false false | {" + wformatString("{0} 000/000/411 [N/N/{2} {1} D 1:1 n]", ft_, state, role) + L"}");
        }
        else
        {
            Test.ValidateFMMessage<MessageType::ReplicaUp>(L"false false {" + wformatString("{0} 000/000/411 [N/N/{2} {1} D 1:1] ({3})", ft_, state, role, isReportFromPrimary) + L" } |");
        }
    }

    void ValidateDeleted()
    {
        auto & ft = GetFT();

        Verify::AreEqual(FailoverUnitStates::Closed, ft.State, L"State");
        Verify::IsTrueLogOnError(ft.LocalReplicaDeleted, L"Deleted");
    }

    void ValidateDown()
    {
        auto & ft = GetFT();

        Verify::AreEqual(FailoverUnitStates::Open, ft.State, L"State");
        Verify::IsTrueLogOnError(!ft.LocalReplica.IsUp, L"Down");
    }

    void ValidateNoFMMessage()
    {
        Test.ValidateNoFMMessages();
    }

    void ValidateNoFMReplicaLifecycleMessage()
    {
        Test.ValidateNoFMMessagesOfType<MessageType::ReplicaUp>();
    }

    void ValidateDropped()
    {
        auto & ft = GetFT();

        Verify::AreEqual(FailoverUnitStates::Closed, ft.State, L"State");
        Verify::AreEqual(FMMessageStage::ReplicaDropped, ft.FMMessageStage, L"Dropped Pending");
    }
    
    void ValidateReplicaDropped()
    {
        ValidateReplicaDropped(1);
    }

    void ValidateReplicaDropped(std::int64_t instance)
    {
        auto replica = wformatString("{0} 000/000/411 [N/N/N DD D 1:{1} n]", ft_, instance);
        Test.ValidateFMMessage<MessageType::ReplicaUp>(L"false false | {" + replica + L"}");
    }

    void ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Enum type,
        Common::ErrorCodeValue::Enum error)
    {
        Test.ValidateReplicaHealthEvent(type, ft_, 1, 1, error);
    }

    void ValidateFTRetryableErrorState(RetryableErrorStateName::Enum stateName, int expectedFailureCount)
    {
        Test.ValidateFTRetryableErrorState(ft_, stateName, expectedFailureCount);
    }

    FailoverUnit & GetFT()
    {
        return Test.GetFT(ft_);
    }

    void Dump()
    {
        Test.DumpFT(ft_);
    }

    void DumpAndReset()
    {
        Dump();

        Reset();
    }

    void StatefulSimpleDeleteScenarioTest(std::wstring const & ft);
    void ReportFaultDuringDelete(FaultType::Enum faultType);
    void ReportFaultPermanentSanityTest(std::wstring const &ft);

    std::wstring ft_;
};

void TestStateMachine_ReplicaClose::StatefulSimpleDeleteScenarioTest(std::wstring const & ft)
{
    TestSetup(ft);

    AddReadyPrimaryFT();

    ProcessDeleteReplica();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop);

    ValidateDeleteReplicaReply();

    ValidateDeleted();

    Dump();
}

void TestStateMachine_ReplicaClose::ReportFaultDuringDelete(FaultType::Enum faultType)
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeleteReplica();

    ProcessReportFault(faultType);

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop);

    ValidateDeleteReplicaReply();

    Dump();
}

void TestStateMachine_ReplicaClose::ReportFaultPermanentSanityTest(std::wstring const &ft)
{
    TestSetup(ft);

    AddReadyReplica();

    ProcessReportFault(FaultType::Permanent);

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop);

    ValidateReplicaDropped();

    ValidateDropped();

    Dump();
}

namespace StateMachine
{

namespace TestStateMachine_ReplicaCloseSuite
{
struct Cases : TestStateMachine_ReplicaClose
{
    void DeleteReplicaCompletesDeleteAndSendsReply_SP();
    void DeleteReplicaCompletesDeleteAndSendsReply_SV();
    void RemoveInstanceSendsRemoveInstanceReply();
    void ReportFaultPermanentDuringDeleteCompletesDelete();
    void ReportFaultTransientDuringDeleteCompletesDelete();
    void NodeDeactivateDuringDeleteCompletesDelete();
    void AppHostDownDuringDeleteTestScenario();
    void ObliterateDuringDeleteTestScenario();
    void ReportFaultPermanentSanityTest_SP();
    void ReportFaultPermanentSanityTest_SV();
    void ReportFaultPermanentSanityTest_SL();
    void ReportFaultPermanentWithAppHostDown();
    void ReportFaultTransientWithAppHostDown();
    void ReportFaultWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose();
    void ReportFaultWithReadWriteStatusRevokedNotificationNotAcknowledgedBeforeClose();
    void DeactivateNodeWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose();
    void DeactivateNodeWithDelayedReadWriteStatusRevokedNotification();
    void DeactivateNodeWithAppHostDownAfterReadWriteRevokedReply();
    void DeactivateNodeWithReportFaultPermanentDeactivatesNode();
    void DeactivateNodeWithAppHostDownCompletes();
    void DeactivateNodeWithObliterate();
    void DeactivateSNSanity();
    void DeactivateReadWriteStautsRevoked();
    void RuntimeClosedSanity();
    void RuntimeClosedWithAppHostDownSanity();
    void ReplicaCloseReplyWithErrorSanity();
    void AppHostDownDuringReportFaultPermanent();
    void AppHostDownDuringReportFaultPermanentDropReplicaIfDropThresholdHit();
    void AppHostDownDuringReplicaDelete();
    void AppHostDownWithReplicaCloseModeForceDelete();
    void AppHostDownDuringDroppingFTWithNodeDeactivated();
    void StaleReplicaOpenReply_AfterAppHostClosed();
    void StaleReplicaReOpenReply_AfterAppHostClosed();
    void SlowProgressAfterReadQuorumClearsMessageRetryFlag();
};

void Cases::DeleteReplicaCompletesDeleteAndSendsReply_SP()
{
    StatefulSimpleDeleteScenarioTest(Persisted);
}

void Cases::DeleteReplicaCompletesDeleteAndSendsReply_SV()
{
    StatefulSimpleDeleteScenarioTest(Volatile);
}

void Cases::RemoveInstanceSendsRemoveInstanceReply()
{
    TestSetup(Stateless);

    AddStateless();

    ProcessRemoveInstance();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop);

    ValidateRemoveInstanceReply();

    ValidateDeleted();

    Dump();
}

void Cases::ReportFaultPermanentDuringDeleteCompletesDelete()
{
    ReportFaultDuringDelete(FaultType::Permanent);
}

void Cases::ReportFaultTransientDuringDeleteCompletesDelete()
{
    ReportFaultDuringDelete(FaultType::Transient);
}

void Cases::NodeDeactivateDuringDeleteCompletesDelete()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeleteReplica();

    ProcessDeactivateNode();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop);

    ValidateDeleteReplicaReply();

    Dump();
}

void Cases::AppHostDownDuringDeleteTestScenario()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeleteReplica();

    ProcessAppHostDown();

    // Cannot send app host down as delete has been accepted
    ValidateNoFMMessage();

    DumpAndReset();

    // Now validate that when host comes back delete is compelted
    // but no message is sent until retry happesn from FM
    // TODO: this can be optimized by ra remembering the delete intent
    ProcessServiceTypeRegistered();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop);

    ValidateNoFMReplicaLifecycleMessage();
    
    DumpAndReset();

    ProcessDeleteReplica();

    ValidateDeleteReplicaReply();
} 

void Cases::ObliterateDuringDeleteTestScenario()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeleteReplica();

    ProcessObliterate();

    ProcessAppHostDown();

    // Cannot send app host down as delete has been accepted
    ValidateNoFMReplicaLifecycleMessage();

    DumpAndReset();

    ProcessDeleteReplica();

    ValidateDeleteReplicaReply();
}

void Cases::ReportFaultPermanentSanityTest_SP()
{
    ReportFaultPermanentSanityTest(Persisted);
}

void Cases::ReportFaultPermanentSanityTest_SV()
{
    ReportFaultPermanentSanityTest(Volatile);
}

void Cases::ReportFaultPermanentSanityTest_SL()
{
    ReportFaultPermanentSanityTest(Stateless);
}


void Cases::ReportFaultPermanentWithAppHostDown()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessReportFault(FaultType::Permanent);

    ProcessAppHostDown();

    DumpAndReset();

    ProcessServiceTypeRegistered();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop);
    
    Dump();
    
            ValidateReplicaDropped();


    DumpAndReset();
}

void Cases::ReportFaultTransientWithAppHostDown()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessReportFault(FaultType::Transient);

    ProcessAppHostDown();

    DumpAndReset();

    ProcessServiceTypeRegistered();

    ProcessReplicaCloseReply(ProxyMessageFlags::None);

    DumpAndReset();
}

void Cases::ReportFaultWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessReportFault(FaultType::Transient);

    ProcessReadWriteStatusRevoked();

    ValidateReplicaDown();

    DumpAndReset();

    ProcessReplicaDownReply();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::None);

    ValidateNoFMReplicaLifecycleMessage();

    DumpAndReset();
}

void Cases::ReportFaultWithReadWriteStatusRevokedNotificationNotAcknowledgedBeforeClose()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessReportFault(FaultType::Transient);

    ProcessReadWriteStatusRevoked();

    ValidateReplicaDown();  

    DumpAndReset();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::None);    

    DumpAndReset();
}

void Cases::DeactivateNodeWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeactivateNode();

    ProcessReadWriteStatusRevoked();

    ValidateReplicaDown();

    DumpAndReset();

    ProcessReplicaDownReply();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::None);

    ValidateNoFMReplicaLifecycleMessage();

    DumpAndReset();
}

void Cases::DeactivateNodeWithDelayedReadWriteStatusRevokedNotification()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeactivateNode();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::None);

    ValidateReplicaDown();

    ProcessReplicaDownReply();

    DumpAndReset();

    ProcessReadWriteStatusRevoked();

    ValidateNoFMReplicaLifecycleMessage();
}

void Cases::DeactivateNodeWithAppHostDownAfterReadWriteRevokedReply()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeactivateNode();

    ProcessReadWriteStatusRevoked();

    ProcessReplicaDownReply();

    DumpAndReset();

    ProcessAppHostDown();

    ValidateNoFMReplicaLifecycleMessage();
}

void Cases::DeactivateNodeWithReportFaultPermanentDeactivatesNode()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeactivateNode();

    DumpAndReset();

    ProcessReportFault(FaultType::Permanent);

    ProcessReplicaCloseReply(ProxyMessageFlags::None);

    ValidateReplicaDown();
}

void Cases::DeactivateNodeWithAppHostDownCompletes()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeactivateNode();

    DumpAndReset();

    ProcessAppHostDown();

    ValidateReplicaDown();
}

void Cases::DeactivateNodeWithObliterate()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessDeactivateNode();

    DumpAndReset();

    ProcessObliterate();

    ProcessAppHostDown();

    ValidateReplicaDropped();
}

void Cases::DeactivateSNSanity()
{
    TestSetup(Persisted);

    AddReadySecondaryFT();

    ProcessDeactivate();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop, 1, 412);

    ValidateDeactivateReply();

    DumpAndReset();
}

void Cases::DeactivateReadWriteStautsRevoked()
{
    TestSetup(Persisted);

    AddReadySecondaryFT();

    ProcessDeactivate();

    DumpAndReset();

    ProcessReadWriteStatusRevoked();

    Test.ValidateFMMessage<MessageType::ReplicaUp>();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::Drop, 1, 412);

    ValidateDeactivateReply();

    DumpAndReset();
}

void Cases::RuntimeClosedSanity()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessRuntimeClosed();

    DumpAndReset();

    ProcessReplicaCloseReply(ProxyMessageFlags::None);

    ValidateReplicaDown();
}

void Cases::RuntimeClosedWithAppHostDownSanity()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessRuntimeClosed();
    
    DumpAndReset();

    ProcessAppHostDown();

    ValidateReplicaDown();
}

void Cases::ReplicaCloseReplyWithErrorSanity()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    SetupFTRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaClose, 1, INT_MAX);

    ProcessReportFault(FaultType::Permanent);

    ProcessReplicaCloseReplyWithError(ProxyMessageFlags::None, ErrorCode(ErrorCodeValue::GlobalLeaseLost));

    ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaClose, 1);

    ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::CloseWarning, Common::ErrorCodeValue::GlobalLeaseLost);

    DumpAndReset();
}

void Cases::AppHostDownDuringReportFaultPermanent()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    SetupFTRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaClose, 1, INT_MAX);

    ProcessReportFault(FaultType::Permanent);

    ProcessAppHostDown();

    ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaClose, 1);

    ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::CloseWarning, Common::ErrorCodeValue::ApplicationHostCrash);

    DumpAndReset();
}

void Cases::AppHostDownDuringReportFaultPermanentDropReplicaIfDropThresholdHit()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    SetupFTRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaClose, 5, 1);

    ProcessReportFault(FaultType::Permanent);

    ProcessAppHostDown();

    ValidateDropped();

    DumpAndReset();
}

void Cases::AppHostDownDuringReplicaDelete()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    SetupFTRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaDelete, 1, INT_MAX);

    ProcessDeleteReplica();

    ProcessAppHostDown();

    ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaDelete, 1);

    ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::CloseWarning, Common::ErrorCodeValue::ApplicationHostCrash);

    DumpAndReset();
}

void Cases::AppHostDownWithReplicaCloseModeForceDelete()
{
	TestSetup(Persisted);

	AddReadyPrimaryFT();

	SetupFTRetryableErrorStateThreshold(RetryableErrorStateName::ReplicaDelete, 1, INT_MAX);

	ProcessDeleteReplica();

	// First Deactivate then Activate node. Close mode will be ForceDelete
	ProcessDeactivateNode();

	ProcessActivateNode();

	ProcessAppHostDown();

	ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaDelete, 1);

	ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::CloseWarning, Common::ErrorCodeValue::ApplicationHostCrash);

	DumpAndReset();
}

void Cases::AppHostDownDuringDroppingFTWithNodeDeactivated()
{
    TestSetup(Persisted);

    AddReadyPrimaryFT();

    ProcessReportFault(FaultType::Permanent);

    ProcessDeactivateNode();

    ProcessAppHostDown();

    ValidateDown();
}

void Cases::StaleReplicaOpenReply_AfterAppHostClosed()
{
    AddFT(L"SP1", L"O None 000/000/411 1:1 MS (sender:1) [N/N/I IC U N F 1:1]");

    ProcessAppHostDown();

    Test.ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(L"SP1", L"000/411 [N/I RD U 1:1] Success -");
}

void Cases::StaleReplicaReOpenReply_AfterAppHostClosed()
{
    AddFT(L"SP1", L"O None 000/000/411 1:1 MS (sender:1) [N/N/I IC U N F 1:1]");

    ProcessAppHostDown();

    Test.ProcessRAPMessageAndDrain<MessageType::StatefulServiceReopenReply>(L"SP1", L"000/411 [N/I RD U 1:1] Success -");
}

void Cases::SlowProgressAfterReadQuorumClearsMessageRetryFlag()
{
    // Regression test for 11232660
    Test.UTContext.Clock.SetManualMode();

    AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/I RD U N F 1:1]");

    Test.ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/422 [I/P RD U 1:1] [P/S SB U 2:1] [S/S RD U 3:1] [S/S RD U 4:1]");

    Test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(2, L"SP1", L"411/422 [N/S SB U 2:1 2 2] Success");
    Test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(4, L"SP1", L"411/422 [N/S SB U 4:1 2 2] Success");

    Test.ResetAll();

    Test.UTContext.Clock.AdvanceTime(Test.UTContext.Config.RemoteReplicaProgressQueryWaitDuration + TimeSpan::FromSeconds(1));

    // Processing message retry should not assert because flag should have been cleared
    Test.ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(L"SP1", L"411/422 [I/P RD U 1:1] [P/S SB U 2:1] [S/S RD D 3:1] [S/S RD U 4:1]");

    Dump();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ReplicaCloseSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeleteReplicaCompletesDeleteAndSendsReply_SP"_test = [] { Cases().DeleteReplicaCompletesDeleteAndSendsReply_SP(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeleteReplicaCompletesDeleteAndSendsReply_SV"_test = [] { Cases().DeleteReplicaCompletesDeleteAndSendsReply_SV(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/RemoveInstanceSendsRemoveInstanceReply"_test = [] { Cases().RemoveInstanceSendsRemoveInstanceReply(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultPermanentDuringDeleteCompletesDelete"_test = [] { Cases().ReportFaultPermanentDuringDeleteCompletesDelete(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultTransientDuringDeleteCompletesDelete"_test = [] { Cases().ReportFaultTransientDuringDeleteCompletesDelete(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/NodeDeactivateDuringDeleteCompletesDelete"_test = [] { Cases().NodeDeactivateDuringDeleteCompletesDelete(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/AppHostDownDuringDeleteTestScenario"_test = [] { Cases().AppHostDownDuringDeleteTestScenario(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ObliterateDuringDeleteTestScenario"_test = [] { Cases().ObliterateDuringDeleteTestScenario(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultPermanentSanityTest_SP"_test = [] { Cases().ReportFaultPermanentSanityTest_SP(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultPermanentSanityTest_SV"_test = [] { Cases().ReportFaultPermanentSanityTest_SV(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultPermanentSanityTest_SL"_test = [] { Cases().ReportFaultPermanentSanityTest_SL(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultPermanentWithAppHostDown"_test = [] { Cases().ReportFaultPermanentWithAppHostDown(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultTransientWithAppHostDown"_test = [] { Cases().ReportFaultTransientWithAppHostDown(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose"_test = [] { Cases().ReportFaultWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReportFaultWithReadWriteStatusRevokedNotificationNotAcknowledgedBeforeClose"_test = [] { Cases().ReportFaultWithReadWriteStatusRevokedNotificationNotAcknowledgedBeforeClose(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateNodeWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose"_test = [] { Cases().DeactivateNodeWithReadWriteStatusRevokedNotificationAcknowledgedBeforeClose(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateNodeWithDelayedReadWriteStatusRevokedNotification"_test = [] { Cases().DeactivateNodeWithDelayedReadWriteStatusRevokedNotification(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateNodeWithAppHostDownAfterReadWriteRevokedReply"_test = [] { Cases().DeactivateNodeWithAppHostDownAfterReadWriteRevokedReply(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateNodeWithReportFaultPermanentDeactivatesNode"_test = [] { Cases().DeactivateNodeWithReportFaultPermanentDeactivatesNode(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateNodeWithAppHostDownCompletes"_test = [] { Cases().DeactivateNodeWithAppHostDownCompletes(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateNodeWithObliterate"_test = [] { Cases().DeactivateNodeWithObliterate(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateSNSanity"_test = [] { Cases().DeactivateSNSanity(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/DeactivateReadWriteStautsRevoked"_test = [] { Cases().DeactivateReadWriteStautsRevoked(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/RuntimeClosedSanity"_test = [] { Cases().RuntimeClosedSanity(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/RuntimeClosedWithAppHostDownSanity"_test = [] { Cases().RuntimeClosedWithAppHostDownSanity(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/ReplicaCloseReplyWithErrorSanity"_test = [] { Cases().ReplicaCloseReplyWithErrorSanity(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/AppHostDownDuringReportFaultPermanent"_test = [] { Cases().AppHostDownDuringReportFaultPermanent(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/AppHostDownDuringReportFaultPermanentDropReplicaIfDropThresholdHit"_test = [] { Cases().AppHostDownDuringReportFaultPermanentDropReplicaIfDropThresholdHit(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/AppHostDownDuringReplicaDelete"_test = [] { Cases().AppHostDownDuringReplicaDelete(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/AppHostDownWithReplicaCloseModeForceDelete"_test = [] { Cases().AppHostDownWithReplicaCloseModeForceDelete(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/AppHostDownDuringDroppingFTWithNodeDeactivated"_test = [] { Cases().AppHostDownDuringDroppingFTWithNodeDeactivated(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/StaleReplicaOpenReply_AfterAppHostClosed"_test = [] { Cases().StaleReplicaOpenReply_AfterAppHostClosed(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/StaleReplicaReOpenReply_AfterAppHostClosed"_test = [] { Cases().StaleReplicaReOpenReply_AfterAppHostClosed(); };
    "StateMachine/TestStateMachine_ReplicaCloseSuite/SlowProgressAfterReadQuorumClearsMessageRetryFlag"_test = [] { Cases().SlowProgressAfterReadQuorumClearsMessageRetryFlag(); };
};
}

}
