// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include "Common/FormatHandler.h"
#include "Common/ConfigEntry.h"
#include "Common/EnumTrace.h"
#include "FMMessageStage.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

namespace
{
    std::wstring const ShortName = L"SP1";

    namespace State
    {
        std::wstring const Closed(L"C None 000/000/411 1:1 -");
        std::wstring const OpeningPrimary(L"O None 411/000/422 1:1 MS [N/N/P IB U N F 1:1]");
        std::wstring const Ready(L"O None 000/000/422 1:1 CM [N/N/P RD U N F 1:1] [N/N/S RD U N F 2:1]");
        std::wstring const NormalReconfigPhase2Catchup(L"O Phase2_Catchup 411/000/412 1:1 CMN [P/N/P RD U N F 1:1] [I/N/S RD U N F 2:1]");
        std::wstring const SwapReconfigPhase2Catchup(L"O Phase2_Catchup 411/000/422 1:1 CMN [P/N/S RD U N F 1:1] [S/N/P RD U N F 2:1]");
        std::wstring const PromoteReconfigPhase2Catchup(L"O Phase2_Catchup 411/000/422 1:1 CMN [S/N/P RD U N F 1:1] [P/N/S RD U N F 2:1]");
        std::wstring const PromoteReconfigPhase3Deactivate(L"O Phase3_Deactivate 411/422/422 1:1 CMN [S/P/P RD U N F 1:1] [P/S/S RD U N F 2:1]");
    }

    namespace UCReply
    {
        std::wstring const NormalReconfigPhase2 = L"411/412 [P/P RD U 1:1] [P/P RD U 1:1] [I/S RD U 2:1] Success C";
        std::wstring const SwapReconfigPhase2 = L"411/422 [P/S RD U 1:1] [P/S RD U 1:1] [S/P RD U 2:1] Success C";
        std::wstring const PromoteReconfigPhase2 = L"411/422 [S/P RD U 1:1] [S/P RD U 1:1] [P/S RD U 2:1] Success C";
        std::wstring const PromoteReconfigPhase3 = L"411/422 [S/P RD U 1:1] [S/P RD U 1:1] [P/S RD U 2:1] Success -";
    }

    namespace StateExpectation
    {
        enum Enum
        {
            None,
            PublishPending,
            PublishAndMessagePending,
            Complete
        };
    }
}

class TestStateMachine_EndpointPublish : public StateMachineTestBase
{
protected:
    TestStateMachine_EndpointPublish()
    {
        Test.UTContext.Clock.SetManualMode();
    }

    void ResetAndFireReconfigTimer()
    {
        Test.ResetAll();
        FireReconfigTimer();
    }

    void DumpFT()
    {
        Test.DumpFT(ShortName);
    }

    void FireReconfigTimer()
    {
        Test.StateItemHelpers.ReconfigurationMessageRetryHelper.RequestWork();
        Test.DrainJobQueues();
    }

    void AddFT(std::wstring const & state)
    {
        Test.AddFT(ShortName, state);

        if (state == State::NormalReconfigPhase2Catchup)
        {
            ucReply_ = UCReply::NormalReconfigPhase2;
        }
        else if (state == State::SwapReconfigPhase2Catchup)
        {
            ucReply_ = UCReply::SwapReconfigPhase2;
        }
        else if (state == State::PromoteReconfigPhase2Catchup)
        {
            ucReply_ = UCReply::PromoteReconfigPhase2;
        }
        else if (state == State::PromoteReconfigPhase3Deactivate)
        {
            ucReply_ = UCReply::PromoteReconfigPhase3;
        }

        if (GetFT().IsReconfiguring)
        {
            SetReconfigStartTimeToNow();
        }
    }

    void ProcessAppHostDown()
    {
        Test.ProcessAppHostClosedAndDrain(ShortName);
    }

    void ProcessUCReply()
    {
        Verify::IsTrueLogOnError(!ucReply_.empty(), L"UC reply cannot be empty");
        Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(L"SP1", ucReply_);
    }

