// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/CommonConfig.h"
#include "testcommon/ProviderTestTypes.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace TransactionalReplicatorTests
{
    using namespace Common;
    using namespace ktl;
    using namespace Data;
    using namespace TxnReplicator;
    using namespace TxnReplicator::TestCommon;
    using namespace Data::Utilities;

    class TestStateProviderTests
    {
        CommonConfig commonConfig; // load the config object as its needed for the tracing to work

    public:
        void Test_UndoOperationData(
            /* [in] */ KString const & value,
            /* [in] */ FABRIC_SEQUENCE_NUMBER version,
            /* [in] */ KAllocator & allocator);

    private:
        KtlSystem * underlyingSystem_;

    private:
        KtlSystem * CreateKtlSystem()
        {
            KtlSystem* underlyingSystem;
            ktl::StatusCode status = KtlSystem::Initialize(false, &underlyingSystem);

            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            underlyingSystem->SetStrictAllocationChecks(true);

            return underlyingSystem;
        }
    };

    void TestStateProviderTests::Test_UndoOperationData(
        /* [in] */ KString const & value,
        /* [in] */ FABRIC_SEQUENCE_NUMBER version,
        /* [in] */ KAllocator & allocator)
    {
        ktl::StatusCode status;

        KGuid partitionId; 
        partitionId.CreateNew();

        PartitionedReplicaId::SPtr pid = PartitionedReplicaId::Create(partitionId, 7, allocator);

        // Serialize the undoperationdata.
        TestStateProvider::UndoOperationData::CSPtr undoOperationData;
        status = TestStateProvider::UndoOperationData::Create(*pid, value, version, allocator, undoOperationData);
        expect(ktl::status::succeeded(status)) << fatal;

        // Deserialize
        OperationData const * operationData = dynamic_cast<OperationData const *>(undoOperationData.RawPtr());

        TestStateProvider::UndoOperationData::CSPtr outputOperationData;
        status = TestStateProvider::UndoOperationData::Create(*pid, operationData, allocator, outputOperationData);
        expect(ktl::status::succeeded(status)) << fatal;

        expect(outputOperationData->Value->Compare(value) == 0) << fatal;
        expect(version == outputOperationData->Version) << fatal;
    }

    namespace TestStateProviderTestSuite
    {
    struct Cases : TestStateProviderTests
    {
        void Undo_Empty_0_SUCCess();
        void Undo_NotEmoty_10000_SUCCess();
        void Undo_Large_MAX_SUCCess();
    };

    void Cases::Undo_Empty_0_SUCCess()
    {
        KtlSystem* underlyingSystem;
        ktl::StatusCode status = KtlSystem::Initialize(false, &underlyingSystem);
        CODING_ERROR_ASSERT(ktl::status::succeeded(status));
        underlyingSystem->SetStrictAllocationChecks(true);

        KFinally([&] { KtlSystem::Shutdown(); });
        {
            KAllocator& allocator = underlyingSystem->PagedAllocator();

            KString::SPtr inputString;
            status = KString::Create(inputString, allocator, L"");
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            Test_UndoOperationData(*inputString, 0, allocator);
        }
    }

    void Cases::Undo_NotEmoty_10000_SUCCess()
    {
        KtlSystem* underlyingSystem;
        ktl::StatusCode status = KtlSystem::Initialize(false, &underlyingSystem);
        CODING_ERROR_ASSERT(ktl::status::succeeded(status));
        underlyingSystem->SetStrictAllocationChecks(true);

        KFinally([&] { KtlSystem::Shutdown(); });
        {
            KAllocator& allocator = underlyingSystem->PagedAllocator();

            KString::SPtr inputString;
            status = KString::Create(
                inputString, 
                allocator, 
                L"I am a happy undo operation data. I am mischievous and proud of it");
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            Test_UndoOperationData(*inputString, 10000, allocator);
        }
    }

    void Cases::Undo_Large_MAX_SUCCess()
    {
        KtlSystem* underlyingSystem;
        ktl::StatusCode status = KtlSystem::Initialize(false, &underlyingSystem);
        CODING_ERROR_ASSERT(ktl::status::succeeded(status));
        underlyingSystem->SetStrictAllocationChecks(true);

        KFinally([&] { KtlSystem::Shutdown(); });
        {
            KAllocator& allocator = underlyingSystem->PagedAllocator();

            KString::SPtr inputString;
            status = KString::Create(
                inputString,
                allocator,
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will." // 113 chars.
                L"One who pretends to know, never will. One who pretends to know, never will. One who pretends to know, never will."); // *39.
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            Test_UndoOperationData(*inputString, INT64_MAX, allocator);
        }
    }

    static const boost::ut::suite<"TestStateProviderTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestStateProviderTestSuite/Undo_Empty_0_SUCCess"_test = [] { Cases().Undo_Empty_0_SUCCess(); };
        "TestStateProviderTestSuite/Undo_NotEmoty_10000_SUCCess"_test = [] { Cases().Undo_NotEmoty_10000_SUCCess(); };
        "TestStateProviderTestSuite/Undo_Large_MAX_SUCCess"_test = [] { Cases().Undo_Large_MAX_SUCCess(); };
    };
    }
}
