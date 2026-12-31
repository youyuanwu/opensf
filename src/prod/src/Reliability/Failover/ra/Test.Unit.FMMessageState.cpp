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

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

typedef std::pair<std::function<void()>, std::wstring> Transition;

class UnitTest_FMMessageState : public TestBase
{
protected:
    UnitTest_FMMessageState() 
    {
        EndpointUpdateTransition = std::make_pair([&]() {MarkEndpointUpdatePending(); }, L"MarkEndpoint");
        ResetTransition = std::make_pair([&]() {Reset(); }, L"Reset");
        OnDroppedTransition = std::make_pair([&]() {OnDropped(); }, L"Dropped");
        OnClosingTransition = std::make_pair([&]() {OnClosing(); }, L"Closing");
        OnDeletedTransition = std::make_pair([&]() {OnDeleted(); }, L"Deleted");
        OnUpTransition = std::make_pair([&]() {OnUp(); }, L"Up");
        OnPersistedReplicaDownTransition = std::make_pair([&]() {OnPersistedReplicaDown(1); }, L"PersistedDown");
        OnVolatileReplicaDownTransition = std::make_pair([&]() {OnVolatileReplicaDown(1); }, L"VolatileDown");
        OnLfumLoadTransition = std::make_pair([&]() {OnLfumLoad(1); }, L"LfumLoad");
        OnReplicaUpReplyTransition = std::make_pair([&]() {OnUpReply(); }, L"OnUpReply");
        OnReplicaDownReplyTransition = std::make_pair([&]() {OnDownReply(1); }, L"DownReply");
        OnReplicaDroppedReplyTransition = std::make_pair([&]() {OnDroppedReply(); }, L"Droppedreply");
        OnLastReplicaUpPendingTransition = std::make_pair([&]() {OnLastReplicaUpPending(); }, L"OnLastReplicaUpPending");
        OnLastReplicaUpAcknowledgedTransition = std::make_pair([&]() {OnLastReplicaUpAcknowledged(); }, L"OnLastReplicaUpAcknowledged");

        expect(TestSetup()) << fatal;
    }

    ~UnitTest_FMMessageState()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void VerifyMessageStageAndUpdate(FMMessageStage::Enum expected, bool retrySequenceChangeExpected = true)
    {
        VerifyMessageStage(expected);

        VerifyInMemoryCommit();

        VerifyFMMessageRetryActionEnqueued(expected != FMMessageStage::None);

        VerifyRetryStateSequenceNumberIsDifferent(retrySequenceChangeExpected);

        VerifyRetryStateConsistency();
    }

    void VerifyRetryStateConsistency()
    {
        bool shouldBeSet = holder_->FMMessageStateObj.FMMessageRetryPending.IsSet;
        Verify::AreEqual(shouldBeSet, GetSequenceNumber() != 0, wformatString("SequenceNumber is inconsistent {0}. {1}", shouldBeSet, GetSequenceNumber()));
    }

    void VerifyRetryStateSequenceNumberIsDifferent(bool expected)
    {
        std::int64_t current = GetSequenceNumber();

        Verify::AreEqual(expected, current != sequenceNumber_, wformatString("Sequence number did not change. INit {0}. Current: {1}", sequenceNumber_, current));
    }    

    void VerifyMessageStage(FMMessageStage::Enum expected)
    {
        // Verify the enum
        Verify::AreEqual(expected, holder_->FMMessageStateObj.MessageStage, L"MessageStage");

        // Verify the flag value
        bool flagValue = expected != FMMessageStage::None;
        auto actual = holder_->FMMessageStateObj.FMMessageRetryPending.IsSet;
        Verify::AreEqualLogOnError(flagValue, actual, wformatString("Flag verification for failed MessageStage: {0}. Actual Value: {1}", expected, actual));
    }

    void VerifyFMMessageRetryActionEnqueued(bool expected)
    {
        // Verify that the request work action gets enqueued
        bool found = false;
        for (auto const & it : updateContextQueue_->ActionQueue)
        {
            auto casted = dynamic_cast<ReconfigurationAgentComponent::Communication::RequestFMMessageRetryAction*>(it.get());
            if (casted != nullptr)
            {
                found = true;
                break;
            }
        }

        Verify::AreEqual(expected, found, wformatString("Did not find a match for message retry action"));
    }

    void VerifyShouldRetry(bool expected, StopwatchTime now)
    {
        std::int64_t sequenceNumber = 0;
        auto actual = holder_->FMMessageStateObj.ShouldRetry(now, sequenceNumber);
        Verify::AreEqual(expected, actual, L"Should retry");
    }

