// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ConfigEntry.h"
#include "Common/EnumTrace.h"
#include "FMMessageStage.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

class TestStateMachine_DeleteReplica
{
protected:
    void DeleteTest(std::wstring const & shortName, std::wstring const & initial, std::wstring const & finalState, std::function<void()> action, std::function<void()> verification);

    void CreateAndValidate(std::wstring const & shortName, std::wstring const & initial, std::function<void()> action, std::function<void()> verification);
    void CreateAndValidateReplicaCloseMessage(std::wstring const & shortName, std::wstring const & initial, std::function<void()> action);
    void CreateAndValidateReplicaCloseMode(std::wstring const & shortName, std::wstring const & initial, std::function<void()> action);

    void DeleteOfClosedReplicaWithIncomingHigherReplicaId(std::wstring const & shortName, std::function<void()> action, std::function<void()> verification);
    void DeleteOfClosedReplicaDoesNotSetDeletedOnStaleReplicaInstance(std::wstring const & shortName, std::function<void()> action, std::function<void()> verification);
    void DeleteOfClosedReplicaSetsDeletedOnCorrectReplicaInstance(std::wstring const & shortName, std::function<void()> action, std::function<void()> verification);
    
    void ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(std::wstring const & inital, std::function<void()> action);
    void ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(std::function<void()> action);
    void ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(std::wstring const & inital, std::function<void()> action);
    void ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(std::function<void()> action);

    void ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(std::wstring const & initial, std::function<void()> action);
    void ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(std::function<void()> action);
    void ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(std::wstring const & initial, std::function<void()> action);
    void ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(std::function<void()> action);

    void DeleteReplicaDownReplyTest(
        std::wstring const & shortName,
        std::wstring const & message,
        bool expected);

    TestStateMachine_DeleteReplica() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestStateMachine_DeleteReplica() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    ScenarioTest & GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_DeleteReplica::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();
    return true;
}

bool TestStateMachine_DeleteReplica::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_DeleteReplica::DeleteTest(std::wstring const & shortName, std::wstring const & initial, std::wstring const & finalState, std::function<void()> action, std::function<void()> verification)
{
    GetScenarioTest().AddFT(shortName, initial);
    action();
    GetScenarioTest().ValidateFT(shortName, finalState);
    verification();
}

void TestStateMachine_DeleteReplica::DeleteOfClosedReplicaDoesNotSetDeletedOnStaleReplicaInstance(std::wstring const & shortName, std::function<void()> action, std::function<void()> verification)
{
    DeleteTest(shortName, L"C None 000/000/411 1:2 -", L"C None 000/000/411 1:2 LP", action, verification);
}

void TestStateMachine_DeleteReplica::DeleteOfClosedReplicaSetsDeletedOnCorrectReplicaInstance(std::wstring const & shortName, std::function<void()> action, std::function<void()> verification)
{
    DeleteTest(shortName, L"C None 000/000/411 1:1 -", L"C None 000/000/411 1:1 LP", action, verification);
}

void TestStateMachine_DeleteReplica::DeleteOfClosedReplicaWithIncomingHigherReplicaId(std::wstring const & shortName, std::function<void()> action, std::function<void()> verification)
{
    DeleteTest(shortName, L"C None 000/000/411 1:1 -", L"C None 000/000/411 2:2 LP", action, verification);
}

void TestStateMachine_DeleteReplica::CreateAndValidate(std::wstring const & shortName, std::wstring const & initial, std::function<void()> action, std::function<void()> verification)
{
    GetScenarioTest().AddFT(shortName, initial);
    action();
    verification();
}

void TestStateMachine_DeleteReplica::CreateAndValidateReplicaCloseMessage(std::wstring const & shortName, std::wstring const & initial, std::function<void()> action)
{
    GetScenarioTest().AddFT(shortName, initial);
    action();
    GetScenarioTest().ValidateRAPMessage<MessageType::ReplicaClose>(shortName);
}

