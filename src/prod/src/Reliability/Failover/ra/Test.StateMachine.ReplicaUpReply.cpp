// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include "Common/ConfigEntry.h"
#include "Common/EnumTrace.h"
#include "FMMessageStage.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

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
    const std::wstring FT = L"SP1";
    const std::wstring Volatile = L"SV1";
    const std::wstring Persisted = L"SP1";

    struct Info
    {
        Info() : IsUp(true) {}

        std::int64_t ReplicaId;
        std::int64_t ReplicaInstanceId;
        Reliability::ReplicaStates::Enum State;
        bool IsUp;
    };
}

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace ReliabilityUnitTest
        {
            namespace StateManagement
            {
                template<>
                struct ReaderImpl<Info>
                {
                    static bool Read(std::wstring const & value, ReadOption::Enum, ReadContext const & context, Info & rv)
                    {
                        ErrorLogger errLogger(L"Info", value);
                        Reader reader(value, context);

                        rv = Info();
                        if (!reader.Read<Reliability::ReplicaStates::Enum>(L' ', rv.State))
                        {
                            errLogger.Log(L"State");
                            return false;
                        }

                        if (!reader.Read<std::int64_t>(L':', rv.ReplicaId))
                        {
                            errLogger.Log(L"ReplicaId");
                            return false;
                        }

                        if (!reader.Read<std::int64_t>(L' ', rv.ReplicaInstanceId))
                        {
                            errLogger.Log(L"ReplicaInstanceId");
                            return false;
                        }

                        if (!reader.IsEOF)
                        {
                            if (!reader.Read<bool>(L' ', rv.IsUp))
                            {
                                errLogger.Log(L"IsUp");
                                return false;
                            }
                        }

                        return true;
                    }
                };
            }
        }
    }
}

class TestStateMachine_ReplicaUpReply : public StateMachineTestBase
{
protected:

    void AddReplicaDroppedReplyPendingFT()
    {
        Test.AddFT(FT, L"C None 000/000/411 1:2 G");
    }

    void AddReplicaUpReplyPendingFT()
    {
        Test.AddFT(FT, L"O None 000/000/411 1:1 CMK [N/N/P SB U N F 1:1]");
    }

    void AddClosedDownReplyPendingFT(std::wstring const & ft)
    {
        AddFT(ft, L"C None 000/000/411 1:1 I");
    }

    void AddDownDownReplyPendingFT(std::wstring const & ft)
    {
        AddFT(ft, L"O None 000/000/411 1:1 1 I [N/N/P SB D N F 1:1]");
    }

    void AddReopeningDownReplyPendingFT(std::wstring const & ft)
    {
        AddFT(ft, L"O None 000/000/411 1:2 1 IS [N/N/P SB U N F 1:2]");
    }

    void AddFT(std::wstring const & ft, std::wstring const & state)
    {
        Test.AddFT(ft, state);
    }

    void ProcessMessage(std::wstring const & msg)
    {
        Test.ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(msg);
    }

    CommitTypeDescriptionUtility ProcessOnFT(std::wstring const & replicaDesc)
    {
        return ProcessOnFT(FT, replicaDesc);
    }

    CommitTypeDescriptionUtility ProcessOnFT(std::wstring const & ftShortName, std::wstring const & replicaDesc)
    {
        auto & ft = Test.GetFT(ftShortName);

        auto info = Reader::ReadHelper<Info>(replicaDesc);
        ReplicaDescription desc;
        desc.ReplicaId = info.ReplicaId;
        desc.InstanceId = info.ReplicaInstanceId;
        desc.State = info.State;
        desc.IsUp = info.IsUp;

        return Test.EntityExecutionContextTestUtilityObj.ExecuteEntityProcessor(
            ftShortName,
            [&](Infrastructure::EntityExecutionContext& base)
        {
            auto & context = base.As<FailoverUnitEntityExecutionContext>();
            ft.ProcessReplicaUpReply(desc, context);
        });
    }

    void VerifyReplicaDroppedPending()
    {
        Verify(FMMessageStage::ReplicaDropped);
    }

    void VerifyCleared()
    {
        Verify(FMMessageStage::None);
    }

    void VerifyCleared(std::wstring const & ft)
    {
        Verify(ft, FMMessageStage::None);
    }

    void Verify(FMMessageStage::Enum expected)
    {
        Verify(FT, expected);
    }

    void Verify(std::wstring const & ftShortName, FMMessageStage::Enum expected)
    {
        auto & ft = Test.GetFT(ftShortName);

        Verify::AreEqual(expected, ft.FMMessageStage, L"FMMessageStage");
    }