    void OnRetry(Common::StopwatchTime now, std::int64_t sequenceNumber)
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnRetry(now, sequenceNumber, context);
    }

    void MarkEndpointUpdatePending()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.MarkReplicaEndpointUpdatePending(context);
    }

    void OnDropped()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnDropped(context);
    }

    void Reset()
    {
        holder_->LocalReplicaDeleted = false;
        auto context = CreateContext();
        holder_->FMMessageStateObj.Reset(context);
    }

    void OnDeleted()
    {
        holder_->LocalReplicaDeleted = true;
        auto context = CreateContext();
        holder_->FMMessageStateObj.Reset(context);
    }

    void OnClosing()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnClosing(context);
    }

    void OnUp()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnReplicaUp(context);
    }

    void OnPersistedReplicaDown(int instance)
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnReplicaDown(true, instance, context);
    }

    void OnVolatileReplicaDown(int instance)
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnReplicaDown(false, instance, context);
    }

    void OnLfumLoad(int instance)
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnLoadedFromLfum(instance, context);
    }

    void OnUpReply()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnReplicaUpAcknowledged(context);
    }

    void OnDownReply(int instance)
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnReplicaDownReply(instance, context);
    }

    void OnDroppedReply()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnReplicaDroppedReply(context);
    }

    void OnLastReplicaUpPending()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnLastReplicaUpPending(context);
    }

    void OnLastReplicaUpAcknowledged()
    {
        auto context = CreateContext();
        holder_->FMMessageStateObj.OnLastReplicaUpAcknowledged(context);
    }

    void VerifyInstance(int expected)
    {
        Verify::AreEqual(expected, GetInstance(), L"Instance");
    }

    void VerifyInstanceIsNotSet()
    {
        Verify::AreEqual(-1, holder_->FMMessageStateObj.Test_GetDownReplicaInstanceId(), L"Instance");
    }

    std::int64_t GetInstance()
    {
        return holder_->FMMessageStateObj.DownReplicaInstanceId;
    }

    void VerifyNoOpTest(
        std::function<void()> init,
        std::function<void()> transition,
        FMMessageStage::Enum expected,
        std::wstring const & tag)
    {
        TestSetup();

        TestLog::WriteInfo(L"Running: " + tag);

        init();

        transition();

        VerifyMessageStage(expected);

        VerifyNoCommit();

        VerifyRetryStateSequenceNumberIsDifferent(false);

        VerifyRetryStateConsistency();
    }

    void VerifyNoOpTest(
        std::initializer_list<std::pair<std::function<void()>, std::wstring>> transitions,
        std::function<void()> init,
        FMMessageStage::Enum expected)
    {
        for (auto it : transitions)
        {
            VerifyNoOpTest(init, it.first, expected, it.second);
        }
    }

    void VerifyAssertsTest(
        std::function<void()> init,
        std::function<void()> transition,
        std::wstring const & tag)
    {
        TestSetup();

        TestLog::WriteInfo(L"Running: " + tag);

        init();

        Verify::Asserts(transition, tag);
    }

    void VerifyAssertsTest(
        std::initializer_list<std::pair<std::function<void()>, std::wstring>> transitions,
        std::function<void()> init)
    {
        for (auto it : transitions)
        {
            VerifyAssertsTest(init, it.first, it.second);
        }
    }

    Infrastructure::StateUpdateContext CreateContext() override
    {
        sequenceNumber_ = GetSequenceNumber();
        return TestBase::CreateContext();
    }

    std::int64_t GetSequenceNumber() const
    {
        std::int64_t sequenceNumber = 0;
        holder_->FMMessageStateObj.ShouldRetry(Stopwatch::Now(), sequenceNumber);
        return sequenceNumber;
    }

    std::unique_ptr<FMMessageStateHolder> holder_;

    Transition EndpointUpdateTransition;
    Transition ResetTransition;
    Transition OnDroppedTransition;
    Transition OnClosingTransition;
    Transition OnDeletedTransition;
    Transition OnUpTransition;
    Transition OnPersistedReplicaDownTransition;
    Transition OnVolatileReplicaDownTransition;
    Transition OnLfumLoadTransition;
    Transition OnReplicaUpReplyTransition;
    Transition OnReplicaDownReplyTransition;
    Transition OnReplicaDroppedReplyTransition;
    Transition OnLastReplicaUpPendingTransition;
    Transition OnLastReplicaUpAcknowledgedTransition;

    std::int64_t sequenceNumber_;
};

bool UnitTest_FMMessageState::TestSetup()
{
    sequenceNumber_ = 0;
    holder_ = std::make_unique<FMMessageStateHolder>();
    return true;
}

bool UnitTest_FMMessageState::TestCleanup()
{
    return true;
}

