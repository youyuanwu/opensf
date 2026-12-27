// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Infrastructure.TestEntity.h"
#include "Test.Infrastructure.Utility.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::Infrastructure::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

typedef std::function<bool(ReadOnlyLockedTestEntityPtr &)> FilterFunc;

class TestEntityMapAlgorithm
{
protected:
    TestEntityMapAlgorithm()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestEntityMapAlgorithm()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    TestClock & GetClock()
    {
        return utContext_->Clock;
    }

    EntityEntryBaseList ExecuteAndReturnResult(
        JobItemCheck::Enum jobItemCheck,
        FilterFunc filter)
    {
        Diagnostics::FilterEntityMapPerformanceData perfData(utContext_->IClockSPtr);
        return FilterUnderReadLockOverMap<TestEntity>(*entityMap_, jobItemCheck, filter, perfData);
    }

    void ExecuteAndVerifyFilterNotCalled(
        JobItemCheck::Enum jobItemCheck)
    {
        bool wasCalled = false;

        auto result = ExecuteAndReturnResult(jobItemCheck, [&](ReadOnlyLockedTestEntityPtr &) { wasCalled = true; return true; });
        Verify::AreEqual(false, wasCalled, L"Filter should not be called for deleted");
        Verify::AreEqual(0, result.size(), L"No items should be returned");
    }

    Diagnostics::FilterEntityMapPerformanceData ExecuteAndReturnPerfData(FilterFunc filter)
    {
        Diagnostics::FilterEntityMapPerformanceData perfData(utContext_->IClockSPtr);
        FilterUnderReadLockOverMap<TestEntity>(*entityMap_, JobItemCheck::None, filter, perfData);
        return perfData;
    }

protected:
    InfrastructureTestUtilityUPtr infrastructureUtility_;
    UnitTestContextUPtr utContext_;
    TestEntityMap * entityMap_;
    
};

bool TestEntityMapAlgorithm::TestSetup()
{    
    utContext_ = InfrastructureTestUtility::CreateUnitTestContextWithTestEntityMap();
    entityMap_ = &utContext_->ContextMap.Get<TestEntityMap>(TestContextMap::TestEntityMapKey);
    infrastructureUtility_ = make_unique<InfrastructureTestUtility>(*utContext_);
    GetClock().SetManualMode();
    return true;
}

bool TestEntityMapAlgorithm::TestCleanup()
{
    utContext_->Cleanup();
    return true;
}

namespace Unit
{

namespace TestEntityMapAlgorithmSuite
{
struct Cases : TestEntityMapAlgorithm
{
    void Filter_DeletedItemIsSkipped();
    void Filter_NotPassingCheckIsSkipped();
    void Filter_FilterIsCalledForEachEntityAndFilteredAreReturned();
    void Filter_PerfDataIsCorrect();
};

void Cases::Filter_DeletedItemIsSkipped()
{
    auto entity = infrastructureUtility_->SetupDeleted();

    ExecuteAndVerifyFilterNotCalled(JobItemCheck::None);
}

void Cases::Filter_NotPassingCheckIsSkipped()
{
    auto entity = infrastructureUtility_->SetupCreated();

    ExecuteAndVerifyFilterNotCalled(JobItemCheck::FTIsNotNull);
}

void Cases::Filter_FilterIsCalledForEachEntityAndFilteredAreReturned()
{
    auto entity1 = infrastructureUtility_->SetupInserted(1, 1);
    
    auto entity2 = infrastructureUtility_->GetOrCreate(L"key2");
    infrastructureUtility_->Insert(entity2, 1, 2, PersistenceResult::Success);

    auto result = ExecuteAndReturnResult(
        JobItemCheck::None, 
        [](ReadOnlyLockedTestEntityPtr & e)
        {
            return e->InMemoryData == 2;
        });

    Verify::Vector(result, entity2);
}

void Cases::Filter_PerfDataIsCorrect()
{
    auto entity1 = infrastructureUtility_->SetupInserted(1, 1);

    auto entity2 = infrastructureUtility_->GetOrCreate(L"key2");
    infrastructureUtility_->Insert(entity2, 1, 2, PersistenceResult::Success);

    auto perfData = ExecuteAndReturnPerfData(
        [&](ReadOnlyLockedTestEntityPtr & e)
        {
            GetClock().AdvanceTimeBySeconds(3);
            return e->InMemoryData == 2;
        });

    Verify::AreEqual(2, perfData.MapItemCount, L"MapItemCount");
    Verify::AreEqual(1, perfData.FilteredItemCount, L"filtered item count");
    Verify::IsTrue(perfData.FilterDuration.TotalSeconds() >= 6, L"filter seconds");
    Verify::IsTrue(perfData.SnapshotDuration.TotalSeconds() >= 0 && perfData.SnapshotDuration.TotalSeconds() < 500, L"Total seconds");
}

static const boost::ut::suite<"Unit/TestEntityMapAlgorithmSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestEntityMapAlgorithmSuite/Filter_DeletedItemIsSkipped"_test = [] { Cases().Filter_DeletedItemIsSkipped(); };
    "Unit/TestEntityMapAlgorithmSuite/Filter_NotPassingCheckIsSkipped"_test = [] { Cases().Filter_NotPassingCheckIsSkipped(); };
    "Unit/TestEntityMapAlgorithmSuite/Filter_FilterIsCalledForEachEntityAndFilteredAreReturned"_test = [] { Cases().Filter_FilterIsCalledForEachEntityAndFilteredAreReturned(); };
    "Unit/TestEntityMapAlgorithmSuite/Filter_PerfDataIsCorrect"_test = [] { Cases().Filter_PerfDataIsCorrect(); };
};
}


}
