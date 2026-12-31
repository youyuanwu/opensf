// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ScenarioTypes.h"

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
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;

class TestNodeDeactivationStateProcessor
{
protected:
    TestNodeDeactivationStateProcessor()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestNodeDeactivationStateProcessor()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void AddOpenFT()
    {
        GetScenarioTest().AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    }

    void AddDownFT()
    {
        GetScenarioTest().AddFT(L"SP1", L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
    }

    void VerifyDown()
    {
        Verify::IsTrueLogOnError(!GetFT().LocalReplica.IsUp, L"FT is down");
    }

    void VerifyNotClosing()
    {
        Verify::IsTrueLogOnError(!GetFT().LocalReplicaClosePending.IsSet, L"FT is not closing");
    }

    void VerifyOpening()
    {
        Verify::AreEqualLogOnError(RAReplicaOpenMode::Reopen, GetFT().OpenMode, L"FT is opening");
    }

    void VerifyClosing()
    {
        Verify::AreEqualLogOnError(ReplicaCloseMode::DeactivateNode, GetFT().CloseMode, L"FT is closing");
    }

    FailoverUnit & GetFT()
    {
        return GetScenarioTest().GetFT(L"SP1");
    }

    ScenarioTest & GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    void PerformStateChange(NodeDeactivationInfo const & newInfo)
    {
        processor_->ProcessActivationStateChange(L"a", *state_, newInfo);
    }

    void PerformStateChangeAndDrain(NodeDeactivationInfo const & newInfo)
    {
        PerformStateChange(newInfo);

        GetScenarioTest().DrainJobQueues();
    }

protected:
    NodeDeactivationStateUPtr state_;
    NodeDeactivationStateProcessorUPtr processor_;
    ScenarioTestHolderUPtr holder_;
};

bool TestNodeDeactivationStateProcessor::TestSetup()
{
    holder_ = ScenarioTestHolder::Create(UnitTestContext::Option::StubJobQueueManager | UnitTestContext::Option::TestAssertEnabled);

    state_ = std::make_unique<NodeDeactivationState>(
        *FailoverManagerId::Fm,
        GetScenarioTest().RA);

    processor_ = std::make_unique<NodeDeactivationStateProcessor>(GetScenarioTest().RA);
    
    return true;
}

bool TestNodeDeactivationStateProcessor::TestCleanup()
{
    state_->Close();
    return true;
}

namespace StateMachine
{

namespace TestNodeDeactivationStateProcessorSuite
{
struct Cases : TestNodeDeactivationStateProcessor
{
    void Deactivate_Closes_FTs();
    void Activate_Opens_FTs();
    void Stale_Activate_Is_Rejected();
    void Stale_Deactivate_Is_Rejected();
    void Stale_EnqueuedActivate_Is_Rejected();
    void Stale_EnqueuedDeactivate_Is_Rejected();
    void End_Calls_Finish();
    void End_Calls_Finish_Staleness();
};

void Cases::Deactivate_Closes_FTs()
{
    AddOpenFT();

    PerformStateChangeAndDrain(NodeDeactivationInfo(false, 4));

    VerifyClosing();
}

void Cases::Activate_Opens_FTs()
{
    AddDownFT();

    PerformStateChangeAndDrain(NodeDeactivationInfo(true, 4));

    VerifyOpening();
}

void Cases::Stale_Activate_Is_Rejected()
{
    AddDownFT();

    PerformStateChange(NodeDeactivationInfo(false, 5));

    PerformStateChangeAndDrain(NodeDeactivationInfo(true, 4));

    VerifyDown();
}

void Cases::Stale_Deactivate_Is_Rejected()
{
    AddDownFT();

    PerformStateChange(NodeDeactivationInfo(true, 5));

    PerformStateChangeAndDrain(NodeDeactivationInfo(false, 4));

    VerifyOpening();
}

void Cases::Stale_EnqueuedActivate_Is_Rejected()
{
    AddDownFT();

    PerformStateChange(NodeDeactivationInfo(true, 4));

    PerformStateChangeAndDrain(NodeDeactivationInfo(false, 5));

    VerifyDown();
}

void Cases::Stale_EnqueuedDeactivate_Is_Rejected()
{
    AddOpenFT();

    PerformStateChange(NodeDeactivationInfo(false, 4));

    PerformStateChangeAndDrain(NodeDeactivationInfo(true, 5));

    VerifyNotClosing();
}

void Cases::End_Calls_Finish()
{
    PerformStateChangeAndDrain(NodeDeactivationInfo(false, 5));

    Verify::IsTrueLogOnError(state_->Test_GetAsyncOp() != nullptr, L"deactivate op should start");
}

void Cases::End_Calls_Finish_Staleness()
{
    PerformStateChange(NodeDeactivationInfo(false, 5));
    
    PerformStateChangeAndDrain(NodeDeactivationInfo(true, 6));

    Verify::IsTrueLogOnError(state_->Test_GetAsyncOp() == nullptr, L"deactivate op should be null");
}
static const boost::ut::suite<"StateMachine/TestNodeDeactivationStateProcessorSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestNodeDeactivationStateProcessorSuite/Deactivate_Closes_FTs"_test = [] { Cases().Deactivate_Closes_FTs(); };
    "StateMachine/TestNodeDeactivationStateProcessorSuite/Activate_Opens_FTs"_test = [] { Cases().Activate_Opens_FTs(); };
    "StateMachine/TestNodeDeactivationStateProcessorSuite/Stale_Activate_Is_Rejected"_test = [] { Cases().Stale_Activate_Is_Rejected(); };
    "StateMachine/TestNodeDeactivationStateProcessorSuite/Stale_Deactivate_Is_Rejected"_test = [] { Cases().Stale_Deactivate_Is_Rejected(); };
    "StateMachine/TestNodeDeactivationStateProcessorSuite/Stale_EnqueuedActivate_Is_Rejected"_test = [] { Cases().Stale_EnqueuedActivate_Is_Rejected(); };
    "StateMachine/TestNodeDeactivationStateProcessorSuite/Stale_EnqueuedDeactivate_Is_Rejected"_test = [] { Cases().Stale_EnqueuedDeactivate_Is_Rejected(); };
    "StateMachine/TestNodeDeactivationStateProcessorSuite/End_Calls_Finish"_test = [] { Cases().End_Calls_Finish(); };
    "StateMachine/TestNodeDeactivationStateProcessorSuite/End_Calls_Finish_Staleness"_test = [] { Cases().End_Calls_Finish_Staleness(); };
};
}


}
