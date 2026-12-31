// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ScenarioTypes.h"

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
    const int ErrorThreshold = 3;
    const int RestartThreshold = 5;
    const std::wstring DefaultFT = L"SP1";
    const std::wstring Volatile = L"SV1";
    const ErrorCodeValue::Enum DefaultError = ErrorCodeValue::GlobalLeaseLost;
	const ErrorCodeValue::Enum RAPStateChangedOnDataLossError = ErrorCodeValue::RAProxyStateChangedOnDataLoss;
}

class TestStateMachine_ReplicaChangeRoleFailure : public StateMachineTestBase
{
protected:
    TestStateMachine_ReplicaChangeRoleFailure()
    {
        Test.UTContext.Config.ReplicaChangeRoleFailureErrorReportThreshold = ErrorThreshold;
        Test.UTContext.Config.ReplicaChangeRoleFailureRestartThreshold = RestartThreshold;
        ft_ = DefaultFT;
    }

    void ProcessUCReplyOnSwap(ErrorCodeValue::Enum err, int count)
    {
        auto msg = wformatString("411/422 [P/P RD U 1:1] [P/S RD U 1:1] [S/P RD U 2:1]  [S/S RD U 3:1] {0} C", err);
        ProcessUpdateConfigurationReply(msg, count);
    }

    void ProcessUCReplyOnFailover(ErrorCodeValue::Enum err, int count)
    {
        auto msg = wformatString(L"411/422 [S/P RD U 1:1] [S/P RD U 1:1] [P/I RD D 2:1] [S/S RD U 3:1] {0} C", err);
        ProcessUpdateConfigurationReply(msg, count);
    }

	void ProcessUCReplyOnFailoverWithDataLoss(ErrorCodeValue::Enum err, int count)
	{
		auto msg = wformatString(L"411/522 [S/P RD U 1:1 2 2] [S/P RD U 1:1 2 2] [P/I ID D 2:1] [S/I ID D 3:1] {0} C", err);
		ProcessUpdateConfigurationReply(msg, count);
	}

    void ProcessUpdateConfigurationReply(std::wstring const & message, int count)
    {
        for (int i = 0; i < count; i++)
        {
            Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(ft_, message);
        }
    }

    void ProcessCancelCatchup(ErrorCodeValue::Enum err, int count)
    {
        auto msg = wformatString(L"411/422 [P/S RD U 1:1] [P/S RD U 1:1] {0} -", err);

        for (int i = 0; i < count; i++)
        {
            Test.ProcessRAPMessageAndDrain<MessageType::CancelCatchupReplicaSetReply>(ft_, msg);
        }
    }

    void SetupReadyPrimaryReplica()
    {
        SetupReadyPrimaryReplica(DefaultFT);
    }

    void SetupReadyPrimaryReplica(std::wstring const & ft)
    {
        ft_ = ft;
        Test.AddFT(ft_, L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/S RD U N F 3:1]");
    }

    void ProcessSwapPrimary()
    {
        Test.ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(ft_, L"411/422 [P/S RD U 1:1] [S/P RD U 2:1] [S/S RD U 3:1]");
    }

    void ProcessFailover()
    {
        Test.ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(ft_, L"411/422 [S/P RD U 1:1] [P/I RD D 2:1] [S/S RD U 3:1]"); //GetLSN
        Test.ProcessRAPMessageAndDrain<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(ft_, L"411/422 [S/P RD U 1:1 1 1] Success"); //CatchUp
    }

	void ProcessFailoverWithDataLoss()
	{
		Test.ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(ft_, L"411/522 [S/P RD U 1:1] [P/I ID D 2:1] [S/I ID D 3:1]"); //GetLSN
		Test.ProcessRAPMessageAndDrain<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(ft_, L"411/522 [S/P RD U 1:1 2 2] Success"); //CatchUp
	}

    void ProcessAbortSwap()
    {
        Test.ProcessFMMessageAndDrain<MessageType::DoReconfiguration>(ft_, L"411/433 [P/P RD U 1:1] [S/S RD D 2:1] [S/S RD U 3:1]");
    }

    void ValidateFTRetryableErrorState(RetryableErrorStateName::Enum stateName, int expectedFailureCount)
    {
        Test.ValidateFTRetryableErrorState(ft_, stateName, expectedFailureCount);
    }

