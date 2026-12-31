// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Utility.CommitTypeDescriptionUtility.h"
#include "Test.Utility.StubUpdateContext.h"
#include "Test.Utility.TestBase.h"
#include "Test.Infrastructure.TestEntity.h"
#include "Test.Infrastructure.Utility.h"

import std;
import boost.ut;
import opensf.common.tracing;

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


class TestEntitySet : public TestBase
{
protected:
    TestEntitySet()
    {
        utContext_ = UnitTestContext::Create(UnitTestContext::Option::TestAssertEnabled | UnitTestContext::Option::StubJobQueueManager);
        perfCtr_ = PerformanceCounterData();
        entity1_ = CreateTestEntityEntry(L"a", utContext_->RA);
        entity2_ = CreateTestEntityEntry(L"b", utContext_->RA);
        timer_ = std::make_unique<RetryTimer>(L"id", utContext_->RA, utContext_->Config.PeriodicStateCleanupIntervalEntry, L"p", [](std::wstring const &, ReconfigurationAgent&) {});
        RecreateQueue();
    }

    ~TestEntitySet()
    {
        if (timer_)
        {
            timer_->Close();
        }

        timer_.reset();

        utContext_->Cleanup();
        utContext_.reset();
    }

    void FinalSetup(bool addTimer)
    {
        FinalSetup(addTimer, true);
    }

    void FinalSetup(bool addTimer, bool addPerfCounter)
    {
        set_ = std::make_unique<EntitySet>(EntitySet::Parameters(L"set name", Id, addPerfCounter ? &perfCtr_ : nullptr));
        utContext_->RA.Test_GetSetCollection().Add(Id, *set_, addTimer ? timer_.get() : nullptr);
    }

    void Add(EntityEntryBaseSPtr const & entity)
    {
        Change(entity, true);
    }

    void Remove(EntityEntryBaseSPtr const & entity)
    {
        Change(entity, false);
    }

    void Change(EntityEntryBaseSPtr const & entity, bool isAdd)
    {
        RecreateQueue();
        auto action = std::make_unique<EntitySet::ChangeSetMembershipAction>(Id, isAdd);
        queue_->Enqueue(std::move(action));
        Drain(entity);
    }

    void Drain(EntityEntryBaseSPtr const & entity)
    {
        queue_->ExecuteAllActions(L"aid", entity, utContext_->RA);
    }

    void RecreateQueue()
    {
        queue_ = std::make_unique<StateMachineActionQueue>();
    }

    void VerifyQueueIsEmpty()
    {
        Verify::IsTrue(queue_->IsEmpty, L"Queue empty");
    }

    void Verify(bool entity1Expected, bool entity2Expected)
    {
        std::vector<EntityEntryBaseSPtr> expected;
        
        if (entity1Expected)
        {
            expected.push_back(entity1_);
        }

        if (entity2Expected)
        {
            expected.push_back(entity2_);
        }

        std::sort(expected.begin(), expected.end());

        auto actual = set_->GetEntities();
        std::sort(actual.begin(), actual.end());

        Verify::AreEqual(expected.size(), actual.size(), L"Set size");

        Verify::Vector(expected, actual);
    }

    void VerifyPerfCounterValue(int expected)
    {
        Verify::AreEqual(expected, perfCtr_.Value, L"Perf ctr");
    }

    void IsSubsetOf(bool entity1, bool entity2, bool expected)
    {
        EntityEntryBaseSet input;
        
        if (entity1)
        {
            input.insert(entity1_);
        }

        if (entity2)
        {
            input.insert(entity2_);
        }

        auto actual = set_->IsSubsetOf(input);
        Verify::AreEqual(expected, actual, L"IsSubsetOf");
    }

    EntityEntryBaseSPtr entity1_;
    EntityEntryBaseSPtr entity2_;
    PerformanceCounterData perfCtr_;
    std::unique_ptr<EntitySet> set_;
    std::unique_ptr<RetryTimer> timer_;
    UnitTestContextUPtr utContext_;
    std::unique_ptr<StateMachineActionQueue> queue_;
};

