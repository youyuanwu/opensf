// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include "Common/AsyncOperation.h"
#include "Common/FormatHandler.h"
#include "Common/ConfigEntry.h"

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
}

class TestMultipleReplicaCloseAsyncOperation : public StateMachineTestBase
{
protected:
    ~TestMultipleReplicaCloseAsyncOperation()
    {
        if (operation_ != nullptr)
        {
            VerifyState(true);
        }
    }

    void SetupAndStart(
        std::initializer_list<std::wstring> const & ftsToClose)
    {
        SetupAndStart(ftsToClose, true, [](MultipleReplicaCloseAsyncOperation::Parameters) {});
    }

    void SetupAndStart(
        std::initializer_list<std::wstring> const & ftsToClose,
        bool shouldDrain,
        std::function<void (MultipleReplicaCloseAsyncOperation::Parameters&)> modifier)
    {
        TestLog::WriteInfo(L"SetupAndStart");

        // SetupAndStart the parameters
        MultipleReplicaCloseAsyncOperation::Parameters parameters;
        parameters.Clock = Test.UTContext.RA.ClockSPtr;
        parameters.RA = &Test.UTContext.RA;
        parameters.ActivityId = L"a";
        parameters.FTsToClose = Test.GetFailoverUnitEntries(ftsToClose);
        parameters.CloseMode = ReplicaCloseMode::Close;
        parameters.MaxWaitBeforeTerminationEntry = nullptr;
        parameters.MonitoringIntervalEntry = &Test.UTContext.Config.BuildReplicaTimeLimitEntry;
        parameters.Callback = [](std::wstring const &, EntityEntryBaseList const & , ReconfigurationAgent &) { };

        if (modifier != nullptr)
        {
            modifier(parameters);
        }

        auto op = AsyncOperation::CreateAndStart<MultipleReplicaCloseAsyncOperation>(
            std::move(parameters),
            [](Common::AsyncOperationSPtr const &) {},
            Test.RA.Root.CreateAsyncOperationRoot());

        operation_ = std::dynamic_pointer_cast<MultipleReplicaCloseAsyncOperation>(op);

        if (shouldDrain)
        {
            Drain();
        }
    }

    void AddOpenFT(std::wstring const & shortName)
    {
        Test.AddFT(shortName, L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    }

    void AddDownFT(std::wstring const & shortName)
    {
        Test.AddFT(shortName, L"O None 000/000/411 1:1 - [N/N/P SB D N F 1:1]");
    }

    void AppHostDown(std::wstring const & shortName)
    {
        Test.ProcessAppHostClosedAndDrain(shortName);
    }

    void VerifyState(bool isCompleted)
    {
        Verify::AreEqual(isCompleted, operation_->get_IsCompleted(), L"IsCompleted");
        Verify::AreEqual(ErrorCodeValue::Success, operation_->get_Error().ReadValue(), L"Error");
    }

    void FireTimer()
    {
        auto op = operation_->CloseCompletionCheckAsyncOperation;
        Verify::IsTrue(op != nullptr, L"Close completion check not started");
        op->Test_StartCompletionCheck(op);

        Drain();
    }

    void Cancel()
    {
        operation_->Cancel();
    }

private:
    MultipleReplicaCloseAsyncOperationSPtr operation_;
};

namespace StateMachine
{

namespace TestMultipleReplicaCloseAsyncOperationSuite
{
struct Cases : TestMultipleReplicaCloseAsyncOperation
{
    void OperationIsCompletedIfNoFTs();
    void CancelTestwithNoft();
    void OperationIsCompletedIfAllFTsAreAlreadyDown();
    void CancelAfterCompletion();
    void OperationOnlyConsidersFTList();
    void OperationClosesReplicasAndWaitsForThemToClose();
    void CancelBeforeCloseJobItemExecute();
    void CancelWhileCloseCompletionCheckIsRunningCancelsAfterCloseCompletionCheckIsDone();
};

void Cases::OperationIsCompletedIfNoFTs()
{
    SetupAndStart({});

    VerifyState(true);
}

void Cases::CancelTestwithNoft()
{
    SetupAndStart({});

    Cancel();

    VerifyState(true);
}

void Cases::OperationIsCompletedIfAllFTsAreAlreadyDown()
{
    AddDownFT(FT1);

    AddDownFT(FT2);

    SetupAndStart({FT1, FT2});

    VerifyState(true);
}

void Cases::CancelAfterCompletion()
{
    AddDownFT(FT1);

    AddDownFT(FT2);

    SetupAndStart({ FT1, FT2 });

    Cancel();

    VerifyState(true);
}

void Cases::OperationOnlyConsidersFTList()
{
    AddDownFT(FT1);

    AddOpenFT(FT2);

    SetupAndStart({ FT1 });

    VerifyState(true);
}

void Cases::OperationClosesReplicasAndWaitsForThemToClose()
{
    AddOpenFT(FT1);

    SetupAndStart({ FT1 });

    Verify::AreEqual(ReplicaCloseMode::Close, Test.GetFT(FT1).CloseMode, L"CloseMode");

    VerifyState(false);

    AppHostDown(FT1);

    FireTimer();

    VerifyState(true);
}

void Cases::CancelBeforeCloseJobItemExecute()
{
    AddOpenFT(FT1);

    SetupAndStart({ FT1 }, false, nullptr);

    Cancel();

    VerifyState(false);

    Drain();

    VerifyState(true);
}

void Cases::CancelWhileCloseCompletionCheckIsRunningCancelsAfterCloseCompletionCheckIsDone()
{
    AddOpenFT(FT1);

    SetupAndStart({ FT1 });

    Cancel();

    VerifyState(true);
}

static const boost::ut::suite<"StateMachine/TestMultipleReplicaCloseAsyncOperationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/OperationIsCompletedIfNoFTs"_test = [] { Cases().OperationIsCompletedIfNoFTs(); };
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/CancelTestwithNoft"_test = [] { Cases().CancelTestwithNoft(); };
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/OperationIsCompletedIfAllFTsAreAlreadyDown"_test = [] { Cases().OperationIsCompletedIfAllFTsAreAlreadyDown(); };
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/CancelAfterCompletion"_test = [] { Cases().CancelAfterCompletion(); };
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/OperationOnlyConsidersFTList"_test = [] { Cases().OperationOnlyConsidersFTList(); };
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/OperationClosesReplicasAndWaitsForThemToClose"_test = [] { Cases().OperationClosesReplicasAndWaitsForThemToClose(); };
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/CancelBeforeCloseJobItemExecute"_test = [] { Cases().CancelBeforeCloseJobItemExecute(); };
    "StateMachine/TestMultipleReplicaCloseAsyncOperationSuite/CancelWhileCloseCompletionCheckIsRunningCancelsAfterCloseCompletionCheckIsDone"_test = [] { Cases().CancelWhileCloseCompletionCheckIsRunningCancelsAfterCloseCompletionCheckIsDone(); };
};
}

}