namespace Unit
{

namespace UnitTest_FMMessageStateSuite
{
struct Cases : UnitTest_FMMessageState
{
    void InitiallyNothingIsPending();
    void None_NoOpTransitions();
    void None_Asserts();
    void None_EndpointUpdatedMarksEndpointUpdatePending();
    void None_DroppedMarksReplicaDropped();
    void None_PersistedReplicaDownMarksReplicaAsDown();
    void None_VolatileReplicaDownMarksReplicaAsDown();
    void None_LfumLoadMarksReplicaInstance();
    void None_LastReplicaUpPendingTransitionsToLRUPending();
    void Endpoint_NoOpTests();
    void Endpoint_Asserts();
    void EndpointUpdate_Reset();
    void EndpointUpdate_DeleteStarts();
    void EndpointUpdate_OnClosing();
    void Dropped_NoOpTests();
    void Dropped_Asserts();
    void Dropped_ResetTransitionsToNone();
    void Dropped_DeleteWithResetTransitionsToNone();
    void Dropped_DroppedReplyTransitionsToNone();
    void Deleted_ResetTransitionsToNone();
    void Deleted_NoOpTransitions();
    void Deleted_AssertTransitions();
    void VolatileDown_Assert();
    void VolatileDown_NoOp();
    void VolatileDown_ReplicaDownReplyClears();
    void VolatileDown_ResetClears();
    void VolatileDown_OnDeletedClears();
    void Down_PersistedDownWithOldInstanceIsAssert();
    void Down_PersistedDownWithUpdatedInstanceUpdatesInstance();
    void Down_DroppedClearsInstanceAndTransitionsToDropped();
    void Down_StaleDownReply();
    void Down_HigherDownReply();
    void Down_DownReplyTransitionsToNoneButMaintainsInstance();
    void Down_UpTransitionsToUp();
    void Down_Deleted();
    void Down_Reset();
    void Down_NoOp();
    void Down_Asserts();
    void DownAcknowledged_ResetResetsInstance();
    void DownAcknowledged_UpTransitionsToReplicaUp();
    void DownAcknowledged_DownWithHigherInstanceTransitionsToDownPending();
    void DownAcknowledged_Dropped();
    void DownAcknowledged_DeleteTransitionsToDeleted();
    void DownAcknowledged_DownWithSameInstanceIsNoOp();
    void DownAcknowledged_ClosingIsNoOp();
    void DownAcknowledged_Asserts();
    void DownAcknowledeged_LRUPending();
    void DownAcknowledeged_Noop();
    void Up_NoOp();
    void Up_UpReplyTransitionsToNone();
    void Up_CreateTransitionsToNone();
    void Up_Closing();
    void Up_DownTransitionsToDown();
    void LRU_Asserts();
    void LRU_NoOp();
    void LRU_ResetTransitionsToNone();
    void LRU_OnDropped();
    void LRU_OnLastReplicaUpReply();
    void LRU_PersistedReplicaDown();
    void LRULfumLoad_Asserts();
    void LRULfumLoad_NoOp();
    void LRULfumLoad_ResetTransitionsToNone();
    void LRULfumLoad_OnDropped();
    void LRULfumLoad_OnUp();
    void LRULfumLoad_OnPersistedReplicaDown();
    void LRULfumLoad_OnLastReplicaUpReply();
    void OnRetryInvokesRetryPolicy();
    void StaleOnRetryIsNoOp();
};

void Cases::InitiallyNothingIsPending()
{
    VerifyMessageStage(FMMessageStage::None);

    VerifyInstanceIsNotSet();
}

void Cases::None_NoOpTransitions()
{
    VerifyNoOpTest(
        {
            ResetTransition,
            OnClosingTransition,
            OnDeletedTransition,

            OnReplicaUpReplyTransition,
            OnReplicaDownReplyTransition,
            OnReplicaDroppedReplyTransition,

            OnLastReplicaUpAcknowledgedTransition,
        },
        [&]() {},
        FMMessageStage::None);
}

void Cases::None_Asserts()
{
    VerifyAssertsTest(
        {
            OnUpTransition,        
        },
        [&]() {});
}

void Cases::None_EndpointUpdatedMarksEndpointUpdatePending()
{
    // Replica gets created and reconfig starts and reconfig is slow
    MarkEndpointUpdatePending();

    VerifyMessageStageAndUpdate(FMMessageStage::EndpointAvailable);
}

void Cases::None_DroppedMarksReplicaDropped()
{
    // Simple dropped scenario
    OnDropped();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDropped);
}

void Cases::None_PersistedReplicaDownMarksReplicaAsDown()
{
    OnPersistedReplicaDown(1);

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDown);

    VerifyInstance(1);
}

void Cases::None_VolatileReplicaDownMarksReplicaAsDown()
{
    OnVolatileReplicaDown(1);

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDown);

    VerifyInstanceIsNotSet();
}

void Cases::None_LfumLoadMarksReplicaInstance()
{
    OnLfumLoad(1);

    VerifyMessageStageAndUpdate(FMMessageStage::None, false);
    
    VerifyInstance(1);
}

void Cases::None_LastReplicaUpPendingTransitionsToLRUPending()
{
    OnLastReplicaUpPending();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaUpload);
}

void Cases::Endpoint_NoOpTests()
{
    VerifyNoOpTest(
        {
            // TODO: In the future this can be an assert
            // for now the state machine handles it
            EndpointUpdateTransition,

            // Let this class itself handle the message
            OnReplicaUpReplyTransition,
            OnReplicaDownReplyTransition,
            OnReplicaDroppedReplyTransition,
        },
        [&]() { MarkEndpointUpdatePending(); },
        FMMessageStage::EndpointAvailable);
}

void Cases::Endpoint_Asserts()
{
    VerifyAssertsTest(
        {
            // Following transitions cannot happen without reset (during close)
            OnDroppedTransition,
            OnPersistedReplicaDownTransition,
            OnVolatileReplicaDownTransition,

            // Must be down to go up
            OnUpTransition,

            // LFUM upload can happen only once and initially
            OnLfumLoadTransition,        

            // Replica is transitioning to primary which must happen as a result of fm message
            OnLastReplicaUpPendingTransition,
            OnLastReplicaUpAcknowledgedTransition,
        },
        [&]() {MarkEndpointUpdatePending(); });
}

