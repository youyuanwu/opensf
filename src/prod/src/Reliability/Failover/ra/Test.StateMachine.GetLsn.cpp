// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ConfigEntry.h"

import std;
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

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;

class TestStateMachine_GetLSN
{
protected:
    TestStateMachine_GetLSN() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_GetLSN() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void GetLsnClosedTestCase(std::wstring const & initial, std::wstring const & finalExpected, std::wstring const & replyExpected);
    void AddFT(std::wstring const & state)
    {
        GetScenarioTest().AddFT(L"SP1", state);
    }

    ScenarioTest & GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    ScenarioTest & RunTest(std::wstring const & initial);

    ScenarioTest & RunTestAndVerify(
        std::wstring const & initial,
        std::function<void(ScenarioTest &)> func,
        std::wstring const & expected);

    ScenarioTestHolderUPtr holder_;
    ScenarioTestUPtr scenarioTest_;
};

bool TestStateMachine_GetLSN::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();
    scenarioTest_ = ScenarioTest::Create();
    return true;
}

bool TestStateMachine_GetLSN::TestCleanup()
{
    holder_.reset();
    return scenarioTest_->Cleanup();
}

ScenarioTest & TestStateMachine_GetLSN::RunTest(std::wstring const & initial)
{
    auto & scenarioTest = holder_->Recreate();

    scenarioTest.AddFT(L"SP1", initial);

    return scenarioTest;
}

ScenarioTest & TestStateMachine_GetLSN::RunTestAndVerify(std::wstring const & initial, std::function<void(ScenarioTest&)> func, std::wstring const & expected)
{
    auto & scenarioTest = RunTest(initial);

    func(scenarioTest);

    scenarioTest.ValidateFT(L"SP1", expected);

    return scenarioTest;
}

void TestStateMachine_GetLSN::GetLsnClosedTestCase(std::wstring const & initial, std::wstring const & finalExpected, std::wstring const & replyExpected)
{
    auto ftShortName = L"SP1";

    if (!initial.empty())
    {
        scenarioTest_->AddFT(ftShortName, initial);
    }

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::GetLSN>(2, ftShortName, L"411/522 [S/S IB U 1:1]");

    if (finalExpected.empty())
    {
        scenarioTest_->ValidateFTIsNull(ftShortName);
    }
    else
    {
        scenarioTest_->ValidateFT(ftShortName, finalExpected);
    }

    scenarioTest_->ValidateRAMessage<MessageType::GetLSNReply>(2, ftShortName, replyExpected);
}

