// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ScenarioTypes.h"
#include "Test.Infrastructure.TestEntity.h"
#include "Test.Infrastructure.Utility.h"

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
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;
using namespace Reliability::ReconfigurationAgentComponent::Infrastructure::ReliabilityUnitTest;

namespace
{
    const int DefaultPersistedState = 1;
    const int DefaultInMemoryState = 2;

    const JobItemDescription DefaultTraceParameters(JobItemName::Test, JobItemTraceFrequency::Always, false);
    const JobItemDescription DefaultTraceParametersWithFailure(JobItemName::Test, JobItemTraceFrequency::Always, true);

    class StateMachineActionStub : public StateMachineAction
    {
    public:
        typedef std::function<void (EntityEntryBaseSPtr const & entry)> OnPerformActionFunctionPtr;
        typedef std::function<void ()> OnCancelActionFunctionPtr;

        OnPerformActionFunctionPtr OnPerformActionStub;
        OnCancelActionFunctionPtr OnCancelActionStub;

        void OnPerformAction(std::wstring const & activityId, EntityEntryBaseSPtr const & entry, ReconfigurationAgent & ) override
        {
            ASSERT_IF(activityId.empty(), "activity id cant be empty to action stub");
            if (OnPerformActionStub != nullptr)
            {
                OnPerformActionStub(entry);
            }
        }

        void OnCancelAction(ReconfigurationAgent&) override
        {
            if (OnCancelActionStub != nullptr)
            {
                OnCancelActionStub();
            }
        }
    };

    typedef std::function<bool(TestEntityHandlerParameters &, TestJobItemContext &)> ProcessorFunc;
}

class EntityJobItemTest
{
protected:
    EntityJobItemTest()
    {
        expect(TestSetup()) << fatal;
    }

    ~EntityJobItemTest()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void SetupInserted();
    TestJobItemSPtr CreateJobItem(ProcessorFunc func);
    TestJobItemSPtr CreateJobItem(ProcessorFunc func, JobItemCheck::Enum check);
    TestJobItemSPtr CreateJobItem(ProcessorFunc func, MultipleEntityWorkSPtr const & work);
    TestJobItemSPtr CreateJobItemWithDescription(ProcessorFunc func, JobItemDescription const & description);

    bool CreateAndExecuteJobItem(ProcessorFunc func);
    bool CreateAndExecuteJobItem(ProcessorFunc func, PersistenceResult::Enum persistenceResult);

    bool ExecuteJobItem(TestJobItemSPtr const & ji);
    bool ExecuteJobItem(TestJobItemSPtr const & ji, PersistenceResult::Enum persistenceResult);

    void EnqueueActionStub(
        TestEntityHandlerParameters & handlerParameters,
        StateMachineActionStub::OnPerformActionFunctionPtr performFunc,
        StateMachineActionStub::OnCancelActionFunctionPtr cancelFunc);

    void JobItemFlowTestHelper(bool callEnableUpdate, bool returnValue, bool expectedShouldCommit);

    void CreateAndExecuteJobItemAndValidateWorkIsCompleted(
        std::function<void()> setup,
        ProcessorFunc func, 
        PersistenceResult::Enum persistenceResult);

    void CreateAndExecuteJobItemWithWork(
        std::function<void()> setup,
        ProcessorFunc func,
        std::function<void()> workCallback,
        PersistenceResult::Enum persistenceResult);

    void PostProcessWithCommitFailureTestHelper(
        JobItemDescription const & description,
        PersistenceResult::Enum persistenceResult,
        bool expectApiCall);

    void ScheduleJobItem(TestJobItemSPtr const & ji);

    void Drain();

    void JobItemCheckHelper(
        JobItemCheck::Enum check,
        RALifeCycleState::Enum raState,
        bool expected);

    UnitTestContextUPtr utContext_;
    InfrastructureTestUtilityUPtr utility_;
    EntityEntryBaseSPtr entry_;
};

bool EntityJobItemTest::TestSetup()
{
    utContext_ = InfrastructureTestUtility::CreateUnitTestContextWithTestEntityMap();
    utility_ = std::make_unique<InfrastructureTestUtility>(*utContext_);
    return true;
}

bool EntityJobItemTest::TestCleanup()
{
    utContext_->Cleanup();
    return true;
}