void Cases::EndpointUpdate_Reset()
{
    // Example: Reconfig completes
    MarkEndpointUpdatePending();

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::EndpointUpdate_DeleteStarts()
{
    // Example: DeleteStarts
    MarkEndpointUpdatePending();

    OnDeleted();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::EndpointUpdate_OnClosing()
{
    // Example; Replica faults
    MarkEndpointUpdatePending();

    OnClosing();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Dropped_NoOpTests()
{
    VerifyNoOpTest(
        {         
            // Can't receive these messages
            OnReplicaUpReplyTransition,
            OnReplicaDownReplyTransition,
                
            // Replica dropped should be sent
            OnLastReplicaUpPendingTransition,
            OnLastReplicaUpAcknowledgedTransition,
        },
        [&]() { OnDropped(); },
        FMMessageStage::ReplicaDropped);
}

void Cases::Dropped_Asserts()
{
    VerifyAssertsTest(
        {
            EndpointUpdateTransition,

            OnClosingTransition,

            // Can't go down or be dd from dropped
            OnDroppedTransition,
            OnPersistedReplicaDownTransition,
            OnVolatileReplicaDownTransition,

            // Must be down to go up
            OnUpTransition,

            // LFUM upload can happen only once and initially
            OnLfumLoadTransition,
        },
        [&]() {OnDropped(); });
}

void Cases::Dropped_ResetTransitionsToNone()
{
    OnDropped();

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Dropped_DeleteWithResetTransitionsToNone()
{
    OnDropped();

    OnDeleted();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Dropped_DroppedReplyTransitionsToNone()
{
    OnDropped();

    OnDroppedReply();
    
    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Deleted_ResetTransitionsToNone()
{
    OnDeleted();

    Reset();

    VerifyMessageStage(FMMessageStage::None);

    VerifyNoCommit();
}

void Cases::Deleted_NoOpTransitions()
{
    VerifyNoOpTest(
        {
            // FT could have been deleted and then load from lfum
            OnLfumLoadTransition,

            OnDeletedTransition,

            // Delete can be in progress and then host can go down
            // Easier for the fm state to handle that for such cases 
            // No message should be sent
            // example: deleting SV replica with app host down
            // example: queued delete or force delete from replica up reply
            OnClosingTransition,
            OnDroppedTransition,
            OnPersistedReplicaDownTransition,
            OnVolatileReplicaDownTransition,

            OnReplicaUpReplyTransition,
            OnReplicaDownReplyTransition,
            OnReplicaDroppedReplyTransition,

            // It is possible that LRU ack comes in when the ft is marked for delete
            // Consider open FT for which replica upload is pending and a Delete happens
            // (either explicit delete or due to generation update etc)
            OnLastReplicaUpAcknowledgedTransition,
        },
        [&]() {OnDeleted();  },
        FMMessageStage::None);
}

void Cases::Deleted_AssertTransitions()
{
    VerifyAssertsTest(
        {
            EndpointUpdateTransition,

            // Must be down to go up
            OnUpTransition,

            // Can't have lru pending 
            OnLastReplicaUpPendingTransition,
        },
        [&]() {OnDeleted(); });
}

void Cases::VolatileDown_Assert()
{
    VerifyAssertsTest(
        {
            EndpointUpdateTransition,

            // SV down is dropped
            OnDroppedTransition,
            OnUpTransition,            
            OnLfumLoadTransition,
        },
        [&]() {OnVolatileReplicaDown(1); });
}

void Cases::VolatileDown_NoOp()
{
    VerifyNoOpTest(
        {
            OnClosingTransition,        
            OnReplicaUpReplyTransition,
            OnReplicaDroppedReplyTransition,

            // Replica down will be sent which will be the discovery message
            OnLastReplicaUpPendingTransition,
            OnLastReplicaUpAcknowledgedTransition,
        },
        [&]() {OnPersistedReplicaDown(1); },
        FMMessageStage::ReplicaDown);
}

void Cases::VolatileDown_ReplicaDownReplyClears()
{
    OnVolatileReplicaDown(1);

    OnDownReply(40);

    VerifyInMemoryCommit();

    VerifyMessageStage(FMMessageStage::None);
}

void Cases::VolatileDown_ResetClears()
{
    // SV down and then delete
    OnVolatileReplicaDown(1);

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::VolatileDown_OnDeletedClears()
{
    // SV down and then delete
    OnVolatileReplicaDown(1);

    OnDeleted();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Down_PersistedDownWithOldInstanceIsAssert()
{
    OnPersistedReplicaDown(2);

    Verify::Asserts([&]() {OnPersistedReplicaDown(1); }, L"Down with lower instance");
}

void Cases::Down_PersistedDownWithUpdatedInstanceUpdatesInstance()
{
    // Down, reopen down and then down again 
    OnPersistedReplicaDown(1);

    OnPersistedReplicaDown(2);

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDown);

    VerifyInstance(2);
}

void Cases::Down_DroppedClearsInstanceAndTransitionsToDropped()
{
    // Force remove
    OnPersistedReplicaDown(1);

    OnDropped();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDropped);

    VerifyInstanceIsNotSet();
}

void Cases::Down_StaleDownReply()
{
    OnPersistedReplicaDown(1);

    OnDownReply(0);

    VerifyMessageStage(FMMessageStage::ReplicaDown);

    VerifyNoCommit();

    VerifyInstance(1);
}

void Cases::Down_HigherDownReply()
{
    OnPersistedReplicaDown(1);

    OnDownReply(2);

    VerifyMessageStage(FMMessageStage::ReplicaDown);

    VerifyNoCommit();

    VerifyInstance(1);
}

void Cases::Down_DownReplyTransitionsToNoneButMaintainsInstance()
{
    // Standard replica down reply after replica down
    OnPersistedReplicaDown(1);

    OnDownReply(1);

    VerifyMessageStageAndUpdate(FMMessageStage::None);

    VerifyInstance(1);
}

void Cases::Down_UpTransitionsToUp()
{
    // Restart completes without down reply
    OnPersistedReplicaDown(1);

    OnUp();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaUp);

    VerifyInstanceIsNotSet();
}

void Cases::Down_Deleted()
{
    // Closed SV gets delete replica
    OnPersistedReplicaDown(1);

    OnDeleted();

    VerifyMessageStageAndUpdate(FMMessageStage::None);

    VerifyInstanceIsNotSet();
}

void Cases::Down_Reset()
{
    // Closed SV gets create replica
    OnPersistedReplicaDown(1);

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);

    VerifyInstanceIsNotSet();
}

void Cases::Down_NoOp()
{
    VerifyNoOpTest(
        {
            OnClosingTransition,
            OnPersistedReplicaDownTransition,
            OnReplicaUpReplyTransition,
            OnReplicaDroppedReplyTransition,

            OnLastReplicaUpPendingTransition,
            OnLastReplicaUpAcknowledgedTransition,
        },
        [&]() {OnPersistedReplicaDown(1); },
        FMMessageStage::ReplicaDown);
}

void Cases::Down_Asserts()
{
    VerifyAssertsTest(
        {
            EndpointUpdateTransition,

            OnLfumLoadTransition,
        },
        [&]() {OnPersistedReplicaDown(1); });
}

void Cases::DownAcknowledged_ResetResetsInstance()
{
    // SP gets dropped with down reply pending. down reply arrives. then new replica
    OnPersistedReplicaDown(1);

    OnDownReply(1);

    OnDropped();

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);

    VerifyInstanceIsNotSet();
}

void Cases::DownAcknowledged_UpTransitionsToReplicaUp()
{
    OnPersistedReplicaDown(1);

    OnDownReply(1);

    OnUp();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaUp);

    VerifyInstanceIsNotSet();
}

void Cases::DownAcknowledged_DownWithHigherInstanceTransitionsToDownPending()
{
    OnPersistedReplicaDown(1);

    OnDownReply(1);

    OnPersistedReplicaDown(2);

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDown);

    VerifyInstance(2);
}

void Cases::DownAcknowledged_Dropped()
{
    // Replica goes down and then force remove
    OnLfumLoad(1);

    OnDropped();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDropped);

    VerifyInstanceIsNotSet();
}