    void RunReplicaUpReplyTest(bool isNodeActivated, std::wstring const & testName, std::wstring const & shortName, std::wstring const & initial, std::wstring const & message, std::wstring const & final)
    {
        Recreate();

        Test.SetNodeActivationState(isNodeActivated, 10);
        Test.LogStep(testName);

        Test.AddFT(shortName, initial);
        ProcessMessage(message);

        Test.ValidateFT(shortName, final);
    }

    void RunReplicaUpReplyTestWithNodeActivated(std::wstring const & testName, std::wstring const & shortName, std::wstring const & initial, std::wstring const & message, std::wstring const & final)
    {
        RunReplicaUpReplyTest(true, testName, shortName, initial, message, final);
    }

    void RunReplicaUpReplyTestWithNodeDeactivated(std::wstring const & testName, std::wstring const & shortName, std::wstring const & initial, std::wstring const & message, std::wstring const & final)
    {
        RunReplicaUpReplyTest(false, testName, shortName, initial, message, final);
    }
};

namespace StateMachine
{

namespace TestStateMachine_ReplicaUpReplySuite
{
struct Cases : TestStateMachine_ReplicaUpReply
{
    void ReplicaUp_SuccessEndToEnd();
    void ReplicaUp_SuccessOnFTUpdates();
    void ReplicaUp_MismatchReplicaInstanceIsNoOp();
    void ReplicaDropped_StaleStateIsNoOp();
    void ReplicaDropped_Success();
    void ReplicaDown_SuccessEndToEnd();
    void ReplicaDown_Volatile_Success();
    void ReplicaDown_Volatile_MismatchInstanceId_NoOp();
    void ReplicaDown_Volatile_DownReplyNotPending_NoOp();
    void ReplicaDown_Persisted_DownReplyPending_Success();
    void ReplicaDown_Persisted_DownReplyPending_PreReopen_Success();
    void ReplicaDown_Persisted_DownReplyPending_MismatchInstance();
    void ReplicaDown_Persisted_DownReplyPending_ReplicaIsUp();
    void ReplicaDown_Persisted_DownReplyPending_PreReopen_MismatchInstance();
    void ReplicaDown_Persisted_DownReplyPending_PreReopen_NotPending();
    void Tests_NodeActivated();
    void Tests_NodeDeactivated();
    void FTInNormalListButDownIsIgnored();
};

void Cases::ReplicaUp_SuccessEndToEnd()
{
    AddReplicaUpReplyPendingFT();

    ProcessMessage(L"false false {SP1 000/000/411 [N/N/P SB U 1:1]} | ");

    VerifyCleared();
}

void Cases::ReplicaUp_SuccessOnFTUpdates()
{
    AddReplicaUpReplyPendingFT();

    ProcessOnFT(L"SB 1:1").VerifyInMemoryCommit();

    VerifyCleared();
}

void Cases::ReplicaUp_MismatchReplicaInstanceIsNoOp()
{
    AddReplicaUpReplyPendingFT();

    ProcessOnFT(L"SB 1:2").VerifyNoOp();
}

void Cases::ReplicaDropped_StaleStateIsNoOp()
{
    AddReplicaDroppedReplyPendingFT();

    // Replica up was sent for 1:2 and then replica completed drop
    ProcessOnFT(L"SB 1:2").VerifyNoOp();

    VerifyReplicaDroppedPending();
}

void Cases::ReplicaDropped_Success()
{
    AddReplicaDroppedReplyPendingFT();

    ProcessOnFT(L"DD 1:2").VerifyInMemoryCommit();

    VerifyCleared();
}

void Cases::ReplicaDown_SuccessEndToEnd()
{
    AddClosedDownReplyPendingFT(Volatile);

    ProcessMessage(L"false false {SV1 000/000/411 [N/N/N DD D 1:1]} | ");

    VerifyCleared(Volatile);
}

void Cases::ReplicaDown_Volatile_Success()
{
    AddClosedDownReplyPendingFT(Volatile);

    ProcessOnFT(Volatile, L"DD 1:1 false").VerifyInMemoryCommit();

    VerifyCleared(Volatile);
}

void Cases::ReplicaDown_Volatile_MismatchInstanceId_NoOp()
{
    AddClosedDownReplyPendingFT(Volatile);

    ProcessOnFT(Volatile, L"DD 1:2 false").VerifyNoOp();
}

void Cases::ReplicaDown_Volatile_DownReplyNotPending_NoOp()
{
    AddFT(Volatile, L"C None 000/000/411 1:1 -");

    ProcessOnFT(Volatile, L"DD 1:1 false").VerifyNoOp();
}

void Cases::ReplicaDown_Persisted_DownReplyPending_Success()
{
    AddDownDownReplyPendingFT(Persisted);

    ProcessOnFT(Persisted, L"SB 1:1 false").VerifyInMemoryCommit();

    VerifyCleared(Persisted);
}

void Cases::ReplicaDown_Persisted_DownReplyPending_PreReopen_Success()
{
    AddReopeningDownReplyPendingFT(Persisted);

    ProcessOnFT(Persisted, L"SB 1:1 false").VerifyInMemoryCommit();

    VerifyCleared(Persisted);
}

void Cases::ReplicaDown_Persisted_DownReplyPending_MismatchInstance()
{
    AddDownDownReplyPendingFT(Persisted);

    ProcessOnFT(Persisted, L"SB 1:2 true").VerifyNoOp();
}

void Cases::ReplicaDown_Persisted_DownReplyPending_ReplicaIsUp()
{
    // Replica up for down replica
    AddDownDownReplyPendingFT(Persisted);

    ProcessOnFT(Persisted, L"SB 1:1 true").VerifyNoOp();

    Verify(Persisted, FMMessageStage::ReplicaDown);
}

void Cases::ReplicaDown_Persisted_DownReplyPending_PreReopen_MismatchInstance()
{
    AddReopeningDownReplyPendingFT(Persisted);

    ProcessOnFT(Persisted, L"SB 1:2").VerifyNoOp();
}

void Cases::ReplicaDown_Persisted_DownReplyPending_PreReopen_NotPending()
{
    AddReopeningDownReplyPendingFT(Persisted);

    ProcessOnFT(Persisted, L"SB 1:1 false");

    ProcessOnFT(Persisted, L"SB 1:1 false").VerifyNoOp();
}


void Cases::Tests_NodeActivated()
{
    // Closed FT when received as replica up reply should be marked as deleted if dropped on FM
    RunReplicaUpReplyTestWithNodeActivated(
        L"Closed FT when received as replica up reply should be marked as deleted if dropped on FM",
        L"SP1",
        L"C None 000/000/411 1:1 -",
        L"false false {SP1 000/000/411 [N/N/N DD D 1:1]} |",
        L"C None 000/000/411 1:1 LP");

    // ClosedFT when
    RunReplicaUpReplyTestWithNodeActivated(
        L"Closed FT when received as replica up reply (in Dropped list) should be marked as deleted ",
        L"SP1",
        L"C None 000/000/411 1:1 -",
        L"false false | {SP1 000/000/411 [N/N/N DD D 1:1]}",
        L"C None 000/000/411 1:1 LP");

    // FT Is Open and replica up reply is pending
    // Replica Up reply is coming for an earlier instance because of reopen expiry
    // Start delete as even if the earlier instance is deleted the current instance is also deleted
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case3",
        L"SP1",
        L"O None 000/000/411 1:2 CMK [N/N/P SB U N F 1:2]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:1]}",
        L"O None 000/000/411 1:2 CMHfL [N/N/P ID U N F 1:2]");

