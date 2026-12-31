// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include "Common/AsyncOperation.h"
#include "Common/FormatHandler.h"
#include "Common/ConfigEntry.h"
#include "Common/Stopwatch.h"
#include "ReplicaCloseModeName.h"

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
    std::wstring const FT1 = L"SP1";
    std::wstring const FT2 = L"SP2";
    std::wstring const FT3 = L"SV1";
    ReplicaCloseMode const DefaultCloseMode(ReplicaCloseModeName::Close);
}

namespace CompletionState
{
    enum Enum
    {
        None = 0x00,
        Complete = 0x01,
        TimerArmed = 0x02,

        CompleteAndTimerNotArmed = 0x01,
        IncompleteAndTimerNotArmed = 0x00,
        IncompleteAndTimerArmed = 0x02
    };

    CompletionState::Enum operator|(CompletionState::Enum left, CompletionState::Enum right)
    {
        return static_cast<CompletionState::Enum>(static_cast<int>(left) | static_cast<int>(right));
    }
}

class TestMultipleReplicaCloseCompletionCheckAsyncOperation : public StateMachineTestBase
{
protected:
    ~TestMultipleReplicaCloseCompletionCheckAsyncOperation()
    {
        if (operation_ != nullptr)
        {
            bool hasTimer = operation_->Test_Timer.get() != nullptr;
            Verify::IsTrue(!hasTimer, L"Cannot have a timer -> not cleaned up");

            Verify::IsTrue(operation_->get_IsCompleted(), L"Op must have completed");
            Verify::IsTrue(operation_->Test_IsInternalCompleted, L"Internal complete should be true");
        }
    }

    void VerifyCompletion(CompletionState::Enum expected)
    {
        bool isCompleted = (expected & CompletionState::Complete) != 0;
        bool isTimerArmed = (expected & CompletionState::TimerArmed) != 0;
        Verify::AreEqual(isCompleted, operation_->get_IsCompleted(), L"IsCompleted");

        bool isTimerNull = operation_->Test_Timer == nullptr;
        Verify::AreEqual(isTimerArmed, !isTimerNull, L"Timer Null");

        Verify::AreEqual(ErrorCodeValue::Success, operation_->get_Error().ReadValue(), L"Error");
    }

    void VerifyCallback(int countExpected, std::initializer_list<std::wstring> const& shortNames)
    {
        Verify::AreEqual(countExpected, callbackCount_, L"Callback count");

        auto expected = ConvertShortNamesToPartitionIds(shortNames);
        Verify::VectorStrictAsString(expected, callback_);
    }

    void VerifyTerminateCalls(std::initializer_list<std::wstring> const & shortNames)
    {
        if (shortNames.size() == 0)
        {
            Test.ValidateNoTerminateCalls();
        }
        else
        {
            Test.ValidateTerminateCall(shortNames);
        }
    }

    void SetupAndStart(TimeSpan terminateTimeout, std::initializer_list<std::wstring> const & ftNamesToClose)
    {
        SetupAndStart(terminateTimeout, ftNamesToClose, nullptr);
    }

    void SetupAndStart(TimeSpan terminateDuration, std::initializer_list<std::wstring> const & ftNamesToClose, std::function<void (MultipleReplicaCloseCompletionCheckAsyncOperation::Parameters&)> modifier)
    {
        TestLog::WriteInfo(L"SetupAndStart");        
        startTime_ = Test.UTContext.Clock.SetManualMode();
        callbackCount_ = 0;
        callback_.clear();

        Test.UTContext.Config.AdminStateTraceInterval = terminateDuration;

        // SetupAndStart the parameters
        MultipleReplicaCloseCompletionCheckAsyncOperation::Parameters parameters;
        parameters.Clock = Test.UTContext.RA.ClockSPtr;
        parameters.MaxWaitBeforeTerminationEntry = terminateDuration == TimeSpan::MaxValue ? nullptr : &Test.UTContext.Config.AdminStateTraceIntervalEntry;
        parameters.ActivityId = L"a";
        parameters.CloseMode = DefaultCloseMode;
        parameters.FTsToClose = ConvertShortNamesToPartitionIds(ftNamesToClose);
        parameters.MonitoringIntervalEntry = &Test.UTContext.Config.BuildReplicaTimeLimitEntry;
        parameters.Callback = [this](std::wstring const & activityId, EntityEntryBaseList const & v, ReconfigurationAgent &)
        {
            Verify::AreEqual(L"a", activityId, L"ActivityId");
            callbackCount_++;
            callback_ = v;
        };
        parameters.RA = &Test.UTContext.RA;

        if (modifier != nullptr)
        {
            modifier(parameters);
        }

        auto op = AsyncOperation::CreateAndStart<MultipleReplicaCloseCompletionCheckAsyncOperation>(
            std::move(parameters),
            [](Common::AsyncOperationSPtr const &) {},
            Test.RA.Root.CreateAsyncOperationRoot());

        operation_ = std::dynamic_pointer_cast<MultipleReplicaCloseCompletionCheckAsyncOperation>(op);
    }