void Cases::DownAcknowledged_DeleteTransitionsToDeleted()
{
    OnPersistedReplicaDown(1);

    OnDeleted();

    VerifyMessageStageAndUpdate(FMMessageStage::None);

    VerifyInstanceIsNotSet();
}

void Cases::DownAcknowledged_DownWithSameInstanceIsNoOp()
{
    // ReplicaClose with prereadwritestatus notification
    OnPersistedReplicaDown(1);

    OnDownReply(1);

    OnPersistedReplicaDown(1);

    VerifyMessageStage(FMMessageStage::None);

    VerifyNoCommit();

    VerifyInstance(1);
}

void Cases::DownAcknowledged_ClosingIsNoOp()
{
    // ReplicaClose with prereadwritestatus notification
    OnPersistedReplicaDown(1);

    OnDownReply(1);

    OnClosing();

    VerifyMessageStage(FMMessageStage::None);

    VerifyNoCommit();

    VerifyInstance(1);
}

void Cases::DownAcknowledged_Asserts()
{
    VerifyAssertsTest(
        {
            EndpointUpdateTransition,        
        },
        [&]() {OnPersistedReplicaDown(1); OnDownReply(1); });
}

void Cases::DownAcknowledeged_LRUPending()
{
    OnLfumLoad(1);

    OnLastReplicaUpPending();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaUpload);

    VerifyInstance(1);
}

void Cases::DownAcknowledeged_Noop()
{
    VerifyNoOpTest(
        {
            OnReplicaDownReplyTransition,
            OnReplicaUpReplyTransition,
            OnReplicaDroppedReplyTransition,

            OnLastReplicaUpAcknowledgedTransition,
        },
        [&]() {OnPersistedReplicaDown(1); OnDownReply(1); },
        FMMessageStage::None);
}