    void ValidateErrorHealthEvent()
    {
        Test.ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::Error, ft_, DefaultError);
    }

    void ValidateHealthEventCleared()
    {
        Test.ValidateReplicaHealthEvent(Health::ReplicaHealthEvent::ClearError, ft_, ErrorCodeValue::Success);
    }

    void Dump()
    {
        Test.DumpFT(ft_);
    }

    void ValidateFTCloseMode(ReplicaCloseMode expected)
    {
        auto & ft = Test.GetFT(ft_);

        Verify::AreEqual(expected, ft.CloseMode, wformatString("ft close mode mistmatch\r\n{0}", ft));
    }

    void VerifyRemoteReplicasAreMarkedToBeRestartedAppropriately()
    {
        auto & ft = Test.GetFT(ft_);

        auto & replicaStore = ft.Test_GetReplicaStore();

        for (auto const & it : replicaStore.ConfigurationRemoteReplicas())
        {
            if (it.IsUp && it.IsInConfiguration && it.IsReady)
            {
                // only ready and inconfig replicas 
                Verify::IsTrue(it.ToBeRestarted, wformatString("Replica ({0}) should be marked for restart if it is up, inConfig and ready.", it.ReplicaId));
            }
            else
            {
                Verify::IsTrue(!it.ToBeRestarted, wformatString("Replica ({0}) should not be marked for restart.", it.ReplicaId));
            }
        }
    }

    void ErrorReportClearedOnCancelCatchupCompletingTestHelper(ErrorCodeValue::Enum err)
    {
        SetupReadyPrimaryReplica();

        ProcessSwapPrimary();

        ProcessUCReplyOnSwap(ErrorCodeValue::GlobalLeaseLost, ErrorThreshold);

        ProcessAbortSwap();

        Test.ResetAll();
        Dump();

        ProcessCancelCatchup(err, 1);

        ValidateHealthEventCleared();
    }

    std::wstring ft_;
};

namespace StateMachine
{

namespace TestStateMachine_ReplicaChangeRoleFailureSuite
{
struct Cases : TestStateMachine_ReplicaChangeRoleFailure
{
    void GenerateHealthReportTest_SwapPrimary();
    void GenerateHealthReportTest_Failover();
    void DoNotGenerateHealthReportTest();
    void DoNotGenerateHealthReportIfErrorIsRAProxyStateChangedOnDataLoss();
    void ClearHealthReportTest();
    void VolatileReplicaIsDroppedTest();
    void RestartReplicaTest();
    void RestartReplicaNegativeTest();
    void AbortSwapSuccessClearsErrorHealthReport();
    void AbortSwapDemoteCompletClearsErrorHealthReport();
    void AbortSwapContinuesHealthReport();
    void AbortSwapFailureCausesRestart();
    void OnDataLossErrorInUpdateConfigReplyWhenSecondaryIsNotReady();
};

void Cases::GenerateHealthReportTest_SwapPrimary()
{
    SetupReadyPrimaryReplica();

    ProcessSwapPrimary();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnSwap(DefaultError, ErrorThreshold);

    ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaChangeRoleAtCatchup, ErrorThreshold);

    ValidateErrorHealthEvent();
}

void Cases::GenerateHealthReportTest_Failover()
{
    SetupReadyPrimaryReplica();

    ProcessFailover();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnFailover(DefaultError, ErrorThreshold);
    ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaChangeRoleAtCatchup, ErrorThreshold);

    ValidateErrorHealthEvent();
}

void Cases::DoNotGenerateHealthReportTest()
{
    SetupReadyPrimaryReplica();

    ProcessFailover();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnFailover(DefaultError, ErrorThreshold - 1);

    ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaChangeRoleAtCatchup, ErrorThreshold - 1);

    Test.ValidateNoReplicaHealthEvent();
}

void Cases::DoNotGenerateHealthReportIfErrorIsRAProxyStateChangedOnDataLoss()
{
	SetupReadyPrimaryReplica();

	ProcessFailoverWithDataLoss();

	Test.ResetAll();
	Dump();

	ProcessUCReplyOnFailoverWithDataLoss(RAPStateChangedOnDataLossError, ErrorThreshold);

	Test.ValidateNoReplicaHealthEvent();
}

void Cases::ClearHealthReportTest()
{
    SetupReadyPrimaryReplica();

    ProcessFailover();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnFailover(DefaultError, ErrorThreshold);
    
    ValidateFTRetryableErrorState(RetryableErrorStateName::ReplicaChangeRoleAtCatchup, ErrorThreshold);

    ValidateErrorHealthEvent();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnFailover(ErrorCodeValue::Success, 1);

    ValidateHealthEventCleared();
}