    StopwatchTime GetTimeAfterStart(int seconds) const
    {
        return startTime_ + TimeSpan::FromSeconds(seconds);
    }

    void AddNullFT(std::wstring const & shortName)
    {
        Test.AddInsertedFT(shortName);
    }

    void AddClosingFT(std::wstring const & shortName)
    {
        Test.AddFT(shortName, L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");
    }

    void AddClosedFT(std::wstring const & shortName)
    {
        Test.AddFT(shortName, L"C None 000/000/411 1:1 -");
    }

    void AddDownFT(std::wstring const & shortName)
    {
        Test.AddFT(shortName, L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
    }
    
    void CloseFT(std::wstring const & shortName)
    {
        Test.ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(shortName, L"000/411 [N/N RD U 1:1] Success -");
    }

    void CloseAndDrain(std::initializer_list<std::wstring> const & shortNames)
    {
        for (auto const & it : shortNames)
        {
            CloseFT(it);
        }

        Test.ResetAll();
    }

    void Cancel()
    {
        TestLog::WriteInfo(L"Cancel");
        operation_->Cancel();
    }

    void CancelAndDrain()
    {
        Cancel();
        DrainJobQueues();
    }

    void MultipleCancel()
    {
        Cancel();
        Cancel();
    }

    void DrainJobQueues()
    {
        Test.DrainJobQueues();
        Test.ResetAll();
    }

    void FireTimer(int seconds)
    {
        Test.UTContext.Clock.AdvanceTimeBySeconds(seconds);

        operation_->Test_StartCompletionCheck(operation_);
    }

    void FireTimerAndDrain(int seconds)
    {
        FireTimer(seconds);

        DrainJobQueues();
    }

    EntityEntryBaseList ConvertShortNamesToPartitionIds(std::initializer_list<std::wstring> const & shortNames)
    {
        return Test.GetFailoverUnitEntries(shortNames);
    }

    MultipleReplicaCloseCompletionCheckAsyncOperationSPtr operation_;
    StopwatchTime startTime_;

    EntityEntryBaseList callback_;
    int callbackCount_;
};

namespace StateMachine
{

namespace TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite
{
struct Cases : TestMultipleReplicaCloseCompletionCheckAsyncOperation
{
    void Start_NoReplicasToClose_IsNoOp();
    void Start_AlreadyClosedReplicas_IsNoOp();
    void Start_NotClosedReplicas_DoesNotComplete_BeforeSchedule();
    void Start_NotClosedReplicas_DoesNotComplete_AfterSchedule();
    void Callback_NotCalled_BeforeSchedule();
    void Callback_NotCalled_IfCancelledAfterSchedule();
    void Callback_NotCalled_IfCompleted();
    void Callback_Called_IfStillPending();
    void Callback_Called_IfStillPendingMultipleTimes();
    void ReplicaCompletionReducesNumberOfJobItems();
    void Timer_IfReplicasClose_Completes();
    void Timer_IfReplicasNotClose_Completes();
    void Cancel_AfterNoOpComplete_IsNoOp();
    void MultipleCancel_AfterNoOpComplete_IsNoOp();
    void Cancel_DuringScheduledCloseCheck_Completes();
    void Cancel_WaitingForCheck_Completes();
    void Callback_AfterCancel_DoesNotArmTimer();
    void Terminate_BeforeInterval_DoesNotTerminate();
    void Terminate_AfterInterval_IssuesTerminateCall();
    void Terminate_AfterInterval_SkipsFTWithoutSTR();
    void Terminate_AfterInterval_DoesNotTerminateTwice();
    void Terminate_AfterInterval_OnlyCalledForOpenFT();
    void Terminate_AfterInterval_OnlyCalledOncePerServicePackage();
    void NullFTIsConsideredClosed();
};

void Cases::Start_NoReplicasToClose_IsNoOp()
{
    SetupAndStart(TimeSpan::MaxValue, {});

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

void Cases::Start_AlreadyClosedReplicas_IsNoOp()
{
    AddClosedFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    DrainJobQueues();

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

void Cases::Start_NotClosedReplicas_DoesNotComplete_BeforeSchedule()
{
    AddClosingFT({ FT1 });

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    VerifyCompletion(CompletionState::IncompleteAndTimerNotArmed);

    CancelAndDrain();
}

void Cases::Start_NotClosedReplicas_DoesNotComplete_AfterSchedule()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    DrainJobQueues();

    VerifyCompletion(CompletionState::IncompleteAndTimerArmed);

    Cancel();
}

void Cases::Callback_NotCalled_BeforeSchedule()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    VerifyCallback(0, {});

    CancelAndDrain();
}

void Cases::Callback_NotCalled_IfCancelledAfterSchedule()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    Cancel();

    VerifyCallback(0, {});

    DrainJobQueues();
}

void Cases::Callback_NotCalled_IfCompleted()
{
    AddClosedFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    DrainJobQueues();

    VerifyCallback(0, {});
}

void Cases::Callback_Called_IfStillPending()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    DrainJobQueues();

    VerifyCallback(1, {FT1});

    Cancel();
}

void Cases::Callback_Called_IfStillPendingMultipleTimes()
{
    AddClosingFT(FT1);
    AddClosingFT(FT2);

    SetupAndStart(TimeSpan::MaxValue, { FT1, FT2 });
    DrainJobQueues();

    CloseFT(FT1);

    FireTimerAndDrain(2);

    VerifyCallback(2, { FT2 });

    Cancel();
}

void Cases::ReplicaCompletionReducesNumberOfJobItems()
{
    AddClosingFT(FT1);
    AddClosedFT(FT2);

    SetupAndStart(TimeSpan::MaxValue, { FT1, FT2 });
    DrainJobQueues();

    auto & threadpool = Test.UTContext.ThreadpoolStubObj;
    int current = threadpool.FTQueue.TotalEnqueuedCount;

    FireTimer(2);

    // At this point only FT2 should be enqueued
    Verify::AreEqual(current + 1, threadpool.FTQueue.TotalEnqueuedCount, L"One work item should be enqueued");
    CancelAndDrain();
}

void Cases::Timer_IfReplicasClose_Completes()
{
    AddClosingFT(FT1);
    AddClosingFT(FT2);

    SetupAndStart(TimeSpan::MaxValue, { FT1, FT2 });

    DrainJobQueues();

    CloseAndDrain({ FT1, FT2 });

    FireTimerAndDrain(4);

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

void Cases::Timer_IfReplicasNotClose_Completes()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    DrainJobQueues();

    FireTimerAndDrain(4);

    VerifyCompletion(CompletionState::IncompleteAndTimerArmed);

    Cancel();
}

void Cases::Cancel_AfterNoOpComplete_IsNoOp()
{
    SetupAndStart(TimeSpan::MaxValue, {});

    Cancel();

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

void Cases::MultipleCancel_AfterNoOpComplete_IsNoOp()
{
    SetupAndStart(TimeSpan::MaxValue, {});

    MultipleCancel();

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

void Cases::Cancel_DuringScheduledCloseCheck_Completes()
{
    AddClosedFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    Cancel();

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);

    DrainJobQueues();
}

void Cases::Cancel_WaitingForCheck_Completes()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    DrainJobQueues();

    Cancel();

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

void Cases::Callback_AfterCancel_DoesNotArmTimer()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::MaxValue, { FT1 });

    Cancel();

    DrainJobQueues();

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

void Cases::Terminate_BeforeInterval_DoesNotTerminate()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::FromSeconds(2), { FT1 });