    // FT Is open and reply comes in with correct instance in dropped list
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case4",
        L"SP1",
        L"O None 000/000/411 1:2 CMK [N/N/P SB U N F 1:2]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:2]}",
        L"O None 000/000/411 1:2 CMHfL [N/N/P ID U N F 1:2]");

    // FT is open and reply comes in with correct instance in up list
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case5",
        L"SP1",
        L"O None 000/000/411 1:2 CMK [N/N/P SB U N F 1:2]",
        L"false false {SP1 000/000/411 [N/N/P SB U 1:2]} |",
        L"O None 000/000/411 1:2 CM [N/N/P SB U N F 1:2]");

    // FT has registration and reply comes in with correct instance dropped list
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case6",
        L"SP1",
        L"O None 000/000/411 1:2 SM [N/N/P SB U N F 1:2]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:2]}",
        L"O None 000/000/411 1:2 MLHf [N/N/P ID U N F 1:2]");

    // FT does not have registration and reply comes in with correct instance dropped list
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case7",
        L"SP1",
        L"O None 000/000/411 1:2 S [N/N/P SB U N F 1:2]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:2]}",
        L"C None 000/000/411 1:2 LP");

    // FT has registration and reply comes in with lower instance in dropped list
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case8",
        L"SP1",
        L"O None 000/000/411 1:2 SM [N/N/P SB U N F 1:2]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:1]}",
        L"O None 000/000/411 1:2 MHfL [N/N/P ID U N F 1:2]");

    // FT does not have registration and reply comes in with lower instance in dropped list
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case9",
        L"SP1",
        L"O None 000/000/411 1:2 S [N/N/P SB U N F 1:2]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:1]}",
        L"C None 000/000/411 1:2 PL");

    // ForceDelete and reply comes in with lower instance id should reset the ReplicaDown flag
    RunReplicaUpReplyTestWithNodeActivated(
        L"Case10",
        L"SP1",
        L"O None 000/000/411 1:2 1 ISM [N/N/P SB U N F 1:2]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:1]",
        L"O None 000/000/411 1:2 MLHf [N/N/P ID U N F 1:2]");
}