void Cases::Up_NoOp()
{
    VerifyNoOpTest(
    {
        OnLastReplicaUpPendingTransition,
        OnLastReplicaUpAcknowledgedTransition,
    },
    [&]() {OnPersistedReplicaDown(1); OnUp(); },
    FMMessageStage::ReplicaUp);
}

void Cases::Up_UpReplyTransitionsToNone()
{
    OnPersistedReplicaDown(10);

    OnUp();

    OnUpReply();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Up_CreateTransitionsToNone()
{
    OnPersistedReplicaDown(10);

    OnUp();

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Up_Closing()
{
    // Replica up pending and then starts to close
    // Send message after close completes
    OnPersistedReplicaDown(10);

    OnUp();

    OnClosing();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::Up_DownTransitionsToDown()
{
    OnPersistedReplicaDown(10);

    OnUp();

    OnPersistedReplicaDown(3);

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDown);

    VerifyInstance(3);
}

void Cases::LRU_Asserts()
{
    VerifyAssertsTest(
    {
        // Shouldn't be called twice
        OnLastReplicaUpPendingTransition,

        // To get an end point update the replica must come up
        EndpointUpdateTransition,

        // Persisted because instance exists
        OnVolatileReplicaDownTransition,

        // if LRU is set without the instance then it is volatile Closed replica
        // it cannot go up
        OnUpTransition,

        OnLfumLoadTransition,

        OnReplicaUpReplyTransition,
        OnReplicaDownReplyTransition,
        OnReplicaDroppedReplyTransition,
    },
    [&]() {OnLastReplicaUpPending(); });
}

void Cases::LRU_NoOp()
{
    VerifyNoOpTest(
    {
        // Replica can be upload pending and then close starts
        // Down
        // NodeUp
        // Open (Up is pending)
        // Closing  (none)
        // LRU (ReplicaUpload)
        // AppHostDOwn -> this will call OnClosing
        OnClosingTransition
    },
    [&]() {OnLastReplicaUpPending(); },
    FMMessageStage::ReplicaUpload);
}

void Cases::LRU_ResetTransitionsToNone()
{
    OnLastReplicaUpPending();

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::LRU_OnDropped()
{
    OnLastReplicaUpPending();

    OnDropped();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDropped);
}

void Cases::LRU_OnLastReplicaUpReply()
{
    OnLastReplicaUpPending();

    OnLastReplicaUpAcknowledged();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::LRU_PersistedReplicaDown()
{
    // Consider:
    // Node comes up
    // LFUMLoad sets instance
    // Reopen completes and replica up is marked pending and instance is cleared
    // Replica starts to close due to drop
    // Now upload for replica discovery happens 
    // Now replica goes down -> should not assert
    OnLfumLoad(1);

    OnUp();

    OnClosing();

    OnLastReplicaUpPending();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaUpload);

    OnPersistedReplicaDown(2);
}

void Cases::LRULfumLoad_Asserts()
{
    VerifyAssertsTest(
    {
        // Shouldn't be called twice
        OnLastReplicaUpPendingTransition,

        // To get an end point update the replica must come up
        EndpointUpdateTransition,

        // Persisted because instance exists
        OnVolatileReplicaDownTransition,

        OnLfumLoadTransition,

        OnReplicaUpReplyTransition,
        OnReplicaDownReplyTransition,
        OnReplicaDroppedReplyTransition,
    },
    [&]() { OnLfumLoad(1); OnLastReplicaUpPending(); });
}

void Cases::LRULfumLoad_NoOp()
{
    VerifyNoOpTest(
    {
        // If ReplicaUpload is pending and then close happens close continues
        OnClosingTransition
    },
    [&]() {OnLfumLoad(1); OnLastReplicaUpPending(); },
    FMMessageStage::ReplicaUpload);
}

void Cases::LRULfumLoad_ResetTransitionsToNone()
{
    OnLfumLoad(1);

    OnLastReplicaUpPending();

    Reset();

    VerifyMessageStageAndUpdate(FMMessageStage::None);
}

void Cases::LRULfumLoad_OnDropped()
{
    OnLfumLoad(1);

    OnLastReplicaUpPending();

    OnDropped();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDropped);

    VerifyInstanceIsNotSet();
}

void Cases::LRULfumLoad_OnUp()
{
    // open is pending, then lru timer expires and finally open complets
    // replica discovery not complete so use replica up as the message
    OnLfumLoad(1);

    OnLastReplicaUpPending();

    OnUp();

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaUp);

    VerifyInstanceIsNotSet();
}

void Cases::LRULfumLoad_OnPersistedReplicaDown()
{
    OnLfumLoad(1);

    OnLastReplicaUpPending();

    OnPersistedReplicaDown(2);

    VerifyMessageStageAndUpdate(FMMessageStage::ReplicaDown);

    VerifyInstance(2);
}

void Cases::LRULfumLoad_OnLastReplicaUpReply()
{
    OnLfumLoad(1);

    OnLastReplicaUpPending();

    OnLastReplicaUpAcknowledged();

    VerifyMessageStageAndUpdate(FMMessageStage::None);

    VerifyInstance(1);
}

