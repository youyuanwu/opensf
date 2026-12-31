// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Utility.ReaderTypes.h"
#include "Test.Utility.CommitTypeDescriptionUtility.h"
#include "Test.Utility.StubUpdateContext.h"
#include "Test.Utility.TestBase.h"
#include "Test.Utility.FMMessageStateHolder.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

namespace
{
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

class TestUnit_EndpointPublishState : public TestBase
{
protected:
    TestUnit_EndpointPublishState()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestUnit_EndpointPublishState()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void InvokeStart()
    {
        // for the purpose of testing endpoint publish it is sufficient to start and finish a failover reconfig
        auto context = CreateContext();
        reconfigState_->Start(ReconfigurationType::Failover, TimeSpan::Zero, GetClock());
        endpointPublishState_->StartReconfiguration(context);
    }

    void InvokeClear()
    {
        auto context = CreateContext();
        endpointPublishState_->Clear(context);
    }

    void FinishReconfig()
    {
        auto context = CreateContext();
        reconfigState_->FinishWithChangeConfiguration(Default::GetInstance().NodeInstance, GetClock(), context.ActionQueue);
    }

    void InvokeEndpointUpdate()
    {
        auto context = CreateContext();
        wasMessageSent_ = endpointPublishState_->OnEndpointUpdated(GetClock(), context);
    }

    void InvokeTimer()
    {
        auto context = CreateContext();
        endpointPublishState_->OnReconfigurationTimer(GetClock(), context, wasMessageSent_, wasRetryRequired_);
    }

    void InvokeFmReply()
    {
        auto context = CreateContext();
        endpointPublishState_->OnFmReply(context);
    }

    void VerifyState(StateExpectation::Enum expectation)
    {
        auto isEndpointPublishPending = endpointPublishState_->IsEndpointPublishPending;
        auto actualMessageStage = fmMessageState_.FMMessageStateObj.MessageStage;

        bool expectedIsEndpointPublishPending = expectation != StateExpectation::None && expectation != StateExpectation::Complete;
        FMMessageStage::Enum expectedMessageStage = expectation == StateExpectation::PublishAndMessagePending ? FMMessageStage::EndpointAvailable : FMMessageStage::None;
        Verify::AreEqualLogOnError(expectedIsEndpointPublishPending, isEndpointPublishPending, L"IsEndpointUpdatePending");
        Verify::AreEqualLogOnError(expectedMessageStage, actualMessageStage, L"Messagestage");
    }

    void VerifyMessageSent(bool expected)
    {
        Verify::AreEqual(expected, wasMessageSent_, L"Wasmessagesent");
    }

    void VerifyMessageSentAndRetryRequired(bool expectedWasMessageSent, bool expectedWasRetryRequired)
    {
        VerifyMessageSent(expectedWasMessageSent);

        Verify::AreEqual(expectedWasRetryRequired, wasRetryRequired_, L"WasRetryRequired");
    }

    void AdvanceTime()
    {
        GetClock().AdvanceTime(utContext_->Config.MaxWaitBeforePublishEndpointDuration);
    }

    TestClock & GetClock()
    {
        return utContext_->Clock;
    }

    UnitTestContextUPtr utContext_;
    FailoverUnitDescription ftDesc_;
    ServiceDescription sdDesc_;
    std::unique_ptr<ReconfigurationState> reconfigState_;
    FMMessageStateHolder fmMessageState_;
    std::unique_ptr<EndpointPublishState> endpointPublishState_;
    StopwatchTime start_;

