// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Utility.CommitTypeDescriptionUtility.h"
#include "Test.Utility.StubUpdateContext.h"
#include "Test.Utility.TestBase.h"
#include "Test.Infrastructure.TestEntity.h"
#include "Test.Infrastructure.Utility.h"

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
using namespace Node;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

namespace
{
    const int DefaultReopenSuccessWaitIntervalInSeconds = 5;
    const EntitySetIdentifier DefaultSetId = EntitySetIdentifier(EntitySetName::ReplicaDown, FailoverManagerId(true));
}

class TestUnitPendingReplicaUploadState : public TestBase
{
protected:
    TestUnitPendingReplicaUploadState() : lastResult_(FailoverManagerId(true))
    {
        expect(TestSetup()) << fatal;
    }

    bool TestSetup();

    Infrastructure::EntityEntryBaseList GetList(int count)
    {
        Infrastructure::EntityEntryBaseList rv;

        switch (count)
        {
        case 2:
            rv.push_back(entity2_);
            [[fallthrough]];
        case 1:
            rv.push_back(entity1_);
            [[fallthrough]];
        case 0:
            break;
        default:
            Verify::Fail(L"Only have two entities right now");
            break;
        }

        return rv;
    }

    void OnNodeUpAckProcessed(int ftCount, bool isDeferredRequired)
    {
        auto & set = GetSet();
        
        for (auto const & it : GetList(ftCount))
        {
            set.Test_FTSet.insert(it);
        }

        nodeUpAckTime_ = Stopwatch::Now();
        lastApiTime_ = nodeUpAckTime_;
        lastResult_ = state_->OnNodeUpAckProcessed(L"a", nodeUpAckTime_, isDeferredRequired);
    }

    void VerifySendLastReplicaUp()
    {
        VerifyResult(true, false);
    }

    void VerifyNoOp()
    {
        VerifyResult(false, false);
    }

    void VerifyDeferred(int count)
    {
        VerifyResult(false, true);

        auto expected = GetList(count);
        auto actual = lastResult_.Entities;
        
        std::sort(expected.begin(), expected.end());
        std::sort(actual.begin(), actual.end());

        Verify::VectorStrict(expected, actual);
    }

    void VerifyComplete()
    {
        Verify::IsTrue(state_->IsComplete, L"IsComplete");
    }

    void VerifyResult(bool sendLastReplicaUp, bool invokeUpload)
    {
        Verify::AreEqual(sendLastReplicaUp, lastResult_.SendLastReplicaUp, L"Send Last Replica Up");
        Verify::AreEqual(invokeUpload, lastResult_.InvokeUploadOnEntities, L"Invoke upload");
        Verify::AreEqual(!invokeUpload, lastResult_.Entities.empty(), L"Entities");
        Verify::AreEqual(DefaultSetId.FailoverManager, lastResult_.TraceDataObj.Owner, L"Owner");
        Verify::AreEqual(state_->IsComplete, lastResult_.TraceDataObj.IsComplete, L"IsComplete");
        Verify::AreEqual(GetSet().Size, lastResult_.TraceDataObj.PendingReplicaCount, L"Pending count");
        Verify::AreEqual(lastApiTime_ - nodeUpAckTime_, lastResult_.TraceDataObj.Elapsed, L"Elapsed");
    }

    void OnTimer(int secondsSinceNodeUpAck)
    {
        lastResult_ = state_->OnTimer(L"a", GetTime(secondsSinceNodeUpAck));
    }

    void OnTimerAfterInterval(int secondsAfterReopenSuccessWaitInterval)
    {
        OnTimer(static_cast<int>(DefaultReopenSuccessWaitIntervalInSeconds + secondsAfterReopenSuccessWaitInterval));
    }

    void OnReply()
    {
        lastResult_ = state_->OnLastReplicaUpReply(L"A", GetTime(2992));
    }

    StopwatchTime GetTime(int secondsSinceNodeUpAck)
    {
        lastApiTime_ = nodeUpAckTime_ + TimeSpan::FromSeconds(secondsSinceNodeUpAck);
        return lastApiTime_;
    }

    void AcknowledgeAll()
    {
        GetSet().Test_FTSet.clear();
    }

protected:
    EntitySet & GetSet()
    {
        return setCollection_.Get(DefaultSetId).Set;
    }