void Cases::Tests_NodeDeactivated()
{
    // Closed FT when received as replica up reply should be marked as deleted if dropped on FM
    RunReplicaUpReplyTestWithNodeDeactivated(
        L"Closed FT when received as replica up reply should be marked as deleted if dropped on FM",
        L"SP1",
        L"C None 000/000/411 1:1 -",
        L"false false {SP1 000/000/411 [N/N/N DD D 1:1]} |",
        L"C None 000/000/411 1:1 LP");

    // ClosedFT when
    RunReplicaUpReplyTestWithNodeDeactivated(
        L"Closed FT when received as replica up reply (in Dropped list) should be marked as deleted ",
        L"SP1",
        L"C None 000/000/411 1:1 -",
        L"false false | {SP1 000/000/411 [N/N/N DD D 1:1]}",
        L"C None 000/000/411 1:1 LP");

    // FT Is open and reply comes in with correct instance in dropped list
    // It should be ignored
    RunReplicaUpReplyTestWithNodeDeactivated(
        L"Case4",
        L"SP1",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]",
        L"false false | {SP1 000/000/411 [N/N/P DD D 1:1]}",
        L"O None 000/000/411 1:1 L [N/N/P ID D N F 1:1]");

    // FT is open and reply comes in with correct instance in up list
    // This case should not happen as the FM should send it in the dropped list if
    // it wants the RA to delete it as the RA still has the replica
    RunReplicaUpReplyTestWithNodeDeactivated(
        L"Case5",
        L"SP1",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]",
        L"false false {SP1 000/000/411 [N/N/P DD D 1:1]} |",
        L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
}

void Cases::FTInNormalListButDownIsIgnored()
{
    // ReplicaUp was sent for last replica up and the replica was SB D 1:1 (because reopen success wait interval expired)
    // ReplicaUpRpely from FM acknowledges this
    // Replica got reopened in the meantime so the replica up for this instance is still pending
    Test.AddFT(L"SP1", L"O None 000/000/411 1:2 CMK [N/N/P SB U N F 1:2]");
    Test.ProcessFMMessageAndDrain<MessageType::ReplicaUpReply>(L"false false {SP1 000/000/411 [N/N/P SB D 1:1]} |");
    Verify::AreEqual(FMMessageStage::ReplicaUp, Test.GetFT(L"SP1").FMMessageStage, L"ReplicaUp should be pending");
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ReplicaUpReplySuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaUp_SuccessEndToEnd"_test = [] { Cases().ReplicaUp_SuccessEndToEnd(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaUp_SuccessOnFTUpdates"_test = [] { Cases().ReplicaUp_SuccessOnFTUpdates(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaUp_MismatchReplicaInstanceIsNoOp"_test = [] { Cases().ReplicaUp_MismatchReplicaInstanceIsNoOp(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDropped_StaleStateIsNoOp"_test = [] { Cases().ReplicaDropped_StaleStateIsNoOp(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDropped_Success"_test = [] { Cases().ReplicaDropped_Success(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_SuccessEndToEnd"_test = [] { Cases().ReplicaDown_SuccessEndToEnd(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Volatile_Success"_test = [] { Cases().ReplicaDown_Volatile_Success(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Volatile_MismatchInstanceId_NoOp"_test = [] { Cases().ReplicaDown_Volatile_MismatchInstanceId_NoOp(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Volatile_DownReplyNotPending_NoOp"_test = [] { Cases().ReplicaDown_Volatile_DownReplyNotPending_NoOp(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Persisted_DownReplyPending_Success"_test = [] { Cases().ReplicaDown_Persisted_DownReplyPending_Success(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Persisted_DownReplyPending_PreReopen_Success"_test = [] { Cases().ReplicaDown_Persisted_DownReplyPending_PreReopen_Success(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Persisted_DownReplyPending_MismatchInstance"_test = [] { Cases().ReplicaDown_Persisted_DownReplyPending_MismatchInstance(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Persisted_DownReplyPending_ReplicaIsUp"_test = [] { Cases().ReplicaDown_Persisted_DownReplyPending_ReplicaIsUp(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Persisted_DownReplyPending_PreReopen_MismatchInstance"_test = [] { Cases().ReplicaDown_Persisted_DownReplyPending_PreReopen_MismatchInstance(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/ReplicaDown_Persisted_DownReplyPending_PreReopen_NotPending"_test = [] { Cases().ReplicaDown_Persisted_DownReplyPending_PreReopen_NotPending(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/Tests_NodeActivated"_test = [] { Cases().Tests_NodeActivated(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/Tests_NodeDeactivated"_test = [] { Cases().Tests_NodeDeactivated(); };
    "StateMachine/TestStateMachine_ReplicaUpReplySuite/FTInNormalListButDownIsIgnored"_test = [] { Cases().FTInNormalListButDownIsIgnored(); };
};
}


}
