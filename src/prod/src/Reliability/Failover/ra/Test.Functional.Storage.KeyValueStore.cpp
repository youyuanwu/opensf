// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Common/Directory.h"
#include "Store/StoreConfig.h"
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
using namespace Infrastructure::ReliabilityUnitTest;

using namespace Storage::Api;

/*
    The tests in this file are run against two implementations of the store (InMemory and real ese)

    The tests are defined in the base class (TestRAStore)

    The derived class is a template (TestRAStoreImpl) which uses the template parameter to correctly initialize the specific type of the store

    There are two sets of test cases (using the boost framework) that derive from the specialization of TestRAStoreImpl

    The LocalStoreTraits template is what is used to setup the correct store
*/


template<bool TUseRealEse>
struct LocalStoreTraits;

template<>
struct LocalStoreTraits<false>
{
    static UnitTestContextUPtr CreateTestContext()
    {
        UnitTestContext::Option options;
        options.EnableTestAssert = true;
        options.UseStubJobQueueManager = true;
        auto test = UnitTestContext::Create(options);

        auto testEntityMap = std::make_shared<TestEntityMap>(test->RA, test->RA.Clock, test->RA.PerfCounters, std::make_shared<EntityPreCommitNotificationSink<TestEntity>>());
        test->ContextMap.Add(TestContextMap::TestEntityMapKey, testEntityMap);

        return test;
    }
};

template<>
struct LocalStoreTraits<true>
{
    static UnitTestContextUPtr CreateTestContext()
    {
        std::wstring eseFolder(L"RAStoreTest");
        bool exists = Directory::Exists(eseFolder);
        TestLog::WriteInfo(wformatString("Path {0}. Exists {1}", eseFolder, exists));

        if (exists)
        {
            auto error = Directory::Delete(eseFolder, true, true);
            ASSERT_IF(!error.IsSuccess(), "Failed to clean {0} {1}", eseFolder, error);
        }

        Directory::Create(eseFolder);

        UnitTestContext::Option options;
        options.EnableTestAssert = true;
        options.UseStubJobQueueManager = true;
        options.UseRealEse = true;
        options.WorkingDirectory = eseFolder;
        options.FileTraceLevel = 5;
        auto test = UnitTestContext::Create(options);

        auto testEntityMap = std::make_shared<TestEntityMap>(test->RA, test->Clock, test->RA.PerfCounters, std::make_shared<EntityPreCommitNotificationSink<TestEntity>>());
        test->ContextMap.Add(TestContextMap::TestEntityMapKey, testEntityMap);

        return test;
    }
};

class TestRAStore
{
protected:
    void EmptyStoreHasNoState();
    void InsertIntoEmptyStoreSucceeds();
    void MultipleInsertForSameKeyFails();
    void DeleteForNonExistantKeyFails();
    void DeleteForExistingKeyPasses();
    void UpdateForExistingKeyUpdates();
    void UpdateForNonExistingKeyFails();

    std::unique_ptr<InfrastructureTestUtility> infrastructureUtility_;
    UnitTestContextUPtr utContext_;
};

template<bool TUseRealEse>
class TestRAStoreImpl : public TestRAStore
{
protected:
    TestRAStoreImpl()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestRAStoreImpl()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

    static bool SkipEse()
    {
        return TUseRealEse && (FailoverConfig::GetConfig().EnableLocalTStore || Store::StoreConfig::GetConfig().EnableTStore);
    }
};

template<bool TUseRealEse>
bool TestRAStoreImpl<TUseRealEse>::TestSetup()
{
    if (SkipEse()) { return true; }

    Config cfg;
    utContext_ = LocalStoreTraits<TUseRealEse>::CreateTestContext();
    infrastructureUtility_ = std::make_unique<InfrastructureTestUtility>(*utContext_);
    return true;
}

template<bool TUseRealEse>
bool TestRAStoreImpl<TUseRealEse>::TestCleanup()
{
    if (SkipEse()) { return true; }

    utContext_->Cleanup();
    return true;
}

void TestRAStore::EmptyStoreHasNoState()
{
    infrastructureUtility_->VerifyStoreIsEmpty();
}

void TestRAStore::InsertIntoEmptyStoreSucceeds()
{
    auto error = infrastructureUtility_->PerformInsertOperation(3);
    Verify::IsTrue(error.IsSuccess(), wformatString("Expected op to succeed {0}", error));

    infrastructureUtility_->VerifyStoreValue(3);
}