void Cases::VolatileReplicaIsDroppedTest()
{
    SetupReadyPrimaryReplica(Volatile);

    ProcessFailover();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnFailover(DefaultError, RestartThreshold);

    ValidateFTCloseMode(ReplicaCloseMode::Drop);
}

void Cases::RestartReplicaTest()
{
    SetupReadyPrimaryReplica();

    ProcessFailover();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnFailover(DefaultError, RestartThreshold);

    ValidateFTCloseMode(ReplicaCloseMode::Restart);
}

void Cases::RestartReplicaNegativeTest()
{
    SetupReadyPrimaryReplica();

    ProcessFailover();

    Test.ResetAll();
    Dump();

    ProcessUCReplyOnFailover(DefaultError, RestartThreshold - 1);

    ValidateFTCloseMode(ReplicaCloseMode::None);
}

void Cases::AbortSwapSuccessClearsErrorHealthReport()
{
    ErrorReportClearedOnCancelCatchupCompletingTestHelper(ErrorCodeValue::Success);
}

void Cases::AbortSwapDemoteCompletClearsErrorHealthReport()
{
    ErrorReportClearedOnCancelCatchupCompletingTestHelper(ErrorCodeValue::RAProxyDemoteCompleted);
}

void Cases::AbortSwapContinuesHealthReport()
{
    SetupReadyPrimaryReplica();

    ProcessSwapPrimary();

    ProcessUCReplyOnSwap(DefaultError, ErrorThreshold - 1);

    ProcessAbortSwap();

    Test.ResetAll();
    Dump();

    ProcessCancelCatchup(DefaultError, 1);

    ValidateErrorHealthEvent();
}

void Cases::AbortSwapFailureCausesRestart()
{
    SetupReadyPrimaryReplica();

    ProcessSwapPrimary();

    ProcessAbortSwap();

    Test.ResetAll();
    Dump();

    ProcessCancelCatchup(DefaultError, RestartThreshold);

    ValidateFTCloseMode(ReplicaCloseMode::Restart);
}

void Cases::OnDataLossErrorInUpdateConfigReplyWhenSecondaryIsNotReady()
{
    Test.AddFT(L"SP1", L"O Phase2_Catchup 411/000/522 1:1 CMB [P/N/S RD U N F 1:1] [S/N/P IB U N F 2:1] [S/N/S RD U N F 3:1]");

    Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", L"411/522 [P/S RD U 1:1 2 2] [S/P IC U 2:1] [S/S RD U 3:1] RAProxyStateChangedOnDataLoss C");

    VerifyRemoteReplicasAreMarkedToBeRestartedAppropriately();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/GenerateHealthReportTest_SwapPrimary"_test = [] { Cases().GenerateHealthReportTest_SwapPrimary(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/GenerateHealthReportTest_Failover"_test = [] { Cases().GenerateHealthReportTest_Failover(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/DoNotGenerateHealthReportTest"_test = [] { Cases().DoNotGenerateHealthReportTest(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/DoNotGenerateHealthReportIfErrorIsRAProxyStateChangedOnDataLoss"_test = [] { Cases().DoNotGenerateHealthReportIfErrorIsRAProxyStateChangedOnDataLoss(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/ClearHealthReportTest"_test = [] { Cases().ClearHealthReportTest(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/VolatileReplicaIsDroppedTest"_test = [] { Cases().VolatileReplicaIsDroppedTest(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/RestartReplicaTest"_test = [] { Cases().RestartReplicaTest(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/RestartReplicaNegativeTest"_test = [] { Cases().RestartReplicaNegativeTest(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/AbortSwapSuccessClearsErrorHealthReport"_test = [] { Cases().AbortSwapSuccessClearsErrorHealthReport(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/AbortSwapDemoteCompletClearsErrorHealthReport"_test = [] { Cases().AbortSwapDemoteCompletClearsErrorHealthReport(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/AbortSwapContinuesHealthReport"_test = [] { Cases().AbortSwapContinuesHealthReport(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/AbortSwapFailureCausesRestart"_test = [] { Cases().AbortSwapFailureCausesRestart(); };
    "StateMachine/TestStateMachine_ReplicaChangeRoleFailureSuite/OnDataLossErrorInUpdateConfigReplyWhenSecondaryIsNotReady"_test = [] { Cases().OnDataLossErrorInUpdateConfigReplyWhenSecondaryIsNotReady(); };
};
}

}