void EntityJobItemTest::SetupInserted()
{
    entry_ = utility_->SetupInserted(DefaultPersistedState, DefaultInMemoryState);
}

TestJobItemSPtr EntityJobItemTest::CreateJobItem(ProcessorFunc func)
{
    return CreateJobItemWithDescription(func, DefaultTraceParameters);
}

TestJobItemSPtr EntityJobItemTest::CreateJobItemWithDescription(ProcessorFunc func, JobItemDescription const & description)
{
    TestJobItem::Parameters parameters(
        entry_,
        L"aid",
        func,
        JobItemCheck::None,
        description);

    return std::make_shared<TestJobItem>(std::move(parameters));
}

TestJobItemSPtr EntityJobItemTest::CreateJobItem(ProcessorFunc func, MultipleEntityWorkSPtr const & work)
{
    TestJobItem::Parameters parameters(
        entry_,
        work,
        func,
        JobItemCheck::None,
        DefaultTraceParameters);

    return std::make_shared<TestJobItem>(std::move(parameters));
}

TestJobItemSPtr EntityJobItemTest::CreateJobItem(ProcessorFunc func, JobItemCheck::Enum check)
{
    TestJobItem::Parameters parameters(
        entry_,
        L"aid",
        func,
        check,
        DefaultTraceParameters);

    return std::make_shared<TestJobItem>(std::move(parameters));
}

void EntityJobItemTest::ScheduleJobItem(TestJobItemSPtr const & ji)
{
    utContext_->RA.JobQueueManager.ScheduleJobItem(ji);
}

void EntityJobItemTest::Drain()
{
    utContext_->DrainAllQueues();
}

bool EntityJobItemTest::ExecuteJobItem(TestJobItemSPtr const & ji, PersistenceResult::Enum persistenceResult)
{
    auto & store = utContext_->FaultInjectedLfumStore;
    store.IsAsync = true;

    PersistenceResult::Set(persistenceResult, store);
    
    ScheduleJobItem(ji);

    Drain();

    auto committed = store.FinishPendingCommits();
    Drain();

    return committed != 0;
}

bool EntityJobItemTest::ExecuteJobItem(TestJobItemSPtr const & ji)
{
    return ExecuteJobItem(ji, PersistenceResult::Success);
}

bool EntityJobItemTest::CreateAndExecuteJobItem(ProcessorFunc func)
{
    return CreateAndExecuteJobItem(func, PersistenceResult::Success);
}

bool EntityJobItemTest::CreateAndExecuteJobItem(ProcessorFunc func, PersistenceResult::Enum persistenceResult)
{
    SetupInserted();

    auto ji = CreateJobItem(func);

    return ExecuteJobItem(ji, persistenceResult);
}

void EntityJobItemTest::CreateAndExecuteJobItemWithWork(
    std::function<void()> setup,
    ProcessorFunc func,
    std::function<void()> workCallback,
    PersistenceResult::Enum)
{
    auto work = std::make_shared<MultipleEntityWork>(L"aid", [&](MultipleEntityWork const &, ReconfigurationAgent &)
    {
        workCallback();
    });

    setup();

    auto ji = CreateJobItem(func, work);
    work->AddFailoverUnitJob(std::move(ji));

    utContext_->RA.JobQueueManager.ExecuteMultipleFailoverUnitWork(std::move(work));

    Drain();
}

void EntityJobItemTest::CreateAndExecuteJobItemAndValidateWorkIsCompleted(
    std::function<void()> setup,
    ProcessorFunc func,
    PersistenceResult::Enum persistenceResult)
{
    bool callbackCalled = false;

    CreateAndExecuteJobItemWithWork(
        setup,
        func,
        [&]() { callbackCalled = true; },
        persistenceResult);

    Verify::IsTrue(callbackCalled, L"Work must be completed");
}

void EntityJobItemTest::EnqueueActionStub(
    TestEntityHandlerParameters & handlerParameters,
    StateMachineActionStub::OnPerformActionFunctionPtr performFunc,
    StateMachineActionStub::OnCancelActionFunctionPtr cancelFunc)
{
    auto action = std::make_unique<StateMachineActionStub>();
    action->OnPerformActionStub = performFunc;
    action->OnCancelActionStub = cancelFunc;
    handlerParameters.ActionQueue.Enqueue(std::move(action));
}