void TestRAStore::MultipleInsertForSameKeyFails()
{
    infrastructureUtility_->PerformInsertOperation(4);

    auto actual = infrastructureUtility_->PerformInsertOperation(3);
    Verify::AreEqual(ErrorCodeValue::StoreWriteConflict, actual.ReadValue(), L"Insert+Insert");

    infrastructureUtility_->VerifyStoreValue(4);
}

void TestRAStore::DeleteForExistingKeyPasses()
{
    infrastructureUtility_->PerformInsertOperation(3);

    auto error = infrastructureUtility_->PerformStoreOperation(OperationType::Delete, nullptr);
    Verify::IsTrue(error.IsSuccess(), L"Delete must succeed");

    infrastructureUtility_->VerifyStoreIsEmpty();
}

void TestRAStore::DeleteForNonExistantKeyFails()
{
    auto actual = infrastructureUtility_->PerformStoreOperation(OperationType::Delete, nullptr);
    Verify::AreEqual(ErrorCodeValue::StoreRecordNotFound, actual.ReadValue(), L"Delete+Delete");

    infrastructureUtility_->VerifyStoreIsEmpty();
}

void TestRAStore::UpdateForExistingKeyUpdates()
{
    infrastructureUtility_->PerformInsertOperation(3);

    auto error = infrastructureUtility_->PerformStoreOperation(
        OperationType::Update,
        infrastructureUtility_->CreateEntity(4, 0).get());
    Verify::IsTrue(error.IsSuccess(), L"update must succeed");

    infrastructureUtility_->VerifyStoreValue(4);
}

void TestRAStore::UpdateForNonExistingKeyFails()
{
    auto actual = infrastructureUtility_->PerformStoreOperation(
        OperationType::Update,
        infrastructureUtility_->CreateEntity(4, 0).get());

    Verify::AreEqual(ErrorCodeValue::StoreRecordNotFound, actual.ReadValue(), L"Update");

    infrastructureUtility_->VerifyStoreIsEmpty();
}

namespace Unit
{

namespace TestRAStoreSuite_InMemoryStore
{
struct Cases : TestRAStoreImpl<false>
{
    void Test_EmptyStoreHasNoState();
    void Test_InsertIntoEmptyStoreSucceeds();
    void Test_MultipleInsertForSameKeyFails();
    void Test_DeleteForNonExistantKeyFails();
    void Test_DeleteForExistingKeyPasses();
    void Test_UpdateForExistingKeyUpdates();
    void Test_UpdateForNonExistingKeyFails();
};

void Cases::Test_EmptyStoreHasNoState()
{
    if (!SkipEse()) { EmptyStoreHasNoState(); }
}
void Cases::Test_InsertIntoEmptyStoreSucceeds()
{
    if (!SkipEse()) { InsertIntoEmptyStoreSucceeds(); }
}
void Cases::Test_MultipleInsertForSameKeyFails()
{
    if (!SkipEse()) { MultipleInsertForSameKeyFails(); }
}
void Cases::Test_DeleteForNonExistantKeyFails()
{
    if (!SkipEse()) { DeleteForNonExistantKeyFails(); }
}
void Cases::Test_DeleteForExistingKeyPasses()
{
    if (!SkipEse()) { DeleteForExistingKeyPasses(); }
}
void Cases::Test_UpdateForExistingKeyUpdates()
{
    if (!SkipEse()) { UpdateForExistingKeyUpdates(); }
}
void Cases::Test_UpdateForNonExistingKeyFails()
{
    if (!SkipEse()) { UpdateForNonExistingKeyFails(); }
}

static const boost::ut::suite<"Unit/TestRAStoreSuite_InMemoryStore"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestRAStoreSuite_InMemoryStore/Test_EmptyStoreHasNoState"_test = [] { Cases().Test_EmptyStoreHasNoState(); };
    "Unit/TestRAStoreSuite_InMemoryStore/Test_InsertIntoEmptyStoreSucceeds"_test = [] { Cases().Test_InsertIntoEmptyStoreSucceeds(); };
    "Unit/TestRAStoreSuite_InMemoryStore/Test_MultipleInsertForSameKeyFails"_test = [] { Cases().Test_MultipleInsertForSameKeyFails(); };
    "Unit/TestRAStoreSuite_InMemoryStore/Test_DeleteForNonExistantKeyFails"_test = [] { Cases().Test_DeleteForNonExistantKeyFails(); };
    "Unit/TestRAStoreSuite_InMemoryStore/Test_DeleteForExistingKeyPasses"_test = [] { Cases().Test_DeleteForExistingKeyPasses(); };
    "Unit/TestRAStoreSuite_InMemoryStore/Test_UpdateForExistingKeyUpdates"_test = [] { Cases().Test_UpdateForExistingKeyUpdates(); };
    "Unit/TestRAStoreSuite_InMemoryStore/Test_UpdateForNonExistingKeyFails"_test = [] { Cases().Test_UpdateForNonExistingKeyFails(); };
};
}

}