    void ProcessProxyEndpointUpdate()
    {
        ProcessProxyEndpointUpdate(L"422");
    }

    void ProcessProxyEndpointUpdate(std::wstring const & ccEpoch)
    {
        auto msg = wformatString("000/{0} [N/P RD U 1:1 zxc]", ccEpoch);

        Test.ProcessRAPMessageAndDrain<MessageType::ProxyReplicaEndpointUpdated>(ShortName, msg);
    }

    void ProcessReplicaEndpointUpdateReply()
    {
        ProcessReplicaEndpointUpdateReply(L"422", L"Success");
    }

    void ProcessReplicaEndpointUpdateReply(std::wstring const & ccEpoch, std::wstring const & errorCode)
    {
        auto msg = wformatString("000/{0} [N/P RD U 1:1] {1}", ccEpoch, errorCode);

        Test.ProcessFMMessageAndDrain<MessageType::ReplicaEndpointUpdatedReply>(ShortName, msg);
    }
    
    void SetReconfigStartTimeToNow()
    {
        auto time = GetClock().SetManualMode();

        GetFT().Test_GetReconfigurationState().Test_SetStartTime(time);
    }

    void AdvanceTimeByConfiguration()
    {
        auto value = Test.UTContext.Config.MaxWaitBeforePublishEndpointDuration;
        GetClock().AdvanceTime(value);
    }

    void VerifyState(StateExpectation::Enum expectation)
    {
        auto isEndpointPublishPending = GetFT().IsEndpointPublishPending;
        auto actualMessageStage = GetFT().FMMessageStage;

        bool expectedIsEndpointPublishPending = expectation != StateExpectation::None && expectation != StateExpectation::Complete;
        FMMessageStage::Enum expectedMessageStage = expectation == StateExpectation::PublishAndMessagePending ? FMMessageStage::EndpointAvailable : FMMessageStage::None;
        Verify::AreEqualLogOnError(expectedIsEndpointPublishPending, isEndpointPublishPending, L"IsEndpointUpdatePending");
        Verify::AreEqualLogOnError(expectedMessageStage, actualMessageStage, L"Messagestage");
    }

    void VerifyNoFMMessage()
    {
        Test.ValidateNoFMMessages();
    }

    void VerifyFMMessage()
    {
        Test.ValidateFMMessage<MessageType::ReplicaEndpointUpdated>();
    }

    void NoopTestHelper(std::wstring const & state, MessageType::Enum type)
    {
        AddFT(state);

        AdvanceTimeByConfiguration();

        if (type == MessageType::UpdateConfiguration)
        {
            ProcessUCReply();
        }
        else if (type == MessageType::ProxyReplicaEndpointUpdated)
        {
            ProcessProxyEndpointUpdate();
        }

        VerifyState(StateExpectation::None);

        VerifyNoFMMessage();
    }

    void FMReplyStaleTestHelper(std::wstring const & ccEpoch, std::wstring const & errorCode)
    {
        AddFT(State::PromoteReconfigPhase2Catchup);

        AdvanceTimeByConfiguration();

        ProcessProxyEndpointUpdate();

        ProcessReplicaEndpointUpdateReply(ccEpoch, errorCode);

        VerifyState(StateExpectation::PublishAndMessagePending);
    }

    void SetupForEndpointReplyTest()
    {
        AddFT(State::PromoteReconfigPhase2Catchup);

        AdvanceTimeByConfiguration();

        ProcessProxyEndpointUpdate();

        ProcessReplicaEndpointUpdateReply();
    }

    TestClock & GetClock()
    {
        return Test.UTContext.Clock;
    }

    FailoverUnit & GetFT()
    {
        return Test.GetFT(ShortName);
    }

    std::wstring ucReply_;
};