void TestStateMachine_DeleteReplica::CreateAndValidateReplicaCloseMode(std::wstring const & shortName, std::wstring const & initial, std::function<void()> action)
{
    GetScenarioTest().AddFT(shortName, initial);
    action();
    auto & ft = GetScenarioTest().GetFT(shortName);
    Verify::AreEqual(ft.CloseMode, ReplicaCloseMode::Obliterate, L"ReplicaCloseMode");
}

void TestStateMachine_DeleteReplica::ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(std::wstring const & initial, std::function<void()> action)
{
    CreateAndValidateReplicaCloseMessage(
        L"SV1",
        initial,
        action);
}

void TestStateMachine_DeleteReplica::ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(std::function<void()> action)
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(
        L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]",
        action);
}

void TestStateMachine_DeleteReplica::ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(std::wstring const & initial, std::function<void()> action)
{
    CreateAndValidateReplicaCloseMode(
        L"SV1",
        initial,
        action);
}

void TestStateMachine_DeleteReplica::ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(std::function<void()> action)
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(
        L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]",
        action);
}

void TestStateMachine_DeleteReplica::ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(std::wstring const & initial, std::function<void()> action)
{
    CreateAndValidateReplicaCloseMessage(
        L"SL1",
        initial,
        action);
}

void TestStateMachine_DeleteReplica::ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(std::function<void()> action)
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(
        L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]",
        action);
}

void TestStateMachine_DeleteReplica::ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(std::wstring const & initial, std::function<void()> action)
{
    CreateAndValidateReplicaCloseMode(
        L"SL1",
        initial,
        action);
}

void TestStateMachine_DeleteReplica::ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(std::function<void()> action)
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(
        L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]",
        action);
}

void TestStateMachine_DeleteReplica::DeleteReplicaDownReplyTest(
    std::wstring const & shortName,
    std::wstring const & message,
    bool expected)
{
    auto & test = holder_->Recreate();

    test.AddFT(shortName, L"C None 000/000/411 1:2 I");

    if (shortName == L"SL1")
    {
        test.ProcessFMMessageAndDrain<MessageType::RemoveInstance>(shortName, message);
    }
    else
    {
        test.ProcessFMMessageAndDrain<MessageType::DeleteReplica>(shortName, message);
    }

    auto & ft = test.GetFT(shortName);

    auto expectedMessageState = expected ? FMMessageStage::ReplicaDown : FMMessageStage::None;
    Verify::AreEqual(expectedMessageState, ft.FMMessageStage, L"FMMessageStage");
}

