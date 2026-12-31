// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ErrorCode.h"
#include "OperationManagerTypes.h"

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.ra.testing;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

using namespace ApiMonitoring;

namespace
{
    CompatibleOperationTable CreateTable()
    {
        CompatibleOperationTableBuilder builder(false);

        builder.MarkTrue(ApiName::Open, ApiName::Close);

        return builder.CreateTable();
    }

    const CompatibleOperationTable DefaultOpTable = CreateTable();
    const ErrorCode DefaultError(ErrorCodeValue::AbandonedFileWriteLockFound);

    ApiCallDescriptionSPtr CreateDescription(ApiName::Enum name)
    {
        /*Common::Guid const & partitionId,
            Federation::NodeInstance const & nodeId,
            int64 replicaId,
            int64 replicaInstanceId,
            ApiNameDescription apiName,
            Common::StopwatchTime startTime) :*/

        ApiNameDescription nameDescription(InterfaceName::IReplicator, name, L"");

        MonitoringData data(Guid::NewGuid(), 1, 1, nameDescription, StopwatchTime::Zero);

        MonitoringParameters parameters;
        
        return std::make_shared<ApiCallDescription>(data, parameters);
    }
}

class MyOperationManager : public OperationManager
{
public:
    MyOperationManager() : OperationManager(DefaultOpTable) {}
};

class DummyAsyncOperation : public AsyncOperation
{
    DENY_COPY(DummyAsyncOperation);

public:
    DummyAsyncOperation(AsyncCallback const & cb, AsyncOperationSPtr const & parent) :
        AsyncOperation(cb, parent)
    {
    }

protected:
    virtual void OnStart(AsyncOperationSPtr const &) override
    {
    }
};

class OperationManagerBaseTest : public TestBase
{

protected:
    ~OperationManagerBaseTest()
    {
        TryCompleteAsyncOp();
    }

    bool InvokeTryStart(ApiName::Enum name)
    {
        lastApiCallDescription_ = CreateDescription(name);
        return opMgr_.TryStartOperation(lastApiCallDescription_);
    }

    ApiCallDescriptionSPtr Finish(ApiName::Enum operation)
    {
        auto rv = opMgr_.FinishOperation(operation, DefaultError);
        Verify::IsTrue(!opMgr_.IsOperationRunning(operation), L"IsRunning");
        return rv;
    }

    void TryCompleteAsyncOp()
    {
        if (lastAsyncOp_ != nullptr && !lastAsyncOp_->IsCompleted)
        {
            lastAsyncOp_->TryComplete(lastAsyncOp_);
        }
    }

    bool InvokeTryContinue(ApiName::Enum operation)
    {
        TryCompleteAsyncOp();

        auto op = AsyncOperation::CreateAndStart<DummyAsyncOperation>([](AsyncOperationSPtr const &) {}, AsyncOperationSPtr());
        lastAsyncOp_ = std::dynamic_pointer_cast<DummyAsyncOperation>(op);

        return opMgr_.TryContinueOperation(operation, lastAsyncOp_);
    }

    bool InvokeTryStartMultiOperation(ApiName::Enum name)
    {
        lastApiCallDescription_ = CreateDescription(name);
        auto rv = opMgr_.TryStartMultiInstanceOperation(lastApiCallDescription_, storage_);
        return rv;
    }

    bool InvokeTryContinueMultiOperation(ApiName::Enum operation)
    {
        TryCompleteAsyncOp();

        auto op = AsyncOperation::CreateAndStart<DummyAsyncOperation>([](AsyncOperationSPtr const &) {}, AsyncOperationSPtr());
        lastAsyncOp_ = std::dynamic_pointer_cast<DummyAsyncOperation>(op);

        return opMgr_.TryContinueMultiInstanceOperation(operation, storage_, lastAsyncOp_);
    }

    ApiCallDescriptionSPtr FinishMulti(ApiName::Enum operation)
    {
        auto rv = opMgr_.FinishMultiInstanceOperation(operation, storage_, DefaultError);
        Verify::IsTrue(!opMgr_.IsOperationRunning(operation), L"IsRunning");
        return rv;
    }