//
// TSLocalStore depends on KtlLoggerNode, which has several other
// dependencies like a fabric data root and a fabric node config.
// KtlLoggerNode must be added to Test.Utility.UnitTestContext.cpp
// before it will work in this unit test. The tests below
// will be skipped when TStore is enabled.
//
// RocksDB also not longer exists on Linux.
//
#if !defined(PLATFORM_UNIX)
namespace Functional
{

namespace TestRAStoreSuite_RealEseStore
{
struct Cases : TestRAStoreImpl<true>
{
    void Test_EmptyStoreHasNoState();
    void Test_InsertIntoEmptyStoreSucceeds();
    void Test_MultipleInsertForSameKeyFails();
    void Test_DeleteForNonExistantKeyFails();
    void Test_DeleteForExistingKeyPasses();
    void Test_UpdateForExistingKeyUpdates();
    void Test_UpdateForNonExistingKeyFails();
};

void Cases::Test_EmptyStoreHasNoState()
{
    if (!SkipEse()) { EmptyStoreHasNoState(); }
}
void Cases::Test_InsertIntoEmptyStoreSucceeds()
{
    if (!SkipEse()) { InsertIntoEmptyStoreSucceeds(); }
}
void Cases::Test_MultipleInsertForSameKeyFails()
{
    if (!SkipEse()) { MultipleInsertForSameKeyFails(); }
}
void Cases::Test_DeleteForNonExistantKeyFails()
{
    if (!SkipEse()) { DeleteForNonExistantKeyFails(); }
}
void Cases::Test_DeleteForExistingKeyPasses()
{
    if (!SkipEse()) { DeleteForExistingKeyPasses(); }
}
void Cases::Test_UpdateForExistingKeyUpdates()
{
    if (!SkipEse()) { UpdateForExistingKeyUpdates(); }
}
void Cases::Test_UpdateForNonExistingKeyFails()
{
    if (!SkipEse()) { UpdateForNonExistingKeyFails(); }
}

static const boost::ut::suite<"Functional/TestRAStoreSuite_RealEseStore"> tests = []
{
    using boost::ut::operator""_test;
    "Functional/TestRAStoreSuite_RealEseStore/Test_EmptyStoreHasNoState"_test = [] { Cases().Test_EmptyStoreHasNoState(); };
    "Functional/TestRAStoreSuite_RealEseStore/Test_InsertIntoEmptyStoreSucceeds"_test = [] { Cases().Test_InsertIntoEmptyStoreSucceeds(); };
    "Functional/TestRAStoreSuite_RealEseStore/Test_MultipleInsertForSameKeyFails"_test = [] { Cases().Test_MultipleInsertForSameKeyFails(); };
    "Functional/TestRAStoreSuite_RealEseStore/Test_DeleteForNonExistantKeyFails"_test = [] { Cases().Test_DeleteForNonExistantKeyFails(); };
    "Functional/TestRAStoreSuite_RealEseStore/Test_DeleteForExistingKeyPasses"_test = [] { Cases().Test_DeleteForExistingKeyPasses(); };
    "Functional/TestRAStoreSuite_RealEseStore/Test_UpdateForExistingKeyUpdates"_test = [] { Cases().Test_UpdateForExistingKeyUpdates(); };
    "Functional/TestRAStoreSuite_RealEseStore/Test_UpdateForNonExistingKeyFails"_test = [] { Cases().Test_UpdateForNonExistingKeyFails(); };
};
}

}
#endif