namespace StateMachine
{

namespace TestStateMachine_DeleteReplicaSuite
{
struct Cases : TestStateMachine_DeleteReplica
{
    void DeleteReplicaClosedFTStaleMessageTest();
    void RemoveInstanceClosedFTStaleMessageTest();
    void DeleteReplicaClosedFTTest();
    void RemoveInstanceClosedFTTest();
    void DeleteUpdatesStateIfClosed();
    void DeleteReplicaClosedFTHigherReplicaIdTest();
    void RemoveInstanceClosedFTHigherReplicaIdTest();
    void DeleteClearsReplicaDownReplyPendingForClosedIfReplicaIdIsSame();
    void DeleteDoesNotClearReplicaDownReplyPendingForClosedIfReplicaIdIsLower();
    void DeleteReplicaWithHigherCCEpoch();
    void DeleteReplicaWithHigherCCEpochAndForce();
    void DeleteReplicaWithLowerCCEpoch();
    void DeleteReplicaWithLowerCCEpochAndForce();
    void DeleteReplicaWithLowerLowerReplicaInstance();
    void DeleteReplicaWithLowerLowerReplicaInstanceAndForce();
    void DeleteReplicaForReplicaWithOpenPending();
    void DeleteReplicaWithForceForOpenPendingReplica();
    void DeleteReplicaWithForceForClosePendingReplica();
    void DeleteReplicaWithForceForDownReplica();
    void RemoveInstanceWithHigherCCEpoch();
    void RemoveInstanceWithHigherCCEpochAndForce();
    void RemoveInstanceWithLowerCCEpoch();
    void RemoveInstanceWithLowerCCEpochAndForce();
    void RemoveInstanceWithLowerLowerReplicaInstance();
    void RemoveInstanceWithLowerLowerReplicaInstanceAndForce();
    void RemoveInstanceForReplicaWithOpenPending();
    void RemoveInstanceWithForceForOpenPendingReplica();
    void RemoveInstanceForClosePendingReplica();
    void RemoveInstanceForDownReplica();
};

void Cases::DeleteReplicaClosedFTStaleMessageTest()
{
    DeleteOfClosedReplicaDoesNotSetDeletedOnStaleReplicaInstance(
        L"SV1",
        [this]() { GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/N RD U 1:1]"); },
        [this]() { GetScenarioTest().ValidateFMMessage<MessageType::DeleteReplicaReply>(L"SV1", L"000/411 [N/N DD D 1:2 n] Success"); });
}

void Cases::RemoveInstanceClosedFTStaleMessageTest()
{
    DeleteOfClosedReplicaDoesNotSetDeletedOnStaleReplicaInstance(
        L"SL1",
        [this]() { GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/411 [N/N RD U 1:1]"); },
        [this]() { GetScenarioTest().ValidateFMMessage<MessageType::RemoveInstanceReply>(L"SL1", L"000/411 [N/N DD D 1:2 n] Success"); });
}


void Cases::DeleteReplicaClosedFTTest()
{
    DeleteOfClosedReplicaSetsDeletedOnCorrectReplicaInstance(
        L"SV1",
        [this]() { GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/N RD U 1:1]"); },
        [this]() { GetScenarioTest().ValidateFMMessage<MessageType::DeleteReplicaReply>(L"SV1", L"000/411 [N/N DD D 1:1 n] Success"); });
}

void Cases::RemoveInstanceClosedFTTest()
{
    DeleteOfClosedReplicaSetsDeletedOnCorrectReplicaInstance(
        L"SL1",
        [this]() { GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/411 [N/N RD U 1:1]"); },
        [this]() { GetScenarioTest().ValidateFMMessage<MessageType::RemoveInstanceReply>(L"SL1", L"000/411 [N/N DD D 1:1 n] Success"); });
}

void Cases::DeleteUpdatesStateIfClosed()
{
    GetScenarioTest().AddFT(L"SP1", L"C None 000/000/411 1:1 -");
    GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SP1", L"000/522 [N/N RD U 1:1]");
    GetScenarioTest().ValidateFMMessage<MessageType::DeleteReplicaReply>(L"SP1", L"000/522 [N/N DD D 1:1 n] Success");
    GetScenarioTest().ValidateFT(L"SP1", L"C None 000/000/522 1:1 LP");
}


void Cases::DeleteReplicaClosedFTHigherReplicaIdTest()
{
    DeleteOfClosedReplicaWithIncomingHigherReplicaId(
        L"SV1",
        [this]() { GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/N RD U 2:2]"); },
        [this]() { GetScenarioTest().ValidateFMMessage<MessageType::DeleteReplicaReply>(L"SV1", L"000/411 [N/N DD D 1:1:2:2 n] Success"); });
}

void Cases::RemoveInstanceClosedFTHigherReplicaIdTest()
{
    DeleteOfClosedReplicaWithIncomingHigherReplicaId(
        L"SL1",
        [this]() { GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/411 [N/N RD U 2:2]"); },
        [this]() { GetScenarioTest().ValidateFMMessage<MessageType::RemoveInstanceReply>(L"SL1", L"000/411 [N/N DD D 1:1:2:2 n] Success"); });
}

void Cases::DeleteClearsReplicaDownReplyPendingForClosedIfReplicaIdIsSame()
{
    auto message = L"000/411 [N/N DD D 1:2]";
    DeleteReplicaDownReplyTest(L"SL1", message, false);
    DeleteReplicaDownReplyTest(L"SV1", message, false);
}

void Cases::DeleteDoesNotClearReplicaDownReplyPendingForClosedIfReplicaIdIsLower()
{
    auto message = L"000/411 [N/N DD D 1:1:0:1]";
    DeleteReplicaDownReplyTest(L"SL1", message, true);
    DeleteReplicaDownReplyTest(L"SV1", message, true);
}

void Cases::DeleteReplicaWithHigherCCEpoch()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/412 [N/P RD U 1:2]"); });
}

void Cases::DeleteReplicaWithHigherCCEpochAndForce()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/412 [N/P RD U 1:2] true"); });
}

void Cases::DeleteReplicaWithLowerCCEpoch()
{
    CreateAndValidate(
        L"SV1",
        L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/410 [N/P RD U 1:2]"); },
        [this]() {GetScenarioTest().ValidateFT(L"SV1", L"O None 000/000/411 1:2 CM [N/N/P RD U N F 1:2]"); }); // stale DeleteReplica with lower Epoch will be ignored
}

void Cases::DeleteReplicaWithLowerCCEpochAndForce()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/410 [N/P RD U 1:2] true"); });
}

void Cases::DeleteReplicaWithLowerLowerReplicaInstance()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/P RD U 1:1]"); });
}