namespace Unit
{

namespace TestEntitySetSuite
{
struct Cases : TestEntitySet
{
    void InitiallySetIsEmpty();
    void AddItem();
    void AddMultiple();
    void RemoveErasesItem();
    void RemoveErasesSpecificItem();
    void SetValueIncrementsCounter();
    void ClearDecrementsCounter();
    void MultipleSetAsserts();
    void MultipleClearAsserts();
    void SetArmsTheRetryTimerIfSetIsEmpty();
    void SetDoesNotArmTheTimerIfSetAlreadyHadItemsInIt();
    void SetWithNullTimer();
    void ClearWithNullTimer();
    void SetWithNullPerfCounter();
    void GetRandomEntityId();
    void GetRandomEntityIdWithempty();
    void EmptyIsSubsetOfEmpty();
    void EmptyIsSubSetOfItems();
    void IsSubsetOfPositiveTest();
    void IsSubsetOfNegativeTest();
    void FullIsNotSubsetOfEmpty();
};

void Cases::InitiallySetIsEmpty()
{
    FinalSetup(true);

    Verify(false, false);
}

void Cases::AddItem()
{
    FinalSetup(true);

    Add(entity1_);

    Verify(true, false);
}

void Cases::AddMultiple()
{
    FinalSetup(true);

    Add(entity1_);
    Add(entity2_);

    Verify(true, true);
}

void Cases::RemoveErasesItem()
{
    FinalSetup(true);

    Add(entity1_);

    Remove(entity1_);

    Verify(false, false);
}

void Cases::RemoveErasesSpecificItem()
{
    FinalSetup(true);

    Add(entity1_);
    Add(entity2_);

    Remove(entity1_);

    Verify(false, true);
}

void Cases::SetValueIncrementsCounter()
{
    FinalSetup(true);

    Add(entity1_);

    VerifyPerfCounterValue(1);
}

void Cases::ClearDecrementsCounter()
{
    FinalSetup(true);

    Add(entity1_);

    Remove(entity1_);

    VerifyPerfCounterValue(0);
}

void Cases::MultipleSetAsserts()
{
    FinalSetup(true);

    Add(entity1_);

    Verify::Asserts([this]() { Add(entity1_); }, L"MultipleAdd");
}

void Cases::MultipleClearAsserts()
{
    FinalSetup(true);

    Verify::Asserts([this]() { Remove(entity1_); }, L"MultipleClear");
}

void Cases::SetArmsTheRetryTimerIfSetIsEmpty()
{
    FinalSetup(true);

    Add(entity1_);

    Verify::IsTrue(timer_->IsSet, L"Timer should be armed");
}

void Cases::SetDoesNotArmTheTimerIfSetAlreadyHadItemsInIt()
{
    FinalSetup(true);

    Add(entity1_);

    timer_->TryCancel(timer_->SequenceNumber);

    Add(entity2_);
    Verify::IsTrue(!timer_->IsSet, L"Timer should not be armed");
}

void Cases::SetWithNullTimer()
{
    FinalSetup(false);

    Add(entity1_);

    Verify::IsTrue(!timer_->IsSet, L"timer should not be set");
}

void Cases::ClearWithNullTimer()
{
    FinalSetup(false);

    Add(entity1_);
    
    Remove(entity1_);

    Verify::IsTrue(!timer_->IsSet, L"timer should not be set");
}

void Cases::SetWithNullPerfCounter()
{
    FinalSetup(false, false);

    Add(entity1_);

    Remove(entity1_);

    VerifyPerfCounterValue(0);
}

void Cases::GetRandomEntityId()
{
    FinalSetup(false, false);

    Add(entity1_);
    Add(entity2_);

    for(int i = 0; i < 100; i++)
    {
        auto actual = set_->GetRandomEntityTraceId();

        auto e1 = entity1_->GetEntityIdForTrace();
        auto e2 = entity2_->GetEntityIdForTrace();
        if (actual != e1 && actual != e2)
        {
            auto msg = wformatString("Failed as rv '{0}' is not '{1}' or '{2}'. Iteration: {3}", actual, e1, e2, i);
            Verify::Fail(msg);
        }
    }
}

void Cases::GetRandomEntityIdWithempty()
{
    FinalSetup(false, false);

    auto actual = set_->GetRandomEntityTraceId();
    Verify::AreEqual(std::string(), actual, L"Empty");
}

void Cases::EmptyIsSubsetOfEmpty()
{
    FinalSetup(false);

    IsSubsetOf(false, false, true);
}

void Cases::EmptyIsSubSetOfItems()
{
    FinalSetup(false);

    IsSubsetOf(true, false, true);
}

void Cases::IsSubsetOfPositiveTest()
{
    FinalSetup(false);

    Add(entity1_);

    IsSubsetOf(true, true, true);
}

void Cases::IsSubsetOfNegativeTest()
{
    FinalSetup(false);

    Add(entity1_);

    IsSubsetOf(false, true, false);
}

void Cases::FullIsNotSubsetOfEmpty()
{
    FinalSetup(false);

    Add(entity1_);

    IsSubsetOf(false, false, false);
}

static const boost::ut::suite<"Unit/TestEntitySetSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestEntitySetSuite/InitiallySetIsEmpty"_test = [] { Cases().InitiallySetIsEmpty(); };
    "Unit/TestEntitySetSuite/AddItem"_test = [] { Cases().AddItem(); };
    "Unit/TestEntitySetSuite/AddMultiple"_test = [] { Cases().AddMultiple(); };
    "Unit/TestEntitySetSuite/RemoveErasesItem"_test = [] { Cases().RemoveErasesItem(); };
    "Unit/TestEntitySetSuite/RemoveErasesSpecificItem"_test = [] { Cases().RemoveErasesSpecificItem(); };
    "Unit/TestEntitySetSuite/SetValueIncrementsCounter"_test = [] { Cases().SetValueIncrementsCounter(); };
    "Unit/TestEntitySetSuite/ClearDecrementsCounter"_test = [] { Cases().ClearDecrementsCounter(); };
    "Unit/TestEntitySetSuite/MultipleSetAsserts"_test = [] { Cases().MultipleSetAsserts(); };
    "Unit/TestEntitySetSuite/MultipleClearAsserts"_test = [] { Cases().MultipleClearAsserts(); };
    "Unit/TestEntitySetSuite/SetArmsTheRetryTimerIfSetIsEmpty"_test = [] { Cases().SetArmsTheRetryTimerIfSetIsEmpty(); };
    "Unit/TestEntitySetSuite/SetDoesNotArmTheTimerIfSetAlreadyHadItemsInIt"_test = [] { Cases().SetDoesNotArmTheTimerIfSetAlreadyHadItemsInIt(); };
    "Unit/TestEntitySetSuite/SetWithNullTimer"_test = [] { Cases().SetWithNullTimer(); };
    "Unit/TestEntitySetSuite/ClearWithNullTimer"_test = [] { Cases().ClearWithNullTimer(); };
    "Unit/TestEntitySetSuite/SetWithNullPerfCounter"_test = [] { Cases().SetWithNullPerfCounter(); };
    "Unit/TestEntitySetSuite/GetRandomEntityId"_test = [] { Cases().GetRandomEntityId(); };
    "Unit/TestEntitySetSuite/GetRandomEntityIdWithempty"_test = [] { Cases().GetRandomEntityIdWithempty(); };
    "Unit/TestEntitySetSuite/EmptyIsSubsetOfEmpty"_test = [] { Cases().EmptyIsSubsetOfEmpty(); };
    "Unit/TestEntitySetSuite/EmptyIsSubSetOfItems"_test = [] { Cases().EmptyIsSubSetOfItems(); };
    "Unit/TestEntitySetSuite/IsSubsetOfPositiveTest"_test = [] { Cases().IsSubsetOfPositiveTest(); };
    "Unit/TestEntitySetSuite/IsSubsetOfNegativeTest"_test = [] { Cases().IsSubsetOfNegativeTest(); };
    "Unit/TestEntitySetSuite/FullIsNotSubsetOfEmpty"_test = [] { Cases().FullIsNotSubsetOfEmpty(); };
};
}

}