namespace StateMachine
{

namespace TestStateMachine_GetLSNSuite
{
struct Cases : TestStateMachine_GetLSN
{
    void GetLsnCreateReplicaRace();
    void PartialDeactivationEpochSupport_NonDeactivationEpochReplicaIsMostAdvanced();
    void PartialDeactivationEpochSupport_DeactivationEpochReplicaIsMostAdvanced();
    void GetLsn_NullReplica_ReturnsNotFound();
    void GetLsn_DifferentReplica_ReturnsNotFound();
    void GetLsn_SameReplica_ReturnsDropped();
    void GetLsn_SameReplica_DifferentInstance_ReturnsDropped();
    void GetLsn_DeactivationInfoInvalid_ReturnsLsn();
    void GetLsn_ResetsSenderNode();
};

void Cases::GetLsnCreateReplicaRace()
{
    // Regression test for #1489084
    //1. Primary RA sends GetLSN to secondary
    //2. Secondary sends GetStatus to RAP
    //3. RAP completes but reply is delayed
    //4. Primary then retries and GEtLSN completes
    //5. Primary sends CreateReplica
    //6. Secondary completes create and resets SenderNode
    //7. GetLSNReply at step 3 arrives but asserts at RA saying invalid node is the target

    scenarioTest_->AddFT(L"SP1", L"O None 000/000/411 {411:0} 2:1 CM [N/N/S SB U N F 2:1] [N/N/P RD U N F 1:1]");
    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::GetLSN>(1, L"SP1", L"411/422 [N/S RD U 2:1]");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorGetStatusReply>(L"SP1", L"000/422 [N/S RD U 2:1 1 1] Success -");

    scenarioTest_->ResetAll();
    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::CreateReplica>(1, L"SP1", L"411/422 [S/S IB U 2:1]");
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicaOpenReply>(L"SP1", L"000/422 [N/I RD U 2:1] Success -");

    // This should not assert
    scenarioTest_->ResetAll();
    scenarioTest_->ProcessRAPMessageAndDrain<MessageType::ReplicatorGetStatusReply>(L"SP1", L"000/422 [N/S RD U 2:1 1 1] Success -");

    scenarioTest_->ValidateFT(L"SP1", L"O None 411/000/422 {411:0} 2:1 CM [S/N/I IB U N F 2:1] [P/N/P RD U N F 1:1]");
    scenarioTest_->ValidateNoMessages();
}

void Cases::PartialDeactivationEpochSupport_NonDeactivationEpochReplicaIsMostAdvanced()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase1_GetLSN 411/000/522 {411:0} 1:1 CM [S/N/P RD U N F 1:1 2 2 411:0] [P/N/S SB U N F 2:1 3 3 411:0] [S/N/S RD U RA F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(3, L"SP1", L"411/522 {000:-1} [S/S RD U 3:1 4 4] Success");

    scenarioTest_->ValidateFMMessage<MessageType::ChangeConfiguration>(L"SP1", L"411/522 [N/P RD U 1:1 -1 -1] [N/S SB U 2:1 -1 -1] [N/S RD U 3:1 4 4]");
}

void Cases::PartialDeactivationEpochSupport_DeactivationEpochReplicaIsMostAdvanced()
{
    scenarioTest_->AddFT(L"SP1", L"O Phase1_GetLSN 411/000/522 {411:0} 1:1 CM [S/N/P RD U N F 1:1 1 6 411:0] [P/N/S SB U N F 2:1 3 3 411:0] [S/N/S RD U RA F 3:1]");

    scenarioTest_->ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(3, L"SP1", L"411/522 {000:-1} [S/S RD U 3:1 4 4] Success");

    scenarioTest_->ValidateFT(L"SP1", L"O Phase2_Catchup 411/000/522 {411:0} 1:1 CMN [S/N/P RD U N F 1:1 1 6 411:0] [P/N/S SB U N F 2:1 3 3 411:0] [S/N/S RD U N F 3:1 4 4 000:-1]");
}

void Cases::GetLsn_NullReplica_ReturnsNotFound()
{
    GetLsnClosedTestCase(L"", L"", L"411/522 {000:-1} [S/S IB U 1:1] NotFound");
}

void Cases::GetLsn_DifferentReplica_ReturnsNotFound()
{
    GetLsnClosedTestCase(L"C None 000/000/522 3:3 -", L"C None 000/000/522 3:3 -", L"411/522 {000:-1} [S/S IB U 1:1] NotFound");
}

void Cases::GetLsn_SameReplica_ReturnsDropped()
{
    GetLsnClosedTestCase(L"C None 000/000/522 1:1 -", L"C None 000/000/522 1:1 -", L"000/522 {000:-1} [N/N DD U 1:1 n] Success");
}

void Cases::GetLsn_SameReplica_DifferentInstance_ReturnsDropped()
{
    // It is important that the same instance id is returned
    // GetLSN Reply cannot handle a different instance id
    GetLsnClosedTestCase(L"C None 000/000/522 1:2 -", L"C None 000/000/522 1:2 -", L"000/522 {000:-1} [N/N DD U 1:1 n] Success");
}

void Cases::GetLsn_DeactivationInfoInvalid_ReturnsLsn()
{
    auto & test = holder_->Recreate();

    test.AddFT(L"SP1", L"O None 000/000/411 {000:-1} 1:1 CM [N/N/S RD U N F 1:1]");

    test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSN>(2, L"SP1", L"411/522 [S/S RD U 1:1]");

    test.ValidateNoRAMessage();
    test.ValidateRAPMessage<MessageType::ReplicatorUpdateEpochAndGetStatus>(L"SP1");
}

void Cases::GetLsn_ResetsSenderNode()
{
    auto & test = holder_->Recreate();
    test.AddFT(L"SP1", L"O None 000/000/411 1:1 CM [N/N/S RD U N F 1:1] [N/N/S RD U N F 2:1] [N/N/P RD U N F 3:1]");
    
    test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSN>(3, L"SP1", L"411/422 [S/S RD U 1:1]");
    Verify::AreEqual(test.GetFT(L"SP1").SenderNode, Reader::ReadHelper<ReplicaAndNodeId>(L"3:1").CreateNodeInstance(), L"Sender node");

    test.ProcessRAPMessageAndDrain<MessageType::ReplicatorUpdateEpochAndGetStatusReply>(L"SP1", L"411/422 [S/S RD U 1:1 100 500] Success -");
    Verify::AreEqual(test.GetFT(L"SP1").SenderNode, ReconfigurationAgent::InvalidNode, L"Sender node");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_GetLSNSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_GetLSNSuite/GetLsnCreateReplicaRace"_test = [] { Cases().GetLsnCreateReplicaRace(); };
    "StateMachine/TestStateMachine_GetLSNSuite/PartialDeactivationEpochSupport_NonDeactivationEpochReplicaIsMostAdvanced"_test = [] { Cases().PartialDeactivationEpochSupport_NonDeactivationEpochReplicaIsMostAdvanced(); };
    "StateMachine/TestStateMachine_GetLSNSuite/PartialDeactivationEpochSupport_DeactivationEpochReplicaIsMostAdvanced"_test = [] { Cases().PartialDeactivationEpochSupport_DeactivationEpochReplicaIsMostAdvanced(); };
    "StateMachine/TestStateMachine_GetLSNSuite/GetLsn_NullReplica_ReturnsNotFound"_test = [] { Cases().GetLsn_NullReplica_ReturnsNotFound(); };
    "StateMachine/TestStateMachine_GetLSNSuite/GetLsn_DifferentReplica_ReturnsNotFound"_test = [] { Cases().GetLsn_DifferentReplica_ReturnsNotFound(); };
    "StateMachine/TestStateMachine_GetLSNSuite/GetLsn_SameReplica_ReturnsDropped"_test = [] { Cases().GetLsn_SameReplica_ReturnsDropped(); };
    "StateMachine/TestStateMachine_GetLSNSuite/GetLsn_SameReplica_DifferentInstance_ReturnsDropped"_test = [] { Cases().GetLsn_SameReplica_DifferentInstance_ReturnsDropped(); };
    "StateMachine/TestStateMachine_GetLSNSuite/GetLsn_DeactivationInfoInvalid_ReturnsLsn"_test = [] { Cases().GetLsn_DeactivationInfoInvalid_ReturnsLsn(); };
    "StateMachine/TestStateMachine_GetLSNSuite/GetLsn_ResetsSenderNode"_test = [] { Cases().GetLsn_ResetsSenderNode(); };
};
}

}