    void StartAndVerify(ApiName::Enum name, bool expected)
    {
        bool check = opMgr_.CheckIfOperationCanBeStarted(name);
        auto rv = InvokeTryStart(name);
        Verify::AreEqual(expected, rv, wformatString("StartAndVerify {0}", name));
        Verify::AreEqual(check, rv, wformatString("Check did not match start {0}", name));
        Verify::AreEqual(opMgr_.IsOperationRunning(name), rv, L"IsRunning");
    }

    void StartMultiOperationAndVerify(ApiName::Enum name, bool expected)
    {
        bool rv = InvokeTryStartMultiOperation(name);
        Verify::AreEqual(expected, rv, L"TryStart");
    }

    void ContinueAndVerify(ApiName::Enum name, bool expected)
    {
        InvokeTryStart(name);

        auto rv = InvokeTryContinue(ApiName::Open);
        Verify::AreEqual(expected, rv, L"Try Continue");
    }

    void VerifyCancellationState(bool expected)
    {
        Verify::IsTrue(lastAsyncOp_ != nullptr, L"async op");

        if (lastAsyncOp_ != nullptr)
        {
            Verify::AreEqual(expected, lastAsyncOp_->IsCancelRequested, L"Was cancel called");
        }
    }

    void CancelOperations()
    {
        opMgr_.CancelOperations();
    }

    void Abort()
    {
        opMgr_.CloseForBusiness(true);
    }

    void Close()
    {
        opMgr_.CloseForBusiness(false);
    }

    void Open()
    {
        opMgr_.OpenForBusiness();
    }

    void MarkForCancel(ApiName::Enum operation)
    {
        opMgr_.CancelOrMarkOperationForCancel(operation);
    }

    void RemoveForCancel(ApiName::Enum operation)
    {
        opMgr_.RemoveOperationForCancel(operation);
    }

    ExecutingOperation storage_;
    std::shared_ptr<DummyAsyncOperation> lastAsyncOp_;
    ApiCallDescriptionSPtr lastApiCallDescription_;
    MyOperationManager opMgr_;
};