namespace StateMachine
{

namespace TestStateMachine_EndpointPublishSuite
{
struct Cases : TestStateMachine_EndpointPublish
{
    void EndpointUpdateToFMMessageContentsTest();
    void EndpointUpdateReplyToRAPMessageContentsTest();
    void PublishPending_UCReplyDuringPhase2Catchup();
    void PublishPending_ProxyEndpointUpdateDuringPhase2Catchup();
    void PublishAndMessagePending_MessageAfterTimeout();
    void PublishAndMessagePending_TimeoutAfterEndpointUpdate();
    void Noop_UCReply_DuringPhase2Swap();
    void Noop_UCReply_DuringPhase2Other();
    void Noop_UCReply_DuringPhase3();
    void Noop_ProxyEndpointUpdate_DuringPhase2Swap();
    void Noop_ProxyEndpointUpdate_DuringPhase2Other();
    void Noop_ProxyEndpointUpdate_DuringPhase3();
    void Noop_ProxyEndpointUpdate_StaleEpoch();
    void Noop_ProxyEndpointUpdate_NotReconfiguring();
    void Noop_ProxyEndpointUpdateAfterAcknowledgement();
    void ProxyEndpointReplyIsSent_EvenIfStale();
    void Timer_PublishPending_DoesNotSendMessage();
    void Timer_None_Noop();
    void Timer_Complete_Noop();
    void Reply_Stale_IfError();
    void Reply_Stale_IfEpochMismatch();
    void Reply_Ignored_IfEndpointUpdateNotPending();
    void Reply_Duplicate();
    void Reply_Processed();
    void ReconfigurationCompleteClearsEndpointPublish();
    void MultipleReconfigurationsWork();
};

void Cases::EndpointUpdateToFMMessageContentsTest()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    ProcessProxyEndpointUpdate(L"422");

    AdvanceTimeByConfiguration();

    ResetAndFireReconfigTimer();

    Test.ValidateFMMessage<MessageType::ReplicaEndpointUpdated>(L"SP1", L"411/422 [S/P RD U 1:1 -1 -1 (1.0:1.0:1) zxc]");
}

void Cases::EndpointUpdateReplyToRAPMessageContentsTest()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    ProcessProxyEndpointUpdate();

    Test.ValidateRAPMessage<MessageType::ProxyReplicaEndpointUpdatedReply>(L"SP1", L"000/422 [N/P RD U 1:1 -1 -1 (1.0:1.0:1) zxc]");
}

void Cases::PublishPending_UCReplyDuringPhase2Catchup()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    ProcessUCReply();

    VerifyState(StateExpectation::PublishPending);

    VerifyNoFMMessage();
}

void Cases::PublishPending_ProxyEndpointUpdateDuringPhase2Catchup()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    ProcessProxyEndpointUpdate();

    VerifyState(StateExpectation::PublishPending);

    VerifyNoFMMessage();
}

void Cases::PublishAndMessagePending_MessageAfterTimeout()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    AdvanceTimeByConfiguration();

    ProcessProxyEndpointUpdate();

    VerifyState(StateExpectation::PublishAndMessagePending);

    VerifyFMMessage();
}

void Cases::PublishAndMessagePending_TimeoutAfterEndpointUpdate()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    ProcessProxyEndpointUpdate();

    AdvanceTimeByConfiguration();

    ResetAndFireReconfigTimer();

    VerifyState(StateExpectation::PublishAndMessagePending);

    VerifyFMMessage();
}

void Cases::Noop_UCReply_DuringPhase2Swap()
{
    NoopTestHelper(State::SwapReconfigPhase2Catchup, MessageType::UpdateConfiguration);
}

void Cases::Noop_UCReply_DuringPhase2Other()
{
    NoopTestHelper(State::NormalReconfigPhase2Catchup, MessageType::UpdateConfiguration);
}

void Cases::Noop_UCReply_DuringPhase3()
{
    NoopTestHelper(State::PromoteReconfigPhase3Deactivate, MessageType::UpdateConfiguration);
}

void Cases::Noop_ProxyEndpointUpdate_DuringPhase2Swap()
{
    NoopTestHelper(State::SwapReconfigPhase2Catchup, MessageType::ProxyReplicaEndpointUpdated);
}