void Cases::OnRetryInvokesRetryPolicy()
{
    OnPersistedReplicaDown(1);

    auto now = Stopwatch::Now();

    OnRetry(now, GetSequenceNumber());

    VerifyInMemoryCommit();

    VerifyShouldRetry(false, now);
}

void Cases::StaleOnRetryIsNoOp()
{
    OnPersistedReplicaDown(1);
    
    auto now = Stopwatch::Now();
    
    OnRetry(now, 0);

    VerifyNoCommit();
}

static const boost::ut::suite<"Unit/UnitTest_FMMessageStateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/UnitTest_FMMessageStateSuite/InitiallyNothingIsPending"_test = [] { Cases().InitiallyNothingIsPending(); };
    "Unit/UnitTest_FMMessageStateSuite/None_NoOpTransitions"_test = [] { Cases().None_NoOpTransitions(); };
    "Unit/UnitTest_FMMessageStateSuite/None_Asserts"_test = [] { Cases().None_Asserts(); };
    "Unit/UnitTest_FMMessageStateSuite/None_EndpointUpdatedMarksEndpointUpdatePending"_test = [] { Cases().None_EndpointUpdatedMarksEndpointUpdatePending(); };
    "Unit/UnitTest_FMMessageStateSuite/None_DroppedMarksReplicaDropped"_test = [] { Cases().None_DroppedMarksReplicaDropped(); };
    "Unit/UnitTest_FMMessageStateSuite/None_PersistedReplicaDownMarksReplicaAsDown"_test = [] { Cases().None_PersistedReplicaDownMarksReplicaAsDown(); };
    "Unit/UnitTest_FMMessageStateSuite/None_VolatileReplicaDownMarksReplicaAsDown"_test = [] { Cases().None_VolatileReplicaDownMarksReplicaAsDown(); };
    "Unit/UnitTest_FMMessageStateSuite/None_LfumLoadMarksReplicaInstance"_test = [] { Cases().None_LfumLoadMarksReplicaInstance(); };
    "Unit/UnitTest_FMMessageStateSuite/None_LastReplicaUpPendingTransitionsToLRUPending"_test = [] { Cases().None_LastReplicaUpPendingTransitionsToLRUPending(); };
    "Unit/UnitTest_FMMessageStateSuite/Endpoint_NoOpTests"_test = [] { Cases().Endpoint_NoOpTests(); };
    "Unit/UnitTest_FMMessageStateSuite/Endpoint_Asserts"_test = [] { Cases().Endpoint_Asserts(); };
    "Unit/UnitTest_FMMessageStateSuite/EndpointUpdate_Reset"_test = [] { Cases().EndpointUpdate_Reset(); };
    "Unit/UnitTest_FMMessageStateSuite/EndpointUpdate_DeleteStarts"_test = [] { Cases().EndpointUpdate_DeleteStarts(); };
    "Unit/UnitTest_FMMessageStateSuite/EndpointUpdate_OnClosing"_test = [] { Cases().EndpointUpdate_OnClosing(); };
    "Unit/UnitTest_FMMessageStateSuite/Dropped_NoOpTests"_test = [] { Cases().Dropped_NoOpTests(); };
    "Unit/UnitTest_FMMessageStateSuite/Dropped_Asserts"_test = [] { Cases().Dropped_Asserts(); };
    "Unit/UnitTest_FMMessageStateSuite/Dropped_ResetTransitionsToNone"_test = [] { Cases().Dropped_ResetTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/Dropped_DeleteWithResetTransitionsToNone"_test = [] { Cases().Dropped_DeleteWithResetTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/Dropped_DroppedReplyTransitionsToNone"_test = [] { Cases().Dropped_DroppedReplyTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/Deleted_ResetTransitionsToNone"_test = [] { Cases().Deleted_ResetTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/Deleted_NoOpTransitions"_test = [] { Cases().Deleted_NoOpTransitions(); };
    "Unit/UnitTest_FMMessageStateSuite/Deleted_AssertTransitions"_test = [] { Cases().Deleted_AssertTransitions(); };
    "Unit/UnitTest_FMMessageStateSuite/VolatileDown_Assert"_test = [] { Cases().VolatileDown_Assert(); };
    "Unit/UnitTest_FMMessageStateSuite/VolatileDown_NoOp"_test = [] { Cases().VolatileDown_NoOp(); };
    "Unit/UnitTest_FMMessageStateSuite/VolatileDown_ReplicaDownReplyClears"_test = [] { Cases().VolatileDown_ReplicaDownReplyClears(); };
    "Unit/UnitTest_FMMessageStateSuite/VolatileDown_ResetClears"_test = [] { Cases().VolatileDown_ResetClears(); };
    "Unit/UnitTest_FMMessageStateSuite/VolatileDown_OnDeletedClears"_test = [] { Cases().VolatileDown_OnDeletedClears(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_PersistedDownWithOldInstanceIsAssert"_test = [] { Cases().Down_PersistedDownWithOldInstanceIsAssert(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_PersistedDownWithUpdatedInstanceUpdatesInstance"_test = [] { Cases().Down_PersistedDownWithUpdatedInstanceUpdatesInstance(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_DroppedClearsInstanceAndTransitionsToDropped"_test = [] { Cases().Down_DroppedClearsInstanceAndTransitionsToDropped(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_StaleDownReply"_test = [] { Cases().Down_StaleDownReply(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_HigherDownReply"_test = [] { Cases().Down_HigherDownReply(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_DownReplyTransitionsToNoneButMaintainsInstance"_test = [] { Cases().Down_DownReplyTransitionsToNoneButMaintainsInstance(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_UpTransitionsToUp"_test = [] { Cases().Down_UpTransitionsToUp(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_Deleted"_test = [] { Cases().Down_Deleted(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_Reset"_test = [] { Cases().Down_Reset(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_NoOp"_test = [] { Cases().Down_NoOp(); };
    "Unit/UnitTest_FMMessageStateSuite/Down_Asserts"_test = [] { Cases().Down_Asserts(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_ResetResetsInstance"_test = [] { Cases().DownAcknowledged_ResetResetsInstance(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_UpTransitionsToReplicaUp"_test = [] { Cases().DownAcknowledged_UpTransitionsToReplicaUp(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_DownWithHigherInstanceTransitionsToDownPending"_test = [] { Cases().DownAcknowledged_DownWithHigherInstanceTransitionsToDownPending(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_Dropped"_test = [] { Cases().DownAcknowledged_Dropped(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_DeleteTransitionsToDeleted"_test = [] { Cases().DownAcknowledged_DeleteTransitionsToDeleted(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_DownWithSameInstanceIsNoOp"_test = [] { Cases().DownAcknowledged_DownWithSameInstanceIsNoOp(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_ClosingIsNoOp"_test = [] { Cases().DownAcknowledged_ClosingIsNoOp(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledged_Asserts"_test = [] { Cases().DownAcknowledged_Asserts(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledeged_LRUPending"_test = [] { Cases().DownAcknowledeged_LRUPending(); };
    "Unit/UnitTest_FMMessageStateSuite/DownAcknowledeged_Noop"_test = [] { Cases().DownAcknowledeged_Noop(); };
    "Unit/UnitTest_FMMessageStateSuite/Up_NoOp"_test = [] { Cases().Up_NoOp(); };
    "Unit/UnitTest_FMMessageStateSuite/Up_UpReplyTransitionsToNone"_test = [] { Cases().Up_UpReplyTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/Up_CreateTransitionsToNone"_test = [] { Cases().Up_CreateTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/Up_Closing"_test = [] { Cases().Up_Closing(); };
    "Unit/UnitTest_FMMessageStateSuite/Up_DownTransitionsToDown"_test = [] { Cases().Up_DownTransitionsToDown(); };
    "Unit/UnitTest_FMMessageStateSuite/LRU_Asserts"_test = [] { Cases().LRU_Asserts(); };
    "Unit/UnitTest_FMMessageStateSuite/LRU_NoOp"_test = [] { Cases().LRU_NoOp(); };
    "Unit/UnitTest_FMMessageStateSuite/LRU_ResetTransitionsToNone"_test = [] { Cases().LRU_ResetTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/LRU_OnDropped"_test = [] { Cases().LRU_OnDropped(); };
    "Unit/UnitTest_FMMessageStateSuite/LRU_OnLastReplicaUpReply"_test = [] { Cases().LRU_OnLastReplicaUpReply(); };
    "Unit/UnitTest_FMMessageStateSuite/LRU_PersistedReplicaDown"_test = [] { Cases().LRU_PersistedReplicaDown(); };
    "Unit/UnitTest_FMMessageStateSuite/LRULfumLoad_Asserts"_test = [] { Cases().LRULfumLoad_Asserts(); };
    "Unit/UnitTest_FMMessageStateSuite/LRULfumLoad_NoOp"_test = [] { Cases().LRULfumLoad_NoOp(); };
    "Unit/UnitTest_FMMessageStateSuite/LRULfumLoad_ResetTransitionsToNone"_test = [] { Cases().LRULfumLoad_ResetTransitionsToNone(); };
    "Unit/UnitTest_FMMessageStateSuite/LRULfumLoad_OnDropped"_test = [] { Cases().LRULfumLoad_OnDropped(); };
    "Unit/UnitTest_FMMessageStateSuite/LRULfumLoad_OnUp"_test = [] { Cases().LRULfumLoad_OnUp(); };
    "Unit/UnitTest_FMMessageStateSuite/LRULfumLoad_OnPersistedReplicaDown"_test = [] { Cases().LRULfumLoad_OnPersistedReplicaDown(); };
    "Unit/UnitTest_FMMessageStateSuite/LRULfumLoad_OnLastReplicaUpReply"_test = [] { Cases().LRULfumLoad_OnLastReplicaUpReply(); };
    "Unit/UnitTest_FMMessageStateSuite/OnRetryInvokesRetryPolicy"_test = [] { Cases().OnRetryInvokesRetryPolicy(); };
    "Unit/UnitTest_FMMessageStateSuite/StaleOnRetryIsNoOp"_test = [] { Cases().StaleOnRetryIsNoOp(); };
};
}

}