void EntityJobItemTest::JobItemFlowTestHelper(bool callEnableUpdate, bool returnValue, bool expectedShouldCommit)
{
    bool performActionCalled = false;

    bool didCommit = CreateAndExecuteJobItem([&](TestEntityHandlerParameters & handlerParameters, TestJobItemContext &)
    {
        if (callEnableUpdate) { handlerParameters.Entity.EnableUpdate(); }

        EnqueueActionStub(
            handlerParameters,
            [&](EntityEntryBaseSPtr const &) { performActionCalled = true; },
            [&]() { performActionCalled = true; });
        return returnValue;
    });

    Verify::IsTrue(performActionCalled, L"PerformActionCalled");
    Verify::AreEqual(expectedShouldCommit, didCommit, L"did commit");
}

void EntityJobItemTest::PostProcessWithCommitFailureTestHelper(
    JobItemDescription const & description,
    PersistenceResult::Enum persistenceResult,
    bool expectApiCall)
{
    SetupInserted();

    auto ji = CreateJobItemWithDescription(
        [](TestEntityHandlerParameters & handlerParameters, TestJobItemContext &) { handlerParameters.Entity.EnableUpdate(); return true; }, 
        description);

    ExecuteJobItem(ji, persistenceResult);

    if (expectApiCall)
    {
        utContext_->ProcessTerminationServiceStubObj.Calls.VerifyCallCount(1);
    }
    else
    {
        utContext_->ProcessTerminationServiceStubObj.Calls.VerifyNoCalls();
    }
}

void EntityJobItemTest::JobItemCheckHelper(
    JobItemCheck::Enum check,
    RALifeCycleState::Enum raState,
    bool expected)
{
    bool called = false;

    SetupInserted();

    auto ji = CreateJobItem([&](TestEntityHandlerParameters &, TestJobItemContext &)
        {
            called = true;
            return true;
        },
        check);

    ScheduleJobItem(ji);

    RALifeCycleStateHelper helper(utContext_->RA);
    helper.SetState(raState);

    Drain();

    Verify::AreEqual(expected, called, L"WasCalled");
}