    bool wasMessageSent_;
    bool wasRetryRequired_;
};

bool TestUnit_EndpointPublishState::TestSetup()
{
    utContext_ = UnitTestContext::Create();
    reconfigState_ = std::make_unique<ReconfigurationState>(&ftDesc_, &sdDesc_);
    
    endpointPublishState_ = std::make_unique<EndpointPublishState>(&utContext_->Config.MaxWaitBeforePublishEndpointDurationEntry, reconfigState_.get(), &fmMessageState_.FMMessageStateObj);

    start_ = utContext_->Clock.SetManualMode();
    wasMessageSent_ = false;
    wasRetryRequired_ = false;
    return true;
}

bool TestUnit_EndpointPublishState::TestCleanup()
{
    return utContext_->Cleanup();
}

namespace Unit
{

namespace TestUnit_EndpointPublishStateSuite
{
struct Cases : TestUnit_EndpointPublishState
{
    void StartingAReconfigurationIsNoChange();
    void FinishOfReconfigWithNoPrimaryEndpointIsNoChange();
    void StartAfterMultipleReconfigurationsIsNoChange();
    void EndpointUpdateBeforeTimerDoesNotSendMessage();
    void EndpointUpdateAfterTimerSendsMessage();
    void EndpointUpdateAfterEndpointUpdateAndPublishSendsMessage();
    void MultipleEndpointUpdateAfterPublishSendsOnlyOneMessage();
    void TimerBeforeEndpointUpdateIsNoop();
    void MultipleTimerBeforeEndpointUpdateIsNoop();
    void TimerAfterEndpointUpdateButBeforePublishInterval();
    void MultipleTimerAfterEndpointUpdateButBeforePublishInterval();
    void TimerAfterPublishIntervalSendsMessage();
    void MultipleTimerAfterPublish();
    void ClearAfterEndpointUpdate();
    void TimerAfterFmReply();
    void UpdateAfterFmReply();
    void MultipleFmReply();
    void NextReconfigurationAfterFmReply();
    void NextReconfigurationAfterClear();
};

void Cases::StartingAReconfigurationIsNoChange()
{
    InvokeStart();

    VerifyState(StateExpectation::None);

    VerifyNoCommit();
}

void Cases::FinishOfReconfigWithNoPrimaryEndpointIsNoChange()
{
    InvokeStart();

    InvokeClear();

    VerifyState(StateExpectation::None);

    VerifyNoCommit();
}

void Cases::StartAfterMultipleReconfigurationsIsNoChange()
{
    InvokeStart();

    InvokeClear();

    InvokeStart();

    VerifyState(StateExpectation::None);

    VerifyNoCommit();
}

void Cases::EndpointUpdateBeforeTimerDoesNotSendMessage()
{
    InvokeStart();

    InvokeEndpointUpdate();

    VerifyInMemoryCommit();

    VerifyMessageSent(false);
}

void Cases::EndpointUpdateAfterTimerSendsMessage()
{
    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    VerifyInMemoryCommit();

    VerifyMessageSent(true);
}

void Cases::EndpointUpdateAfterEndpointUpdateAndPublishSendsMessage()
{
    InvokeStart();

    InvokeEndpointUpdate();

    AdvanceTime();

    InvokeEndpointUpdate();

    VerifyInMemoryCommit();

    VerifyMessageSent(true);
}

void Cases::MultipleEndpointUpdateAfterPublishSendsOnlyOneMessage()
{
    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    InvokeEndpointUpdate();

    VerifyNoCommit();

    VerifyMessageSent(false);
}

void Cases::TimerBeforeEndpointUpdateIsNoop()
{
    InvokeStart();

    InvokeTimer();

    VerifyMessageSentAndRetryRequired(false, false);

    VerifyNoCommit();
}

void Cases::MultipleTimerBeforeEndpointUpdateIsNoop()
{
    InvokeStart();

    InvokeTimer();

    InvokeTimer();

    VerifyMessageSentAndRetryRequired(false, false);

    VerifyNoCommit();
}

void Cases::TimerAfterEndpointUpdateButBeforePublishInterval()
{
    InvokeStart();

    InvokeEndpointUpdate();

    InvokeTimer();

    VerifyMessageSentAndRetryRequired(false, true);

    VerifyNoCommit();
}

void Cases::MultipleTimerAfterEndpointUpdateButBeforePublishInterval()
{
    InvokeStart();

    InvokeEndpointUpdate();

    InvokeTimer();

    InvokeTimer();

    VerifyMessageSentAndRetryRequired(false, true);

    VerifyNoCommit();
}

void Cases::TimerAfterPublishIntervalSendsMessage()
{
    InvokeStart();

    InvokeEndpointUpdate();

    AdvanceTime();

    InvokeTimer();

    VerifyMessageSentAndRetryRequired(true, false);

    VerifyInMemoryCommit();
}

void Cases::MultipleTimerAfterPublish()
{
    InvokeStart();

    InvokeEndpointUpdate();

    AdvanceTime();

    InvokeTimer();

    InvokeTimer();

    VerifyMessageSentAndRetryRequired(false, false);

    VerifyNoCommit();
}

void Cases::ClearAfterEndpointUpdate()
{
    InvokeStart();

    InvokeEndpointUpdate();

    InvokeClear();

    VerifyInMemoryCommit();

    InvokeStart();

    VerifyNoCommit();
}

void Cases::TimerAfterFmReply()
{
    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    InvokeFmReply();

    VerifyInMemoryCommit();

    InvokeTimer();

    VerifyMessageSentAndRetryRequired(false, false);

    VerifyNoCommit();
}

void Cases::UpdateAfterFmReply()
{
    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    InvokeFmReply();

    InvokeEndpointUpdate();

    VerifyMessageSent(false);

    VerifyNoCommit();
}

void Cases::MultipleFmReply()
{
    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    InvokeFmReply();

    InvokeFmReply();

    VerifyNoCommit();
}

void Cases::NextReconfigurationAfterFmReply()
{
    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    InvokeFmReply();

    FinishReconfig();

    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    VerifyMessageSent(true);
}

void Cases::NextReconfigurationAfterClear()
{
    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    InvokeClear();

    FinishReconfig();

    InvokeStart();

    AdvanceTime();

    InvokeEndpointUpdate();

    VerifyMessageSent(true);
}


static const boost::ut::suite<"Unit/TestUnit_EndpointPublishStateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestUnit_EndpointPublishStateSuite/StartingAReconfigurationIsNoChange"_test = [] { Cases().StartingAReconfigurationIsNoChange(); };
    "Unit/TestUnit_EndpointPublishStateSuite/FinishOfReconfigWithNoPrimaryEndpointIsNoChange"_test = [] { Cases().FinishOfReconfigWithNoPrimaryEndpointIsNoChange(); };
    "Unit/TestUnit_EndpointPublishStateSuite/StartAfterMultipleReconfigurationsIsNoChange"_test = [] { Cases().StartAfterMultipleReconfigurationsIsNoChange(); };
    "Unit/TestUnit_EndpointPublishStateSuite/EndpointUpdateBeforeTimerDoesNotSendMessage"_test = [] { Cases().EndpointUpdateBeforeTimerDoesNotSendMessage(); };
    "Unit/TestUnit_EndpointPublishStateSuite/EndpointUpdateAfterTimerSendsMessage"_test = [] { Cases().EndpointUpdateAfterTimerSendsMessage(); };
    "Unit/TestUnit_EndpointPublishStateSuite/EndpointUpdateAfterEndpointUpdateAndPublishSendsMessage"_test = [] { Cases().EndpointUpdateAfterEndpointUpdateAndPublishSendsMessage(); };
    "Unit/TestUnit_EndpointPublishStateSuite/MultipleEndpointUpdateAfterPublishSendsOnlyOneMessage"_test = [] { Cases().MultipleEndpointUpdateAfterPublishSendsOnlyOneMessage(); };
    "Unit/TestUnit_EndpointPublishStateSuite/TimerBeforeEndpointUpdateIsNoop"_test = [] { Cases().TimerBeforeEndpointUpdateIsNoop(); };
    "Unit/TestUnit_EndpointPublishStateSuite/MultipleTimerBeforeEndpointUpdateIsNoop"_test = [] { Cases().MultipleTimerBeforeEndpointUpdateIsNoop(); };
    "Unit/TestUnit_EndpointPublishStateSuite/TimerAfterEndpointUpdateButBeforePublishInterval"_test = [] { Cases().TimerAfterEndpointUpdateButBeforePublishInterval(); };
    "Unit/TestUnit_EndpointPublishStateSuite/MultipleTimerAfterEndpointUpdateButBeforePublishInterval"_test = [] { Cases().MultipleTimerAfterEndpointUpdateButBeforePublishInterval(); };
    "Unit/TestUnit_EndpointPublishStateSuite/TimerAfterPublishIntervalSendsMessage"_test = [] { Cases().TimerAfterPublishIntervalSendsMessage(); };
    "Unit/TestUnit_EndpointPublishStateSuite/MultipleTimerAfterPublish"_test = [] { Cases().MultipleTimerAfterPublish(); };
    "Unit/TestUnit_EndpointPublishStateSuite/ClearAfterEndpointUpdate"_test = [] { Cases().ClearAfterEndpointUpdate(); };
    "Unit/TestUnit_EndpointPublishStateSuite/TimerAfterFmReply"_test = [] { Cases().TimerAfterFmReply(); };
    "Unit/TestUnit_EndpointPublishStateSuite/UpdateAfterFmReply"_test = [] { Cases().UpdateAfterFmReply(); };
    "Unit/TestUnit_EndpointPublishStateSuite/MultipleFmReply"_test = [] { Cases().MultipleFmReply(); };
    "Unit/TestUnit_EndpointPublishStateSuite/NextReconfigurationAfterFmReply"_test = [] { Cases().NextReconfigurationAfterFmReply(); };
    "Unit/TestUnit_EndpointPublishStateSuite/NextReconfigurationAfterClear"_test = [] { Cases().NextReconfigurationAfterClear(); };
};
}

}
    
