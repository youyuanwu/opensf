// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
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

namespace
{
    const EntitySetIdentifier Id(EntitySetName::Test, FailoverManagerId(true));
}

class TestSetMembership
{
protected:
    TestSetMembership()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestSetMembership()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    void FinalSetup(bool addTimer)
    {
        FinalSetup(addTimer, true);
    }

    void FinalSetup(bool addTimer, bool addPerfCounter)
    {
        set_ = std::make_unique<EntitySet>(EntitySet::Parameters(L"set name", Id, addPerfCounter ? &perfCtr_ : nullptr));
        utContext_->RA.Test_GetSetCollection().Add(Id, *set_, addTimer ? timer_.get() : nullptr);
    }

    void ExecuteChange(bool value)
    {
        flag_->SetValue(value, *queue_);
    }

    void Drain()
    {
        queue_->ExecuteAllActions(L"aid", entity_, utContext_->RA);
    }

    void RecreateQueue()
    {
        queue_ = std::make_unique<StateMachineActionQueue>();
    }

    void ExecuteAndDrain(bool value)
    {
        ExecuteChange(value);
        Drain();
    }

    void VerifyQueueIsEmpty()
    {
        Verify::IsTrue(queue_->IsEmpty, L"Queue empty");
    }

    void VerifyIsSet()
    {
        Verify(true);
    }

    void VerifyIsNotSet()
    {
        Verify(false);
    }

    void Verify(bool expected)
    {
        Verify::AreEqualLogOnError(expected, flag_->IsSet, L"Flag state");

        if (expected)
        {
            auto actual = set_->GetEntities();
            Verify::AreEqual(1, actual.size(), L"Size");
            Verify::AreEqual(entity_, actual[0], L"item");
        }
        else
        {
            Verify::AreEqual(0, set_->Size, L"Size");
        }
    }

    void VerifyPerfCounterValue(int expected)
    {
        Verify::AreEqual(expected, perfCtr_.Value, L"Perf ctr");
    }

    EntityEntryBaseSPtr entity_;
    PerformanceCounterData perfCtr_;
    std::unique_ptr<EntitySet> set_;
    std::unique_ptr<SetMembershipFlag> flag_;
    std::unique_ptr<RetryTimer> timer_;
    UnitTestContextUPtr utContext_;
    std::unique_ptr<StateMachineActionQueue> queue_;
private:
};

bool TestSetMembership::TestSetup()
{
    utContext_ = UnitTestContext::Create(UnitTestContext::Option::TestAssertEnabled | UnitTestContext::Option::StubJobQueueManager);
    perfCtr_ = PerformanceCounterData();
    entity_ = CreateTestEntityEntry(L"a", utContext_->RA);
    timer_ = std::make_unique<RetryTimer>(L"id", utContext_->RA, utContext_->Config.PeriodicStateCleanupIntervalEntry, L"p", [](std::wstring const &, ReconfigurationAgent&) {});
    flag_ = std::make_unique<SetMembershipFlag>(Id);
    RecreateQueue();
    return true;
}

bool TestSetMembership::TestCleanup()
{
    if (timer_) { timer_->Close(); }
    timer_.reset();
    return utContext_->Cleanup();
}

namespace Unit
{

namespace TestSetMembershipSuite
{
struct Cases : TestSetMembership
{
    void InitiallySetIsEmpty();
    void SetValueTransitionsToTrue();
    void ClearValueAfterSet();
    void MultipleSetDoNotEnqueueAdditionalActions();
    void MultipleClearDoNotEnqueueAdditionalActions();
};

void Cases::InitiallySetIsEmpty()
{
    FinalSetup(true);

    VerifyIsNotSet();
}

void Cases::SetValueTransitionsToTrue()
{
    FinalSetup(true);

    ExecuteAndDrain(true);

    VerifyIsSet();
}

void Cases::ClearValueAfterSet()
{
    FinalSetup(true);

    ExecuteAndDrain(true);

    RecreateQueue();

    ExecuteAndDrain(false);

    VerifyIsNotSet();
}

void Cases::MultipleSetDoNotEnqueueAdditionalActions()
{
    FinalSetup(true);

    ExecuteAndDrain(true);

    RecreateQueue();

    ExecuteChange(true);

    VerifyQueueIsEmpty();
}

void Cases::MultipleClearDoNotEnqueueAdditionalActions()
{
    FinalSetup(true);

    ExecuteChange(false);

    VerifyQueueIsEmpty();
}

static const boost::ut::suite<"Unit/TestSetMembershipSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestSetMembershipSuite/InitiallySetIsEmpty"_test = [] { Cases().InitiallySetIsEmpty(); };
    "Unit/TestSetMembershipSuite/SetValueTransitionsToTrue"_test = [] { Cases().SetValueTransitionsToTrue(); };
    "Unit/TestSetMembershipSuite/ClearValueAfterSet"_test = [] { Cases().ClearValueAfterSet(); };
    "Unit/TestSetMembershipSuite/MultipleSetDoNotEnqueueAdditionalActions"_test = [] { Cases().MultipleSetDoNotEnqueueAdditionalActions(); };
    "Unit/TestSetMembershipSuite/MultipleClearDoNotEnqueueAdditionalActions"_test = [] { Cases().MultipleClearDoNotEnqueueAdditionalActions(); };
};
}

}