void Cases::Noop_ProxyEndpointUpdate_DuringPhase2Other()
{
    NoopTestHelper(State::NormalReconfigPhase2Catchup, MessageType::ProxyReplicaEndpointUpdated);
}

void Cases::Noop_ProxyEndpointUpdate_DuringPhase3()
{
    NoopTestHelper(State::PromoteReconfigPhase3Deactivate, MessageType::ProxyReplicaEndpointUpdated);
}

void Cases::Noop_ProxyEndpointUpdate_StaleEpoch()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    AdvanceTimeByConfiguration();

    ProcessProxyEndpointUpdate(L"411");

    VerifyState(StateExpectation::None);

    VerifyNoFMMessage();
}

void Cases::Noop_ProxyEndpointUpdate_NotReconfiguring()
{
    AddFT(State::Ready);

    AdvanceTimeByConfiguration();

    ProcessProxyEndpointUpdate();

    VerifyState(StateExpectation::None);

    VerifyNoFMMessage();
}

void Cases::Noop_ProxyEndpointUpdateAfterAcknowledgement()
{
    SetupForEndpointReplyTest();

    Test.ResetAll();

    ProcessProxyEndpointUpdate();

    VerifyState(StateExpectation::Complete);

    VerifyNoFMMessage();
}

void Cases::ProxyEndpointReplyIsSent_EvenIfStale()
{
    AddFT(State::Ready);

    ProcessProxyEndpointUpdate();

    Test.ValidateRAPMessage<MessageType::ProxyReplicaEndpointUpdatedReply>(ShortName);
}

void Cases::Timer_PublishPending_DoesNotSendMessage()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    ProcessProxyEndpointUpdate();

    ResetAndFireReconfigTimer();

    VerifyState(StateExpectation::PublishPending);

    VerifyNoFMMessage();
}

void Cases::Timer_None_Noop()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    AdvanceTimeByConfiguration();

    ResetAndFireReconfigTimer();

    VerifyState(StateExpectation::None);

    VerifyNoFMMessage();
}

void Cases::Timer_Complete_Noop()
{
    SetupForEndpointReplyTest();

    ResetAndFireReconfigTimer();

    VerifyState(StateExpectation::Complete);

    VerifyNoFMMessage();
}

void Cases::Reply_Stale_IfError()
{
    FMReplyStaleTestHelper(L"422", L"GlobalLeaseLost");
}

void Cases::Reply_Stale_IfEpochMismatch()
{
    FMReplyStaleTestHelper(L"411", L"Success");
}

void Cases::Reply_Ignored_IfEndpointUpdateNotPending()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    AdvanceTimeByConfiguration();

    ProcessProxyEndpointUpdate();

    ProcessAppHostDown();

    ProcessReplicaEndpointUpdateReply(L"422", L"Success");

    DumpFT();

    Verify::AreEqual(FMMessageStage::ReplicaDown, GetFT().FMMessageStage, L"Endpoint state");
}

void Cases::Reply_Duplicate()
{
    SetupForEndpointReplyTest();

    Test.ResetAll();

    ProcessReplicaEndpointUpdateReply();

    VerifyState(StateExpectation::Complete);
}

void Cases::Reply_Processed()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    AdvanceTimeByConfiguration();

    ProcessProxyEndpointUpdate();

    Test.ResetAll();

    ProcessReplicaEndpointUpdateReply();

    VerifyState(StateExpectation::Complete);

    VerifyNoFMMessage();
}

void Cases::ReconfigurationCompleteClearsEndpointPublish()
{
    AddFT(State::PromoteReconfigPhase2Catchup);

    AdvanceTimeByConfiguration();

    ProcessUCReply();

    DumpFT();

    Test.ProcessRemoteRAMessageAndDrain<MessageType::ActivateReply>(2, ShortName, L"411/422 [P/S RD U 2:1] Success");
    
    DumpFT();

    Test.ProcessRAPMessageAndDrain<MessageType::UpdateConfigurationReply>(ShortName, L"411/422 [S/P RD U 1:1] [S/P RD U 1:1] [P/S RD U 2:1] Success ER");

    DumpFT();

    VerifyState(StateExpectation::None);
}
void Cases::MultipleReconfigurationsWork()
{
    
}