    FireTimerAndDrain(1);

    VerifyTerminateCalls({});

    Cancel();
}

void Cases::Terminate_AfterInterval_IssuesTerminateCall()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::FromSeconds(2), { FT1 });

    FireTimerAndDrain(3);

    VerifyTerminateCalls({FT1});

    Cancel();
}

void Cases::Terminate_AfterInterval_SkipsFTWithoutSTR()
{
    AddDownFT(FT1);

    SetupAndStart(TimeSpan::FromSeconds(2), { FT1 }, [](MultipleReplicaCloseCompletionCheckAsyncOperation::Parameters & parameters) { parameters.CloseMode = ReplicaCloseMode::Close; });

    FireTimerAndDrain(3);

    VerifyTerminateCalls({});

    Cancel();
}

void Cases::Terminate_AfterInterval_DoesNotTerminateTwice()
{
    AddClosingFT(FT1);

    SetupAndStart(TimeSpan::FromSeconds(2), { FT1 });

    FireTimerAndDrain(3);

    Test.UTContext.Hosting.Reset();

    FireTimerAndDrain(3);

    VerifyTerminateCalls({});

    Cancel();
}

void Cases::Terminate_AfterInterval_OnlyCalledForOpenFT()
{
    AddClosingFT(FT1);
    AddClosedFT(FT2);

    SetupAndStart(TimeSpan::FromSeconds(2), { FT1, FT2 });

    FireTimerAndDrain(3);

    VerifyTerminateCalls({FT1});

    Cancel();
}

