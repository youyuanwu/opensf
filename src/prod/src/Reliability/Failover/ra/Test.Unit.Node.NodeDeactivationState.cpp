// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;
using namespace Reliability::ReconfigurationAgentComponent::Node;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

class TestNodeDeactivationState
{
protected:
    TestNodeDeactivationState()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestNodeDeactivationState()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void Start(NodeDeactivationInfo const & newInfo)
    {
        state_->TryStartChange(L"", newInfo);
    }

    void StartAndVerifyState(NodeDeactivationInfo const & newInfo, NodeDeactivationInfo const & expected)
    {
        state_->TryStartChange(L"", newInfo);
        NodeDeactivationInfo actual = state_->DeactivationInfo;

        Verify::AreEqualLogOnError(expected.IsActivated, actual.IsActivated, L"IsActivated");
        Verify::AreEqualLogOnError(expected.SequenceNumber, actual.SequenceNumber, L"SequenceNumber");
        Verify::AreEqualLogOnError(state_->IsActivated, expected.IsActivated, L"IsActivated Property");
    }

    void StartAndVerifyReturnValue(NodeDeactivationInfo const & newInfo, bool expected)
    {
        auto actual = state_->TryStartChange(L"", newInfo);

        Verify::AreEqualLogOnError(expected, actual, L"Return Value from TryStart");
    }

    AsyncOperationSPtr StartAndFinish(NodeDeactivationInfo const & activationInfo)
    {
        Start(activationInfo);
        return Finish(activationInfo);
    }

    AsyncOperationSPtr Finish(NodeDeactivationInfo const & activationInfo)
    {
        state_->FinishChange(L"A", activationInfo, EntityEntryBaseList());
        return state_->Test_GetAsyncOp();
    }

    void StartFinishAndVerify(NodeDeactivationInfo const & activationInfo, AsyncOperationSPtr prevOp, bool expectPrevIsNull, bool expectCurrentIsNull)
    {
        Start(activationInfo);
        FinishAndVerify(activationInfo, prevOp, expectPrevIsNull, expectCurrentIsNull);
    }

    void FinishAndVerify(NodeDeactivationInfo const & activationInfo, AsyncOperationSPtr prevOp, bool expectPrevIsNull, bool expectCurrentIsNull)
    {
        auto current = Finish(activationInfo);

        if (expectPrevIsNull)
        {
            Verify::IsTrueLogOnError(prevOp == nullptr, L"Previous is null");
        }
        else
        {
            expect(prevOp != nullptr) << fatal;
            Verify::IsTrueLogOnError(prevOp->IsCancelRequested, L"Prev op cancelled");
        }

        Verify::AreEqualLogOnError(expectCurrentIsNull, current == nullptr, L"current is null");
    }

    void Close()
    {
        state_->Close();
    }

    void SetNodeUpAckNotProcessed()
    {
        utContext_->RA.StateObj.Test_SetNodeUpAckFromFMProcessed(false);
    }

private:
    NodeDeactivationStateUPtr state_;
    UnitTestContextUPtr utContext_;
};

bool TestNodeDeactivationState::TestSetup()
{
    utContext_ = UnitTestContext::Create(UnitTestContext::Option::StubJobQueueManager | UnitTestContext::Option::TestAssertEnabled);
    utContext_->RA.StateObj.Test_SetNodeUpAckFromFMProcessed(true);
    state_ = make_unique<NodeDeactivationState>(*FailoverManagerId::Fm, utContext_->RA);
    return true;
}

bool TestNodeDeactivationState::TestCleanup()
{
    Close();
    return utContext_->Cleanup();
}