static const boost::ut::suite<"StateMachine/TestStateMachine_EndpointPublishSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_EndpointPublishSuite/EndpointUpdateToFMMessageContentsTest"_test = [] { Cases().EndpointUpdateToFMMessageContentsTest(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/EndpointUpdateReplyToRAPMessageContentsTest"_test = [] { Cases().EndpointUpdateReplyToRAPMessageContentsTest(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/PublishPending_UCReplyDuringPhase2Catchup"_test = [] { Cases().PublishPending_UCReplyDuringPhase2Catchup(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/PublishPending_ProxyEndpointUpdateDuringPhase2Catchup"_test = [] { Cases().PublishPending_ProxyEndpointUpdateDuringPhase2Catchup(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/PublishAndMessagePending_MessageAfterTimeout"_test = [] { Cases().PublishAndMessagePending_MessageAfterTimeout(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/PublishAndMessagePending_TimeoutAfterEndpointUpdate"_test = [] { Cases().PublishAndMessagePending_TimeoutAfterEndpointUpdate(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_UCReply_DuringPhase2Swap"_test = [] { Cases().Noop_UCReply_DuringPhase2Swap(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_UCReply_DuringPhase2Other"_test = [] { Cases().Noop_UCReply_DuringPhase2Other(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_UCReply_DuringPhase3"_test = [] { Cases().Noop_UCReply_DuringPhase3(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_ProxyEndpointUpdate_DuringPhase2Swap"_test = [] { Cases().Noop_ProxyEndpointUpdate_DuringPhase2Swap(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_ProxyEndpointUpdate_DuringPhase2Other"_test = [] { Cases().Noop_ProxyEndpointUpdate_DuringPhase2Other(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_ProxyEndpointUpdate_DuringPhase3"_test = [] { Cases().Noop_ProxyEndpointUpdate_DuringPhase3(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_ProxyEndpointUpdate_StaleEpoch"_test = [] { Cases().Noop_ProxyEndpointUpdate_StaleEpoch(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_ProxyEndpointUpdate_NotReconfiguring"_test = [] { Cases().Noop_ProxyEndpointUpdate_NotReconfiguring(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Noop_ProxyEndpointUpdateAfterAcknowledgement"_test = [] { Cases().Noop_ProxyEndpointUpdateAfterAcknowledgement(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/ProxyEndpointReplyIsSent_EvenIfStale"_test = [] { Cases().ProxyEndpointReplyIsSent_EvenIfStale(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Timer_PublishPending_DoesNotSendMessage"_test = [] { Cases().Timer_PublishPending_DoesNotSendMessage(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Timer_None_Noop"_test = [] { Cases().Timer_None_Noop(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Timer_Complete_Noop"_test = [] { Cases().Timer_Complete_Noop(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Reply_Stale_IfError"_test = [] { Cases().Reply_Stale_IfError(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Reply_Stale_IfEpochMismatch"_test = [] { Cases().Reply_Stale_IfEpochMismatch(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Reply_Ignored_IfEndpointUpdateNotPending"_test = [] { Cases().Reply_Ignored_IfEndpointUpdateNotPending(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Reply_Duplicate"_test = [] { Cases().Reply_Duplicate(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/Reply_Processed"_test = [] { Cases().Reply_Processed(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/ReconfigurationCompleteClearsEndpointPublish"_test = [] { Cases().ReconfigurationCompleteClearsEndpointPublish(); };
    "StateMachine/TestStateMachine_EndpointPublishSuite/MultipleReconfigurationsWork"_test = [] { Cases().MultipleReconfigurationsWork(); };
};
}

}