void Cases::DeleteReplicaWithLowerLowerReplicaInstanceAndForce()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/P RD U 1:1] true"); });
}

void Cases::DeleteReplicaForReplicaWithOpenPending()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMessage(
        L"O None 000/000/411 1:2 SM [N/N/P IC U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/P RD U 1:1]"); });
}

void Cases::DeleteReplicaWithForceForOpenPendingReplica()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(
        L"O None 000/000/411 1:2 SM [N/N/P IC U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/P RD U 1:1] true"); });
}

void Cases::DeleteReplicaWithForceForClosePendingReplica()
{
    CreateAndValidate(
        L"SV1",
        L"O None 000/000/411 1:2 CHc [N/N/P RD U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/P RD U 1:1] true"); },
        [this]() {GetScenarioTest().ValidateFT(L"SV1", L"C None 000/000/411 1:2 G -"); });
}

void Cases::DeleteReplicaWithForceForDownReplica()
{
    ProcessDeleteReplicaMessageAndValidateReplicaCloseMode(
        L"O None 000/000/411 1:2 CM [N/N/P RD D N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SV1", L"000/411 [N/P RD D 1:1] true"); });
}

void Cases::RemoveInstanceWithHigherCCEpoch()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/412 [N/N RD U 1:1]"); });
}

void Cases::RemoveInstanceWithHigherCCEpochAndForce()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/412 [N/N RD U 1:1] true"); });
}

void Cases::RemoveInstanceWithLowerCCEpoch()
{
    CreateAndValidate(
        L"SL1",
        L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/410 [N/N RD U 1:1]"); },
        [this]() {GetScenarioTest().ValidateFT(L"SL1", L"O None 000/000/411 1:1 CM [N/N/N RD U N F 1:1]"); }); // stale RemoveInstance with lower Epoch will be ignored
}

void Cases::RemoveInstanceWithLowerCCEpochAndForce()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/410 [N/N RD U 1:1] true"); });
}

void Cases::RemoveInstanceWithLowerLowerReplicaInstance()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(
        L"O None 000/000/411 1:2 CM [N/N/N RD U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/411 [N/N RD U 1:1]"); });
}

void Cases::RemoveInstanceWithLowerLowerReplicaInstanceAndForce()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(
        L"O None 000/000/411 1:2 CM [N/N/N RD U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::RemoveInstance>(L"SL1", L"000/411 [N/N RD U 1:1] true"); });
}

void Cases::RemoveInstanceForReplicaWithOpenPending()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(
        L"O None 000/000/411 1:2 SM [N/N/N IC U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SL1", L"000/411 [N/N RD U 1:1]"); });
}

void Cases::RemoveInstanceWithForceForOpenPendingReplica()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMessage(
        L"O None 000/000/411 1:2 SM [N/N/N IC U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SL1", L"000/411 [N/N RD U 1:1]"); });
}

void Cases::RemoveInstanceForClosePendingReplica()
{
    CreateAndValidate(
        L"SL1",
        L"O None 000/000/411 1:2 CHc [N/N/N RD U N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SL1", L"000/411 [N/N RD U 1:1] true"); },
        [this]() {GetScenarioTest().ValidateFT(L"SL1", L"C None 000/000/411 1:2 G -"); });
}