namespace Unit
{

namespace TestNodeDeactivationStateSuite
{
struct Cases : TestNodeDeactivationState
{
    void Start_HigherInstanceIdActivates();
    void Start_SameInstanceIdDoesNotActivate();
    void Start_LowerInstanceIdDoesNotChange();
    void Start_MultipleActivationWithHigherInstanceId();
    void Start_HigherInstanceReturnsTrue_DifferentIntent();
    void Start_HigherInstanceReturnsTrue_SameIntent();
    void Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario1();
    void Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario2();
    void Start_LowerInstanceReturnsFalse();
    void Start_HigherInstanceButWithNodeUpAckNotProcessedUpdatesState();
    void Start_MultipleCallsWithNodeUpAckNotProcessed();
    void Start_NodeUpAckNotProcessedReturnsFalse();
    void Finish_Deactivated_Deactivate_MatchingInstance_StartsCloseOperation();
    void Finish_Activated_Deactivate_MatchingInstance_StartsCloseOperation();
    void Finish_Deactivated_Activate_MatchingInstance_CancelClose();
    void Finish_Activated_Activate_MatchingInstance_IsNoOp();
    void Finish_LowerInstance_Activate_Ignored();
    void Finish_LowerInstance_Deactivate_Ignored();
    void Close_CancelsOperation();
    void Close_WhenActivated();
    void Close_AfterActivateStart_ButBeforeFinish();
    void Close_AfterDeactivateStart_ButBeforeFinish();
};

void Cases::Start_HigherInstanceIdActivates()
{
    StartAndVerifyState(NodeDeactivationInfo(true, 3), NodeDeactivationInfo(true, 3));
}

void Cases::Start_SameInstanceIdDoesNotActivate()
{
    Start(NodeDeactivationInfo(true, 3));

    StartAndVerifyState(NodeDeactivationInfo(true, 3), NodeDeactivationInfo(true, 3));
}

void Cases::Start_LowerInstanceIdDoesNotChange()
{
    Start(NodeDeactivationInfo(true, 3));

    StartAndVerifyState(NodeDeactivationInfo(true, 2), NodeDeactivationInfo(true, 3));
}

void Cases::Start_MultipleActivationWithHigherInstanceId()
{
    Start(NodeDeactivationInfo(true, 3));

    StartAndVerifyState(NodeDeactivationInfo(false, 4), NodeDeactivationInfo(false, 4));
}

void Cases::Start_HigherInstanceReturnsTrue_DifferentIntent()
{
    Start(NodeDeactivationInfo(true, 4));

    StartAndVerifyReturnValue(NodeDeactivationInfo(false, 5), true);
}

void Cases::Start_HigherInstanceReturnsTrue_SameIntent()
{
    Start(NodeDeactivationInfo(true, 4));

    StartAndVerifyReturnValue(NodeDeactivationInfo(true, 5), true);
}

void Cases::Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario1()
{
    Start(NodeDeactivationInfo(false, 4));

    StartAndVerifyReturnValue(NodeDeactivationInfo(true, 4), false);
}

void Cases::Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario2()
{
    Start(NodeDeactivationInfo(false, 4));

    StartAndVerifyReturnValue(NodeDeactivationInfo(false, 4), false);
}

void Cases::Start_LowerInstanceReturnsFalse()
{
    Start(NodeDeactivationInfo(true, 4));

    StartAndVerifyReturnValue(NodeDeactivationInfo(true, 3), false);
}

void Cases::Start_HigherInstanceButWithNodeUpAckNotProcessedUpdatesState()
{
    SetNodeUpAckNotProcessed();

    auto value = NodeDeactivationInfo(true, 100);
    StartAndVerifyState(value, value);
}

void Cases::Start_MultipleCallsWithNodeUpAckNotProcessed()
{
    // consider node up ack for fmm arrives with true, 4. then node up ack for fm true, 2. true, 2 will also try to update which should fail
    SetNodeUpAckNotProcessed();

    auto initial = NodeDeactivationInfo(true, 4);
    Start(initial);

    StartAndVerifyState(NodeDeactivationInfo(true, 2), initial);
}

void Cases::Start_NodeUpAckNotProcessedReturnsFalse()
{
    SetNodeUpAckNotProcessed();

    StartAndVerifyReturnValue(NodeDeactivationInfo(true, 4), false);
}

void Cases::Finish_Deactivated_Deactivate_MatchingInstance_StartsCloseOperation()
{
    auto firstOp = StartAndFinish(NodeDeactivationInfo(false, 3));

    StartFinishAndVerify(NodeDeactivationInfo(false, 5), firstOp, false, false);
}

void Cases::Finish_Activated_Deactivate_MatchingInstance_StartsCloseOperation()
{
    auto firstOp = StartAndFinish(NodeDeactivationInfo(true, 3));

    StartFinishAndVerify(NodeDeactivationInfo(false, 5), firstOp, true, false);
}

void Cases::Finish_Deactivated_Activate_MatchingInstance_CancelClose()
{
    auto firstOp = StartAndFinish(NodeDeactivationInfo(false, 3));

    StartFinishAndVerify(NodeDeactivationInfo(true, 5), firstOp, false, true);
}

void Cases::Finish_Activated_Activate_MatchingInstance_IsNoOp()
{
    auto firstOp = StartAndFinish(NodeDeactivationInfo(true, 3));

    StartFinishAndVerify(NodeDeactivationInfo(true, 5), firstOp, true, true);
}

void Cases::Finish_LowerInstance_Activate_Ignored()
{
    auto firstOp = StartAndFinish(NodeDeactivationInfo(false, 3));

    auto current = Finish(NodeDeactivationInfo(true, 2));
    expect(firstOp == current) << fatal;

    Verify::IsTrueLogOnError(!current->IsCancelRequested, L"Should not be cancelled by lower");
}

void Cases::Finish_LowerInstance_Deactivate_Ignored()
{
    StartAndFinish(NodeDeactivationInfo(true, 3));

    auto current = Finish(NodeDeactivationInfo(false, 2));
    Verify::IsTrueLogOnError(current == nullptr, L"should not have started async op");
}

void Cases::Close_CancelsOperation()
{
    auto op = StartAndFinish(NodeDeactivationInfo(false, 4));

    Close();

    Verify::IsTrueLogOnError(op->IsCancelRequested, L"Is cancelled");
}

void Cases::Close_WhenActivated()
{
    StartAndFinish(NodeDeactivationInfo(true, 4));

    Close();
}

void Cases::Close_AfterActivateStart_ButBeforeFinish()
{
    Start(NodeDeactivationInfo(true, 1));

    Close();
}

void Cases::Close_AfterDeactivateStart_ButBeforeFinish()
{
    Start(NodeDeactivationInfo(false, 1));

    Close();
}

static const boost::ut::suite<"Unit/TestNodeDeactivationStateSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestNodeDeactivationStateSuite/Start_HigherInstanceIdActivates"_test = [] { Cases().Start_HigherInstanceIdActivates(); };
    "Unit/TestNodeDeactivationStateSuite/Start_SameInstanceIdDoesNotActivate"_test = [] { Cases().Start_SameInstanceIdDoesNotActivate(); };
    "Unit/TestNodeDeactivationStateSuite/Start_LowerInstanceIdDoesNotChange"_test = [] { Cases().Start_LowerInstanceIdDoesNotChange(); };
    "Unit/TestNodeDeactivationStateSuite/Start_MultipleActivationWithHigherInstanceId"_test = [] { Cases().Start_MultipleActivationWithHigherInstanceId(); };
    "Unit/TestNodeDeactivationStateSuite/Start_HigherInstanceReturnsTrue_DifferentIntent"_test = [] { Cases().Start_HigherInstanceReturnsTrue_DifferentIntent(); };
    "Unit/TestNodeDeactivationStateSuite/Start_HigherInstanceReturnsTrue_SameIntent"_test = [] { Cases().Start_HigherInstanceReturnsTrue_SameIntent(); };
    "Unit/TestNodeDeactivationStateSuite/Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario1"_test = [] { Cases().Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario1(); };
    "Unit/TestNodeDeactivationStateSuite/Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario2"_test = [] { Cases().Start_EqualInstanceReturnsFalseIfPreviouslyDeactivatedScenario2(); };
    "Unit/TestNodeDeactivationStateSuite/Start_LowerInstanceReturnsFalse"_test = [] { Cases().Start_LowerInstanceReturnsFalse(); };
    "Unit/TestNodeDeactivationStateSuite/Start_HigherInstanceButWithNodeUpAckNotProcessedUpdatesState"_test = [] { Cases().Start_HigherInstanceButWithNodeUpAckNotProcessedUpdatesState(); };
    "Unit/TestNodeDeactivationStateSuite/Start_MultipleCallsWithNodeUpAckNotProcessed"_test = [] { Cases().Start_MultipleCallsWithNodeUpAckNotProcessed(); };
    "Unit/TestNodeDeactivationStateSuite/Start_NodeUpAckNotProcessedReturnsFalse"_test = [] { Cases().Start_NodeUpAckNotProcessedReturnsFalse(); };
    "Unit/TestNodeDeactivationStateSuite/Finish_Deactivated_Deactivate_MatchingInstance_StartsCloseOperation"_test = [] { Cases().Finish_Deactivated_Deactivate_MatchingInstance_StartsCloseOperation(); };
    "Unit/TestNodeDeactivationStateSuite/Finish_Activated_Deactivate_MatchingInstance_StartsCloseOperation"_test = [] { Cases().Finish_Activated_Deactivate_MatchingInstance_StartsCloseOperation(); };
    "Unit/TestNodeDeactivationStateSuite/Finish_Deactivated_Activate_MatchingInstance_CancelClose"_test = [] { Cases().Finish_Deactivated_Activate_MatchingInstance_CancelClose(); };
    "Unit/TestNodeDeactivationStateSuite/Finish_Activated_Activate_MatchingInstance_IsNoOp"_test = [] { Cases().Finish_Activated_Activate_MatchingInstance_IsNoOp(); };
    "Unit/TestNodeDeactivationStateSuite/Finish_LowerInstance_Activate_Ignored"_test = [] { Cases().Finish_LowerInstance_Activate_Ignored(); };
    "Unit/TestNodeDeactivationStateSuite/Finish_LowerInstance_Deactivate_Ignored"_test = [] { Cases().Finish_LowerInstance_Deactivate_Ignored(); };
    "Unit/TestNodeDeactivationStateSuite/Close_CancelsOperation"_test = [] { Cases().Close_CancelsOperation(); };
    "Unit/TestNodeDeactivationStateSuite/Close_WhenActivated"_test = [] { Cases().Close_WhenActivated(); };
    "Unit/TestNodeDeactivationStateSuite/Close_AfterActivateStart_ButBeforeFinish"_test = [] { Cases().Close_AfterActivateStart_ButBeforeFinish(); };
    "Unit/TestNodeDeactivationStateSuite/Close_AfterDeactivateStart_ButBeforeFinish"_test = [] { Cases().Close_AfterDeactivateStart_ButBeforeFinish(); };
};
}


}