namespace Unit
{

namespace OperationManagerBaseTestSuite
{
struct Cases : OperationManagerBaseTest
{
    void Open_AllowsForOperationToBeStarted();
    void Open_DoesNotStartIncompatibleOperations();
    void Open_StartsIncompatibleOperations();
    void Abort_NoOperationsAreStarted();
    void Close_CloseCanStillBeRun();
    void Close_OtherCannotBeStarted();
    void Reopen_OperationCanBeStarted();
    void FinishOperation_ReturnsMonitoredOperation();
    void FinishOperation_AssertsIfOpNotFound();
    void Continue_ReturnsTrueIfNotClosed();
    void Continue_ReturnsFalseIfNotClosed();
    void Continue_ReturnsFalseIfAborted();
    void Cancel_StopsAllExecutingOperations();
    void Cancel_DoesNotCancelAllowedOperations();
    void Mark_DisallowedOpIsNotRun();
    void Mark_CancelsRunningDisallowedOp();
    void Remove_AllowsOpToRunAgain();
    void Multi_TryStartReturnsTrue();
    void Multi_ClosedTryStartReturnsFalse();
    void Multi_AbortedTryStartReturnsFalse();
    void Multi_CompatibleIsChecked();
    void Multi_FinishReturnsCorrectValue();
    void Multi_ContinueStoresTheAsyncOp();
};

void Cases::Open_AllowsForOperationToBeStarted()
{
    StartAndVerify(ApiName::Open, true);
}

void Cases::Open_DoesNotStartIncompatibleOperations()
{
    InvokeTryStart(ApiName::Open);

    StartAndVerify(ApiName::ChangeRole, false);
}

void Cases::Open_StartsIncompatibleOperations()
{
    InvokeTryStart(ApiName::Open);

    StartAndVerify(ApiName::Close, true);
}

void Cases::Abort_NoOperationsAreStarted()
{
    Abort();

    StartAndVerify(ApiName::Close, false);
}

void Cases::Close_CloseCanStillBeRun()
{
    Close();

    StartAndVerify(ApiName::Close, true);
}

void Cases::Close_OtherCannotBeStarted()
{
    Close();

    StartAndVerify(ApiName::Open, false);
}

void Cases::Reopen_OperationCanBeStarted()
{
    Close();

    Open();

    StartAndVerify(ApiName::Open, true);
}

void Cases::FinishOperation_ReturnsMonitoredOperation()
{
    InvokeTryStart(ApiName::Open);

    auto expected = lastApiCallDescription_;

    auto actual = Finish(ApiName::Open);

    Verify::IsTrue(expected == actual, L"Api call description");
}

void Cases::FinishOperation_AssertsIfOpNotFound()
{
    Verify::Asserts([&] ()
                    {
                        Finish(ApiName::Open);
                    }, L"Finish assert");
}

void Cases::Continue_ReturnsTrueIfNotClosed()
{
    InvokeTryStart(ApiName::Open);

    ContinueAndVerify(ApiName::Open, true);
}

void Cases::Continue_ReturnsFalseIfNotClosed()
{
    InvokeTryStart(ApiName::Open);

    Close();

    ContinueAndVerify(ApiName::Open, false);
}

void Cases::Continue_ReturnsFalseIfAborted()
{
    InvokeTryStart(ApiName::Open);

    Abort();

    ContinueAndVerify(ApiName::Open, false);
}

void Cases::Cancel_StopsAllExecutingOperations()
{
    InvokeTryStart(ApiName::Open);

    InvokeTryContinue(ApiName::Open);

    Close();

    CancelOperations();

    VerifyCancellationState(true);
}

void Cases::Cancel_DoesNotCancelAllowedOperations()
{
    // Close is allowed when the op mgr has been closed so cancel should not cancel it
    InvokeTryStart(ApiName::Close);

    InvokeTryContinue(ApiName::Close);

    Close();

    CancelOperations();

    VerifyCancellationState(false);
}

void Cases::Mark_DisallowedOpIsNotRun()
{
    MarkForCancel(ApiName::Open);

    StartAndVerify(ApiName::Open, false);
}

void Cases::Mark_CancelsRunningDisallowedOp()
{
    InvokeTryStart(ApiName::Open);

    InvokeTryContinue(ApiName::Open);

    MarkForCancel(ApiName::Open);

    VerifyCancellationState(true);
}

void Cases::Remove_AllowsOpToRunAgain()
{
    MarkForCancel(ApiName::Open);

    RemoveForCancel(ApiName::Open);

    StartAndVerify(ApiName::Open, true);
}

void Cases::Multi_TryStartReturnsTrue()
{
    StartMultiOperationAndVerify(ApiName::Open, true);
}

void Cases::Multi_ClosedTryStartReturnsFalse()
{
    Close();

    StartMultiOperationAndVerify(ApiName::Open, false);
}

void Cases::Multi_AbortedTryStartReturnsFalse()
{
    Abort();

    StartMultiOperationAndVerify(ApiName::Open, false);
}

void Cases::Multi_CompatibleIsChecked()
{
    InvokeTryStart(ApiName::Open);

    StartMultiOperationAndVerify(ApiName::Open, false);
}

void Cases::Multi_FinishReturnsCorrectValue()
{
    InvokeTryStartMultiOperation(ApiName::Open);

    auto expected = lastApiCallDescription_;

    auto actual = FinishMulti(ApiName::Open);

    Verify::IsTrue(expected == actual, L"RV of finish");
}

void Cases::Multi_ContinueStoresTheAsyncOp()
{
    InvokeTryStartMultiOperation(ApiName::Open);

    InvokeTryContinueMultiOperation(ApiName::Open);

    Verify::IsTrue(lastAsyncOp_ == storage_.AsyncOperation, L"Operation should match");
}

static const boost::ut::suite<"Unit/OperationManagerBaseTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/OperationManagerBaseTestSuite/Open_AllowsForOperationToBeStarted"_test = [] { Cases().Open_AllowsForOperationToBeStarted(); };
    "Unit/OperationManagerBaseTestSuite/Open_DoesNotStartIncompatibleOperations"_test = [] { Cases().Open_DoesNotStartIncompatibleOperations(); };
    "Unit/OperationManagerBaseTestSuite/Open_StartsIncompatibleOperations"_test = [] { Cases().Open_StartsIncompatibleOperations(); };
    "Unit/OperationManagerBaseTestSuite/Abort_NoOperationsAreStarted"_test = [] { Cases().Abort_NoOperationsAreStarted(); };
    "Unit/OperationManagerBaseTestSuite/Close_CloseCanStillBeRun"_test = [] { Cases().Close_CloseCanStillBeRun(); };
    "Unit/OperationManagerBaseTestSuite/Close_OtherCannotBeStarted"_test = [] { Cases().Close_OtherCannotBeStarted(); };
    "Unit/OperationManagerBaseTestSuite/Reopen_OperationCanBeStarted"_test = [] { Cases().Reopen_OperationCanBeStarted(); };
    "Unit/OperationManagerBaseTestSuite/FinishOperation_ReturnsMonitoredOperation"_test = [] { Cases().FinishOperation_ReturnsMonitoredOperation(); };
    "Unit/OperationManagerBaseTestSuite/FinishOperation_AssertsIfOpNotFound"_test = [] { Cases().FinishOperation_AssertsIfOpNotFound(); };
    "Unit/OperationManagerBaseTestSuite/Continue_ReturnsTrueIfNotClosed"_test = [] { Cases().Continue_ReturnsTrueIfNotClosed(); };
    "Unit/OperationManagerBaseTestSuite/Continue_ReturnsFalseIfNotClosed"_test = [] { Cases().Continue_ReturnsFalseIfNotClosed(); };
    "Unit/OperationManagerBaseTestSuite/Continue_ReturnsFalseIfAborted"_test = [] { Cases().Continue_ReturnsFalseIfAborted(); };
    "Unit/OperationManagerBaseTestSuite/Cancel_StopsAllExecutingOperations"_test = [] { Cases().Cancel_StopsAllExecutingOperations(); };
    "Unit/OperationManagerBaseTestSuite/Cancel_DoesNotCancelAllowedOperations"_test = [] { Cases().Cancel_DoesNotCancelAllowedOperations(); };
    "Unit/OperationManagerBaseTestSuite/Mark_DisallowedOpIsNotRun"_test = [] { Cases().Mark_DisallowedOpIsNotRun(); };
    "Unit/OperationManagerBaseTestSuite/Mark_CancelsRunningDisallowedOp"_test = [] { Cases().Mark_CancelsRunningDisallowedOp(); };
    "Unit/OperationManagerBaseTestSuite/Remove_AllowsOpToRunAgain"_test = [] { Cases().Remove_AllowsOpToRunAgain(); };
    "Unit/OperationManagerBaseTestSuite/Multi_TryStartReturnsTrue"_test = [] { Cases().Multi_TryStartReturnsTrue(); };
    "Unit/OperationManagerBaseTestSuite/Multi_ClosedTryStartReturnsFalse"_test = [] { Cases().Multi_ClosedTryStartReturnsFalse(); };
    "Unit/OperationManagerBaseTestSuite/Multi_AbortedTryStartReturnsFalse"_test = [] { Cases().Multi_AbortedTryStartReturnsFalse(); };
    "Unit/OperationManagerBaseTestSuite/Multi_CompatibleIsChecked"_test = [] { Cases().Multi_CompatibleIsChecked(); };
    "Unit/OperationManagerBaseTestSuite/Multi_FinishReturnsCorrectValue"_test = [] { Cases().Multi_FinishReturnsCorrectValue(); };
    "Unit/OperationManagerBaseTestSuite/Multi_ContinueStoresTheAsyncOp"_test = [] { Cases().Multi_ContinueStoresTheAsyncOp(); };
};
}


}