void Cases::Terminate_AfterInterval_OnlyCalledOncePerServicePackage()
{
    // FT1 and FT3 are in the same package
    AddClosingFT(FT1);
    AddClosingFT(FT3);

    SetupAndStart(TimeSpan::FromSeconds(2), { FT1, FT3 });

    FireTimerAndDrain(3);

    VerifyTerminateCalls({ FT1 });

    Cancel();
}

void Cases::NullFTIsConsideredClosed()
{
    AddNullFT(FT1);

    SetupAndStart(
        TimeSpan::MaxValue, 
        { FT1 },
        [](MultipleReplicaCloseCompletionCheckAsyncOperation::Parameters & parameters) { parameters.CloseMode = ReplicaCloseMode::Drop; });

    FireTimerAndDrain(6);

    VerifyCompletion(CompletionState::CompleteAndTimerNotArmed);
}

static const boost::ut::suite<"StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Start_NoReplicasToClose_IsNoOp"_test = [] { Cases().Start_NoReplicasToClose_IsNoOp(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Start_AlreadyClosedReplicas_IsNoOp"_test = [] { Cases().Start_AlreadyClosedReplicas_IsNoOp(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Start_NotClosedReplicas_DoesNotComplete_BeforeSchedule"_test = [] { Cases().Start_NotClosedReplicas_DoesNotComplete_BeforeSchedule(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Start_NotClosedReplicas_DoesNotComplete_AfterSchedule"_test = [] { Cases().Start_NotClosedReplicas_DoesNotComplete_AfterSchedule(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Callback_NotCalled_BeforeSchedule"_test = [] { Cases().Callback_NotCalled_BeforeSchedule(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Callback_NotCalled_IfCancelledAfterSchedule"_test = [] { Cases().Callback_NotCalled_IfCancelledAfterSchedule(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Callback_NotCalled_IfCompleted"_test = [] { Cases().Callback_NotCalled_IfCompleted(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Callback_Called_IfStillPending"_test = [] { Cases().Callback_Called_IfStillPending(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Callback_Called_IfStillPendingMultipleTimes"_test = [] { Cases().Callback_Called_IfStillPendingMultipleTimes(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/ReplicaCompletionReducesNumberOfJobItems"_test = [] { Cases().ReplicaCompletionReducesNumberOfJobItems(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Timer_IfReplicasClose_Completes"_test = [] { Cases().Timer_IfReplicasClose_Completes(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Timer_IfReplicasNotClose_Completes"_test = [] { Cases().Timer_IfReplicasNotClose_Completes(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Cancel_AfterNoOpComplete_IsNoOp"_test = [] { Cases().Cancel_AfterNoOpComplete_IsNoOp(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/MultipleCancel_AfterNoOpComplete_IsNoOp"_test = [] { Cases().MultipleCancel_AfterNoOpComplete_IsNoOp(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Cancel_DuringScheduledCloseCheck_Completes"_test = [] { Cases().Cancel_DuringScheduledCloseCheck_Completes(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Cancel_WaitingForCheck_Completes"_test = [] { Cases().Cancel_WaitingForCheck_Completes(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Callback_AfterCancel_DoesNotArmTimer"_test = [] { Cases().Callback_AfterCancel_DoesNotArmTimer(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Terminate_BeforeInterval_DoesNotTerminate"_test = [] { Cases().Terminate_BeforeInterval_DoesNotTerminate(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Terminate_AfterInterval_IssuesTerminateCall"_test = [] { Cases().Terminate_AfterInterval_IssuesTerminateCall(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Terminate_AfterInterval_SkipsFTWithoutSTR"_test = [] { Cases().Terminate_AfterInterval_SkipsFTWithoutSTR(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Terminate_AfterInterval_DoesNotTerminateTwice"_test = [] { Cases().Terminate_AfterInterval_DoesNotTerminateTwice(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Terminate_AfterInterval_OnlyCalledForOpenFT"_test = [] { Cases().Terminate_AfterInterval_OnlyCalledForOpenFT(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/Terminate_AfterInterval_OnlyCalledOncePerServicePackage"_test = [] { Cases().Terminate_AfterInterval_OnlyCalledOncePerServicePackage(); };
    "StateMachine/TestMultipleReplicaCloseCompletionCheckAsyncOperationSuite/NullFTIsConsideredClosed"_test = [] { Cases().NullFTIsConsideredClosed(); };
};
}

}