namespace Unit
{

namespace TestEntityJobItemSuite
{
struct Cases : EntityJobItemTest
{
    void Flow_NoUpdate_PerformsPostProcess();
    void Flow_Update_PerformsPostProcess();
    void Flow_Update_ReturnFalse_PerformsPostProcess();
    void Flow_JobItemThatDeletes();
    void Flow_DeletedEntity_DoesNotExecuteHandler();
    void Flow_NoUpdate_DoesNotTrace();
    void JobItemCheck_RAIsOpen_Open_IsCalled();
    void JobItemCheck_RAIsOpen_Closing_IsNotCalled();
    void JobItemCheck_RAIsOpen_Closed_IsNotCalled();
    void JobItemCheck_RAIsOpenOrClosing_Open_IsCalled();
    void JobItemCheck_RAIsOpenOrClosing_Closing_IsNotCalled();
    void JobItemCheck_RAIsOpenOrClosing_Closed_IsNotCalled();
    void PostProcess_ProcessIsTerminatedOnCommitFailure();
    void PostProcess_ProcessIsNotTerminatedOnStoreClosed();
    void PostProcess_ProcessIsNotTerminatedOnNotPrimary();
    void PostProcess_ProcessIsNotTerminatedOnObjectClosed();
    void PostProcess_ProcessIsNotTerminatedTerminatedOnCommitSuccess();
    void PostProcess_ProcessIsNotTerminatedOnCommitFailure_IfNotSpecified();
    void PostProcess_UpdateFailure_CancelsActionQueue();
    void PostProcess_EntityIsLockedWhileQueueIsExecuting();
    void PostProcess_IfEntityReturnedFalseFromProcessorThenQueueIsDropped();
    void WorkIsCompleted_SimpleJobItem();
    void WorkIsCompleted_CommitFailure();
    void WorkIsCompleted_DeletedEntity();
    void WorkIsCompleted_AfterLockIsReleased();
};

void Cases::Flow_NoUpdate_PerformsPostProcess()
{
    JobItemFlowTestHelper(false, true, false);
}

void Cases::Flow_Update_PerformsPostProcess()
{
    JobItemFlowTestHelper(true, true, true);
}

void Cases::Flow_Update_ReturnFalse_PerformsPostProcess()
{
    JobItemFlowTestHelper(true, false, true);
}

void Cases::Flow_JobItemThatDeletes()
{
    CreateAndExecuteJobItem([&](TestEntityHandlerParameters & handlerParameters, TestJobItemContext &)
        {
            handlerParameters.Entity.MarkForDelete();
            return true;
        });

    utility_->ValidateEntityIsDeleted(entry_);
}

void Cases::Flow_DeletedEntity_DoesNotExecuteHandler()
{
    bool called = false;

    entry_ = utility_->SetupDeleted();

    auto ji = CreateJobItem([&](TestEntityHandlerParameters &, TestJobItemContext &)
        {
            called = true;
            return true;
        });

    ExecuteJobItem(ji);

    Verify::IsTrue(!called, L"should not execute job");
}

void Cases::Flow_NoUpdate_DoesNotTrace()
{
    SetupInserted();

    const JobItemDescription traceOnProcessDescription(JobItemName::Test, JobItemTraceFrequency::OnSuccessfulProcess, false);

    auto ji = CreateJobItemWithDescription([&](TestEntityHandlerParameters &, TestJobItemContext &)
                                            {
                                                return false;
                                            },
                                            traceOnProcessDescription);

    ExecuteJobItem(ji);

    std::vector<EntityJobItemTraceInformation> traces;
    ji->Trace("id", traces, utContext_->RA);

    Verify::IsTrue(traces.empty(), L"should not trace");
}

void Cases::JobItemCheck_RAIsOpen_Open_IsCalled()
{
    JobItemCheckHelper(JobItemCheck::RAIsOpen, RALifeCycleState::Open, true);
}

void Cases::JobItemCheck_RAIsOpen_Closing_IsNotCalled()
{
    JobItemCheckHelper(JobItemCheck::RAIsOpen, RALifeCycleState::Closing, false);
}

void Cases::JobItemCheck_RAIsOpen_Closed_IsNotCalled()
{
    JobItemCheckHelper(JobItemCheck::RAIsOpen, RALifeCycleState::Closed, false);
}

void Cases::JobItemCheck_RAIsOpenOrClosing_Open_IsCalled()
{
    JobItemCheckHelper(JobItemCheck::RAIsOpenOrClosing, RALifeCycleState::Open, true);
}

void Cases::JobItemCheck_RAIsOpenOrClosing_Closing_IsNotCalled()
{
    JobItemCheckHelper(JobItemCheck::RAIsOpenOrClosing, RALifeCycleState::Closing, true);
}

void Cases::JobItemCheck_RAIsOpenOrClosing_Closed_IsNotCalled()
{
    JobItemCheckHelper(JobItemCheck::RAIsOpenOrClosing, RALifeCycleState::Closed, false);
}

void Cases::PostProcess_ProcessIsTerminatedOnCommitFailure()
{
    PostProcessWithCommitFailureTestHelper(DefaultTraceParametersWithFailure, PersistenceResult::Failure, true);
}

void Cases::PostProcess_ProcessIsNotTerminatedOnStoreClosed()
{
    PostProcessWithCommitFailureTestHelper(DefaultTraceParametersWithFailure, PersistenceResult::RAStoreNotUsable, false);
}

// Specifically for the V2 local store based on the native replicator stack
void Cases::PostProcess_ProcessIsNotTerminatedOnNotPrimary()
{
    PostProcessWithCommitFailureTestHelper(DefaultTraceParametersWithFailure, PersistenceResult::NotPrimary, false);
}

void Cases::PostProcess_ProcessIsNotTerminatedOnObjectClosed()
{
    PostProcessWithCommitFailureTestHelper(DefaultTraceParametersWithFailure, PersistenceResult::ObjectClosed, false);
}

void Cases::PostProcess_ProcessIsNotTerminatedTerminatedOnCommitSuccess()
{
    PostProcessWithCommitFailureTestHelper(DefaultTraceParametersWithFailure, PersistenceResult::Success, false);
}

void Cases::PostProcess_ProcessIsNotTerminatedOnCommitFailure_IfNotSpecified()
{
    PostProcessWithCommitFailureTestHelper(DefaultTraceParameters, PersistenceResult::Failure, false);
}

void Cases::PostProcess_UpdateFailure_CancelsActionQueue()
{
    bool cancelActionCalled = false;

    CreateAndExecuteJobItem([&](TestEntityHandlerParameters & handlerParameters, TestJobItemContext & )
                            {
                                handlerParameters.Entity.EnableUpdate();
                                EnqueueActionStub(
                                    handlerParameters,
                                    nullptr,
                                    [&]() { cancelActionCalled = true; });
                                return true;
                            },
                            PersistenceResult::Failure);

    Verify::IsTrue(cancelActionCalled, L"CancelActionCalled");
}

void Cases::PostProcess_EntityIsLockedWhileQueueIsExecuting()
{
    bool isLocked = false;

    CreateAndExecuteJobItem([&](TestEntityHandlerParameters & handlerParameters, TestJobItemContext & )
        {        
            EnqueueActionStub(
                handlerParameters,
                [&](EntityEntryBaseSPtr const & entry) { isLocked = entry->As<TestEntityEntry>().State.Test_IsWriteLockHeld; },
                nullptr);
            return true;
        });

    Verify::IsTrue(isLocked, L"IsWriteLockHeld");
}

void Cases::PostProcess_IfEntityReturnedFalseFromProcessorThenQueueIsDropped()
{
    bool isLocked = false;

    CreateAndExecuteJobItem([&](TestEntityHandlerParameters & handlerParameters, TestJobItemContext &)
        {
            EnqueueActionStub(
                handlerParameters,
                [&](EntityEntryBaseSPtr const & entry) { isLocked = entry->As<TestEntityEntry>().State.Test_IsWriteLockHeld; },
                nullptr);
            return true;
        });

    Verify::IsTrue(isLocked, L"IsWriteLockHeld");
}

void Cases::WorkIsCompleted_SimpleJobItem()
{
    CreateAndExecuteJobItemAndValidateWorkIsCompleted(
        [&]() { SetupInserted(); },
        [&](TestEntityHandlerParameters &, TestJobItemContext &) { return true; },
        PersistenceResult::Success);
}

void Cases::WorkIsCompleted_CommitFailure()
{
    CreateAndExecuteJobItemAndValidateWorkIsCompleted(
        [&]() { SetupInserted(); },
        [&](TestEntityHandlerParameters & parameters, TestJobItemContext &)
        {
            parameters.Entity.EnableUpdate();
            return true;
        },
        PersistenceResult::Failure);
}

void Cases::WorkIsCompleted_DeletedEntity()
{
    CreateAndExecuteJobItemAndValidateWorkIsCompleted(
        [&]() { entry_ = utility_->SetupDeleted(); },
        [&](TestEntityHandlerParameters &, TestJobItemContext &)
        {
            return true;
        },
        PersistenceResult::Success);    
}

void Cases::WorkIsCompleted_AfterLockIsReleased()
{
    bool isLocked = false;
    CreateAndExecuteJobItemWithWork(
        [&]() { SetupInserted(); },
        [&](TestEntityHandlerParameters & , TestJobItemContext &)
        {
            return true;
        },
        [&]() { isLocked = entry_->As<TestEntityEntry>().State.Test_IsWriteLockHeld; },
        PersistenceResult::Success);

    Verify::IsTrue(!isLocked, L"Cannot be locked when work callback is executing");
}

static const boost::ut::suite<"Unit/TestEntityJobItemSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestEntityJobItemSuite/Flow_NoUpdate_PerformsPostProcess"_test = [] { Cases().Flow_NoUpdate_PerformsPostProcess(); };
    "Unit/TestEntityJobItemSuite/Flow_Update_PerformsPostProcess"_test = [] { Cases().Flow_Update_PerformsPostProcess(); };
    "Unit/TestEntityJobItemSuite/Flow_Update_ReturnFalse_PerformsPostProcess"_test = [] { Cases().Flow_Update_ReturnFalse_PerformsPostProcess(); };
    "Unit/TestEntityJobItemSuite/Flow_JobItemThatDeletes"_test = [] { Cases().Flow_JobItemThatDeletes(); };
    "Unit/TestEntityJobItemSuite/Flow_DeletedEntity_DoesNotExecuteHandler"_test = [] { Cases().Flow_DeletedEntity_DoesNotExecuteHandler(); };
    "Unit/TestEntityJobItemSuite/Flow_NoUpdate_DoesNotTrace"_test = [] { Cases().Flow_NoUpdate_DoesNotTrace(); };
    "Unit/TestEntityJobItemSuite/JobItemCheck_RAIsOpen_Open_IsCalled"_test = [] { Cases().JobItemCheck_RAIsOpen_Open_IsCalled(); };
    "Unit/TestEntityJobItemSuite/JobItemCheck_RAIsOpen_Closing_IsNotCalled"_test = [] { Cases().JobItemCheck_RAIsOpen_Closing_IsNotCalled(); };
    "Unit/TestEntityJobItemSuite/JobItemCheck_RAIsOpen_Closed_IsNotCalled"_test = [] { Cases().JobItemCheck_RAIsOpen_Closed_IsNotCalled(); };
    "Unit/TestEntityJobItemSuite/JobItemCheck_RAIsOpenOrClosing_Open_IsCalled"_test = [] { Cases().JobItemCheck_RAIsOpenOrClosing_Open_IsCalled(); };
    "Unit/TestEntityJobItemSuite/JobItemCheck_RAIsOpenOrClosing_Closing_IsNotCalled"_test = [] { Cases().JobItemCheck_RAIsOpenOrClosing_Closing_IsNotCalled(); };
    "Unit/TestEntityJobItemSuite/JobItemCheck_RAIsOpenOrClosing_Closed_IsNotCalled"_test = [] { Cases().JobItemCheck_RAIsOpenOrClosing_Closed_IsNotCalled(); };
    "Unit/TestEntityJobItemSuite/PostProcess_ProcessIsTerminatedOnCommitFailure"_test = [] { Cases().PostProcess_ProcessIsTerminatedOnCommitFailure(); };
    "Unit/TestEntityJobItemSuite/PostProcess_ProcessIsNotTerminatedOnStoreClosed"_test = [] { Cases().PostProcess_ProcessIsNotTerminatedOnStoreClosed(); };
    "Unit/TestEntityJobItemSuite/PostProcess_ProcessIsNotTerminatedOnNotPrimary"_test = [] { Cases().PostProcess_ProcessIsNotTerminatedOnNotPrimary(); };
    "Unit/TestEntityJobItemSuite/PostProcess_ProcessIsNotTerminatedOnObjectClosed"_test = [] { Cases().PostProcess_ProcessIsNotTerminatedOnObjectClosed(); };
    "Unit/TestEntityJobItemSuite/PostProcess_ProcessIsNotTerminatedTerminatedOnCommitSuccess"_test = [] { Cases().PostProcess_ProcessIsNotTerminatedTerminatedOnCommitSuccess(); };
    "Unit/TestEntityJobItemSuite/PostProcess_ProcessIsNotTerminatedOnCommitFailure_IfNotSpecified"_test = [] { Cases().PostProcess_ProcessIsNotTerminatedOnCommitFailure_IfNotSpecified(); };
    "Unit/TestEntityJobItemSuite/PostProcess_UpdateFailure_CancelsActionQueue"_test = [] { Cases().PostProcess_UpdateFailure_CancelsActionQueue(); };
    "Unit/TestEntityJobItemSuite/PostProcess_EntityIsLockedWhileQueueIsExecuting"_test = [] { Cases().PostProcess_EntityIsLockedWhileQueueIsExecuting(); };
    "Unit/TestEntityJobItemSuite/PostProcess_IfEntityReturnedFalseFromProcessorThenQueueIsDropped"_test = [] { Cases().PostProcess_IfEntityReturnedFalseFromProcessorThenQueueIsDropped(); };
    "Unit/TestEntityJobItemSuite/WorkIsCompleted_SimpleJobItem"_test = [] { Cases().WorkIsCompleted_SimpleJobItem(); };
    "Unit/TestEntityJobItemSuite/WorkIsCompleted_CommitFailure"_test = [] { Cases().WorkIsCompleted_CommitFailure(); };
    "Unit/TestEntityJobItemSuite/WorkIsCompleted_DeletedEntity"_test = [] { Cases().WorkIsCompleted_DeletedEntity(); };
    "Unit/TestEntityJobItemSuite/WorkIsCompleted_AfterLockIsReleased"_test = [] { Cases().WorkIsCompleted_AfterLockIsReleased(); };
};
}


}