    StopwatchTime lastApiTime_;
    StopwatchTime nodeUpAckTime_;
    TestEntityEntrySPtr entity1_;
    TestEntityEntrySPtr entity2_;
    TimeSpanConfigEntry config_;
    std::unique_ptr<PendingReplicaUploadState> state_;
    EntitySetCollection setCollection_;
    PendingReplicaUploadState::Action lastResult_;
    Storage::Api::IKeyValueStoreSPtr store_;
};

bool TestUnitPendingReplicaUploadState::TestSetup()
{
    ConfigurationManager().InitializeAssertConfig(true);

    store_ = std::make_shared<Storage::InMemoryKeyValueStore>();
    config_.Test_SetValue(TimeSpan::FromSeconds(DefaultReopenSuccessWaitIntervalInSeconds));
    EntitySet::Parameters setParams(L"a", DefaultSetId, nullptr);
    state_ = std::make_unique<PendingReplicaUploadState>(setParams, setCollection_, config_);
    entity1_ = CreateTestEntityEntry(L"a", store_);
    entity2_ = CreateTestEntityEntry(L"b", store_);
    return true;
}

namespace Unit
{

namespace TestUnitPendingReplicaUploadStateSuite
{
struct Cases : TestUnitPendingReplicaUploadState
{
    void SetIsAddedToCollectionTest();
    void NodeUpAckWithZeroFtsRequestsReplicaUp();
    void MultipleNodeUpAckAsserts();
    void ReplicaUpReplyCompletes();
    void MultipleReplicaUpReplyIsNoOp();
    void OnTimerWithNoItemsReturnsSendReplicaUp();
    void OnTimerWithNoItemsAndIntervalExpiredReturnsSendReplicaUp();
    void OnTimerAfterReplicaUpReplyIsNoOp();
    void NodeUpAckIsNoOpIfReplicasArePending();
    void OnTimerIsNoOpIfReplicasArePending();
    void LastReplicaUpReplyAssertsIfPending();
    void WithDeferredApplyNotRequiredThenEvenAfterDelayNoWork();
    void AfterReplicasCompleteThenOnTimerReturnsSendReplicaUp();
    void AfterReplicasAreCompleteLastReplicaUpReplyIsNoOp();
    void WithPendingReplicasAndDeferredReopenOnTimerReturnsDeferredReopenAction();
    void DeferredActionIsReturnedOnlyOnce();
    void WithPendingReplicasAndDeferredReopenOnTimerEntityTest();
};

void Cases::SetIsAddedToCollectionTest()
{
    // Should not assert
    setCollection_.Get(DefaultSetId);
}

void Cases::NodeUpAckWithZeroFtsRequestsReplicaUp()
{
    OnNodeUpAckProcessed(0, true);

    VerifySendLastReplicaUp();
}

void Cases::MultipleNodeUpAckAsserts()
{
    OnNodeUpAckProcessed(0, true);

    Verify::Asserts([&]() {OnNodeUpAckProcessed(0, true); }, L"assert");
}

void Cases::ReplicaUpReplyCompletes()
{
    OnNodeUpAckProcessed(0, true);

    OnReply();

    VerifyComplete();

    VerifyNoOp();
}

void Cases::MultipleReplicaUpReplyIsNoOp()
{
    OnNodeUpAckProcessed(0, true);

    OnReply();

    OnReply();

    VerifyNoOp();
}

void Cases::OnTimerWithNoItemsReturnsSendReplicaUp()
{
    OnNodeUpAckProcessed(0, true);

    OnTimer(1);

    VerifySendLastReplicaUp();
}

void Cases::OnTimerWithNoItemsAndIntervalExpiredReturnsSendReplicaUp()
{
    OnNodeUpAckProcessed(0, true);

    OnTimerAfterInterval(4);

    VerifySendLastReplicaUp();
}

void Cases::OnTimerAfterReplicaUpReplyIsNoOp()
{
    OnNodeUpAckProcessed(0, true);

    OnReply();

    OnTimerAfterInterval(1);

    VerifyNoOp();
}

void Cases::NodeUpAckIsNoOpIfReplicasArePending()
{
    OnNodeUpAckProcessed(2, true);

    VerifyNoOp();
}

void Cases::OnTimerIsNoOpIfReplicasArePending()
{
    OnNodeUpAckProcessed(2, true);

    OnTimer(3);

    VerifyNoOp();
}

void Cases::LastReplicaUpReplyAssertsIfPending()
{
    OnNodeUpAckProcessed(2, true);

    Verify::Asserts([&]() { OnReply(); }, L"LastReplicaUpReply should assert");
}

void Cases::WithDeferredApplyNotRequiredThenEvenAfterDelayNoWork()
{
    OnNodeUpAckProcessed(2, false);

    OnTimerAfterInterval(2);

    VerifyNoOp();
}

void Cases::AfterReplicasCompleteThenOnTimerReturnsSendReplicaUp()
{
    OnNodeUpAckProcessed(2, true);

    AcknowledgeAll();

    OnTimer(1);

    VerifySendLastReplicaUp();
}

void Cases::AfterReplicasAreCompleteLastReplicaUpReplyIsNoOp()
{
    OnNodeUpAckProcessed(2, true);

    AcknowledgeAll();

    OnReply();

    VerifyNoOp();
}

void Cases::WithPendingReplicasAndDeferredReopenOnTimerReturnsDeferredReopenAction()
{
    OnNodeUpAckProcessed(2, true);

    OnTimerAfterInterval(3);

    VerifyDeferred(2);
}

void Cases::DeferredActionIsReturnedOnlyOnce()
{
    OnNodeUpAckProcessed(2, true);

    OnTimerAfterInterval(3);

    OnTimerAfterInterval(4);

    VerifyNoOp();
}

void Cases::WithPendingReplicasAndDeferredReopenOnTimerEntityTest()
{
    OnNodeUpAckProcessed(2, true);

    // Acknowledge last
    GetSet().Test_FTSet.erase(entity2_);

    OnTimerAfterInterval(3);

    VerifyDeferred(1);
}

static const boost::ut::suite<"Unit/TestUnitPendingReplicaUploadStateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestUnitPendingReplicaUploadStateSuite/SetIsAddedToCollectionTest"_test = [] { Cases().SetIsAddedToCollectionTest(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/NodeUpAckWithZeroFtsRequestsReplicaUp"_test = [] { Cases().NodeUpAckWithZeroFtsRequestsReplicaUp(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/MultipleNodeUpAckAsserts"_test = [] { Cases().MultipleNodeUpAckAsserts(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/ReplicaUpReplyCompletes"_test = [] { Cases().ReplicaUpReplyCompletes(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/MultipleReplicaUpReplyIsNoOp"_test = [] { Cases().MultipleReplicaUpReplyIsNoOp(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/OnTimerWithNoItemsReturnsSendReplicaUp"_test = [] { Cases().OnTimerWithNoItemsReturnsSendReplicaUp(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/OnTimerWithNoItemsAndIntervalExpiredReturnsSendReplicaUp"_test = [] { Cases().OnTimerWithNoItemsAndIntervalExpiredReturnsSendReplicaUp(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/OnTimerAfterReplicaUpReplyIsNoOp"_test = [] { Cases().OnTimerAfterReplicaUpReplyIsNoOp(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/NodeUpAckIsNoOpIfReplicasArePending"_test = [] { Cases().NodeUpAckIsNoOpIfReplicasArePending(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/OnTimerIsNoOpIfReplicasArePending"_test = [] { Cases().OnTimerIsNoOpIfReplicasArePending(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/LastReplicaUpReplyAssertsIfPending"_test = [] { Cases().LastReplicaUpReplyAssertsIfPending(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/WithDeferredApplyNotRequiredThenEvenAfterDelayNoWork"_test = [] { Cases().WithDeferredApplyNotRequiredThenEvenAfterDelayNoWork(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/AfterReplicasCompleteThenOnTimerReturnsSendReplicaUp"_test = [] { Cases().AfterReplicasCompleteThenOnTimerReturnsSendReplicaUp(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/AfterReplicasAreCompleteLastReplicaUpReplyIsNoOp"_test = [] { Cases().AfterReplicasAreCompleteLastReplicaUpReplyIsNoOp(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/WithPendingReplicasAndDeferredReopenOnTimerReturnsDeferredReopenAction"_test = [] { Cases().WithPendingReplicasAndDeferredReopenOnTimerReturnsDeferredReopenAction(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/DeferredActionIsReturnedOnlyOnce"_test = [] { Cases().DeferredActionIsReturnedOnlyOnce(); };
    "Unit/TestUnitPendingReplicaUploadStateSuite/WithPendingReplicasAndDeferredReopenOnTimerEntityTest"_test = [] { Cases().WithPendingReplicasAndDeferredReopenOnTimerEntityTest(); };
};
}

}
