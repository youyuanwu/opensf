// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

class TestStateMachine_GetLSNReply
{
protected:
        TestStateMachine_GetLSNReply() { expect(TestSetup()) << fatal; }
        bool TestSetup();
    ~TestStateMachine_GetLSNReply() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void RunUpReplicaReplyGetLSNTest(std::wstring const & replicaInitial, std::wstring const & reply, std::wstring const & replicaExpected);
    void RunUpReplicaReplyGetLSNTest(std::wstring const & reply, std::wstring const & replicaExpected);
    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_GetLSNReply::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();
    return true;
}

bool TestStateMachine_GetLSNReply::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_GetLSNReply::RunUpReplicaReplyGetLSNTest(std::wstring const & replicaInitial, std::wstring const & reply, std::wstring const & replicaExpected)
{
    auto ftMaker = [](std::wstring const & remoteReplica) { return wformatString("O Phase1_GetLSN 411/000/522 1:1 CM [S/N/P RD U N F 1:1] {0} [S/N/S RD U RA F 5:1]", remoteReplica); };

    auto shortName = L"SP1";
    auto & test = holder_->Recreate();

    test.AddFT(shortName, ftMaker(replicaInitial));

    test.ProcessRemoteRAMessageAndDrain<MessageType::GetLSNReply>(2, shortName, reply);

    test.ValidateFT(shortName, ftMaker(replicaExpected));
}

void TestStateMachine_GetLSNReply::RunUpReplicaReplyGetLSNTest(std::wstring const & reply, std::wstring const & replicaExpected)
{
    RunUpReplicaReplyGetLSNTest(L"[S/N/S RD U RA F 2:1:2:1]", reply, replicaExpected);
}

namespace StateMachine
{

namespace TestStateMachine_GetLSNReplySuite
{
struct Cases : TestStateMachine_GetLSNReply
{
    void NoDeactivationInfo_SetsLSN();
    void DeactivationInfo_SetsLSN();
    void Dropped_MarksReplicaAsDropped();
    void NotFound_MarksReplicaAsNotFound();
    void NotFound_DoesNotChangeReplicaState();
};

void Cases::NoDeactivationInfo_SetsLSN()
{
    RunUpReplicaReplyGetLSNTest(L"411/522 {000:-1} [N/N RD U 2:1 5 5] Success", L"[S/N/S RD U N F 2:1 5 5 000:-1]");
}

void Cases::DeactivationInfo_SetsLSN()
{
    RunUpReplicaReplyGetLSNTest(L"411/522 {411:7} [N/N RD U 2:1 5 5] Success", L"[S/N/S RD U N F 2:1 5 5 411:7]");
}

void Cases::Dropped_MarksReplicaAsDropped()
{
    RunUpReplicaReplyGetLSNTest(L"411/522 {000:-1} [N/N DD U 2:1 -1 -1] Success", L"[S/N/S DD D N F 2:1]");
}

void Cases::NotFound_MarksReplicaAsNotFound()
{
    RunUpReplicaReplyGetLSNTest(L"411/522 {000:-1} [N/N RD U 2:1:3:1 -1 -1] NotFound", L"[S/N/S RD U N F 2:1 -2 -2]");
}

void Cases::NotFound_DoesNotChangeReplicaState()
{
    RunUpReplicaReplyGetLSNTest(L"[S/N/S IB U RA F 2:1:2:1]", L"411/522 {000:-1} [N/N RD U 2:1:3:1 -1 -1] NotFound", L"[S/N/S IB U N F 2:1 -2 -2]");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_GetLSNReplySuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_GetLSNReplySuite/NoDeactivationInfo_SetsLSN"_test = [] { Cases().NoDeactivationInfo_SetsLSN(); };
    "StateMachine/TestStateMachine_GetLSNReplySuite/DeactivationInfo_SetsLSN"_test = [] { Cases().DeactivationInfo_SetsLSN(); };
    "StateMachine/TestStateMachine_GetLSNReplySuite/Dropped_MarksReplicaAsDropped"_test = [] { Cases().Dropped_MarksReplicaAsDropped(); };
    "StateMachine/TestStateMachine_GetLSNReplySuite/NotFound_MarksReplicaAsNotFound"_test = [] { Cases().NotFound_MarksReplicaAsNotFound(); };
    "StateMachine/TestStateMachine_GetLSNReplySuite/NotFound_DoesNotChangeReplicaState"_test = [] { Cases().NotFound_DoesNotChangeReplicaState(); };
};
}

}