void Cases::RemoveInstanceForDownReplica()
{
    ProcessRemoveInstanceMessageAndValidateReplicaCloseMode(
        L"O None 000/000/411 1:2 CM [N/N/N RD D N F 1:2]",
        [this]() {GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(L"SL1", L"000/411 [N/N RD D 1:1] true"); });
}

static const boost::ut::suite<"StateMachine/TestStateMachine_DeleteReplicaSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaClosedFTStaleMessageTest"_test = [] { Cases().DeleteReplicaClosedFTStaleMessageTest(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceClosedFTStaleMessageTest"_test = [] { Cases().RemoveInstanceClosedFTStaleMessageTest(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaClosedFTTest"_test = [] { Cases().DeleteReplicaClosedFTTest(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceClosedFTTest"_test = [] { Cases().RemoveInstanceClosedFTTest(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteUpdatesStateIfClosed"_test = [] { Cases().DeleteUpdatesStateIfClosed(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaClosedFTHigherReplicaIdTest"_test = [] { Cases().DeleteReplicaClosedFTHigherReplicaIdTest(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceClosedFTHigherReplicaIdTest"_test = [] { Cases().RemoveInstanceClosedFTHigherReplicaIdTest(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteClearsReplicaDownReplyPendingForClosedIfReplicaIdIsSame"_test = [] { Cases().DeleteClearsReplicaDownReplyPendingForClosedIfReplicaIdIsSame(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteDoesNotClearReplicaDownReplyPendingForClosedIfReplicaIdIsLower"_test = [] { Cases().DeleteDoesNotClearReplicaDownReplyPendingForClosedIfReplicaIdIsLower(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithHigherCCEpoch"_test = [] { Cases().DeleteReplicaWithHigherCCEpoch(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithHigherCCEpochAndForce"_test = [] { Cases().DeleteReplicaWithHigherCCEpochAndForce(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithLowerCCEpoch"_test = [] { Cases().DeleteReplicaWithLowerCCEpoch(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithLowerCCEpochAndForce"_test = [] { Cases().DeleteReplicaWithLowerCCEpochAndForce(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithLowerLowerReplicaInstance"_test = [] { Cases().DeleteReplicaWithLowerLowerReplicaInstance(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithLowerLowerReplicaInstanceAndForce"_test = [] { Cases().DeleteReplicaWithLowerLowerReplicaInstanceAndForce(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaForReplicaWithOpenPending"_test = [] { Cases().DeleteReplicaForReplicaWithOpenPending(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithForceForOpenPendingReplica"_test = [] { Cases().DeleteReplicaWithForceForOpenPendingReplica(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithForceForClosePendingReplica"_test = [] { Cases().DeleteReplicaWithForceForClosePendingReplica(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/DeleteReplicaWithForceForDownReplica"_test = [] { Cases().DeleteReplicaWithForceForDownReplica(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceWithHigherCCEpoch"_test = [] { Cases().RemoveInstanceWithHigherCCEpoch(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceWithHigherCCEpochAndForce"_test = [] { Cases().RemoveInstanceWithHigherCCEpochAndForce(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceWithLowerCCEpoch"_test = [] { Cases().RemoveInstanceWithLowerCCEpoch(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceWithLowerCCEpochAndForce"_test = [] { Cases().RemoveInstanceWithLowerCCEpochAndForce(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceWithLowerLowerReplicaInstance"_test = [] { Cases().RemoveInstanceWithLowerLowerReplicaInstance(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceWithLowerLowerReplicaInstanceAndForce"_test = [] { Cases().RemoveInstanceWithLowerLowerReplicaInstanceAndForce(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceForReplicaWithOpenPending"_test = [] { Cases().RemoveInstanceForReplicaWithOpenPending(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceWithForceForOpenPendingReplica"_test = [] { Cases().RemoveInstanceWithForceForOpenPendingReplica(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceForClosePendingReplica"_test = [] { Cases().RemoveInstanceForClosePendingReplica(); };
    "StateMachine/TestStateMachine_DeleteReplicaSuite/RemoveInstanceForDownReplica"_test = [] { Cases().RemoveInstanceForDownReplica(); };
};
}

}
