// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "StoreTestTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

#define ALLOC_TAG 'sbTP'

namespace TStoreTests
{
    using namespace ktl;

    class RecoveryStoreComponentTest
    {
    public:
        RecoveryStoreComponentTest()
        {
            ktl::StatusCode status = KtlSystem::Initialize(false, &ktlSystem_);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            ktlSystem_->SetStrictAllocationChecks(true);
        }

        ~RecoveryStoreComponentTest()
        {
            ktlSystem_->Shutdown();
        }

        KAllocator& GetAllocator()
        {
            return ktlSystem_->NonPagedAllocator();
        }
        
        StoreTraceComponent::SPtr CreateTraceComponent()
        {
            KGuid guid;
            guid.CreateNew();
            ::FABRIC_REPLICA_ID replicaId = 1;
            int stateProviderId = 1;
            
            StoreTraceComponent::SPtr traceComponent = nullptr;
            ktl::StatusCode status = StoreTraceComponent::Create(guid, replicaId, stateProviderId, GetAllocator(), traceComponent);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            return traceComponent;
        }

        KString::SPtr GetWorkingDirectory()
        {
            KString::SPtr workingDirectorySPtr;

#if !defined(PLATFORM_UNIX)
            ktl::StatusCode status = KString::Create(workingDirectorySPtr, GetAllocator(), L"\\??\\");
#else
            ktl::StatusCode status = KString::Create(workingDirectorySPtr, GetAllocator(), L"");
#endif
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            auto const currentDirectory = Common::Directory::GetCurrentDirectory();

            bool concatSuccess = workingDirectorySPtr->Concat(currentDirectory.c_str());
            CODING_ERROR_ASSERT(concatSuccess);

            return workingDirectorySPtr;
        }

        KString::SPtr CreateFileString(/* [in] */ KStringView const & name)
        {
            KString::SPtr fileName = GetWorkingDirectory();

            bool concatSuccess = fileName->Concat(Common::Path::GetPathSeparatorWstr().c_str());
            CODING_ERROR_ASSERT(concatSuccess);

            concatSuccess = fileName->Concat(name);
            CODING_ERROR_ASSERT(concatSuccess);

            return fileName.RawPtr();
        }

        KSharedPtr<IEnumerator<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>>> GetEnumerator(
           /* [in] */ KSharedArray<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>> const & items)
        {
           KSharedPtr<ArrayKeyVersionedItemEnumerator<int, std::uint32_t>> arrayEnumeratorSPtr = nullptr;
           ktl::StatusCode status = ArrayKeyVersionedItemEnumerator<int, std::uint32_t>::Create(items, GetAllocator(), arrayEnumeratorSPtr);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           KSharedPtr<IEnumerator<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>>> enumeratorSPtr =
              static_cast<IEnumerator<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>> *>(arrayEnumeratorSPtr.RawPtr());

           CODING_ERROR_ASSERT(enumeratorSPtr != nullptr);
           return enumeratorSPtr;
        }

        void CreateRecoveryStoreComponent(
            /* [in] */ MetadataTable & metadataTable,
            /* [out] */ RecoveryStoreComponent<int, std::uint32_t>::SPtr & result)
        {
            auto workingDirectorySPtr = GetWorkingDirectory();
            auto traceId = CreateTraceComponent();
            
            IntComparer::SPtr keyComparerSPtr;
            IntComparer::Create(GetAllocator(), keyComparerSPtr);

            TestStateSerializer<int>::SPtr keySerializerSPtr;
            TestStateSerializer<int>::Create(GetAllocator(), keySerializerSPtr);

            ktl::StatusCode status = RecoveryStoreComponent<int, std::uint32_t>::Create(
                metadataTable,
                *workingDirectorySPtr,
                *traceId,
                *(keyComparerSPtr.DownCast<IComparer<int>>()),
                *keySerializerSPtr,
                false,
                GetAllocator(),
                result);
            Diagnostics::Validate(ktl::status::succeeded(status));
        }

        KSharedPtr<KSharedArray<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>>> GenerateCheckpointData(
            /* [in] */ std::uint32_t count,
            /* [in] */ std::uint32_t keySeedStart = 0,
            /* [in] */ std::uint32_t sequenceNumberStart = 0)
        {
            KSharedPtr<KSharedArray<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>>> itemsArray =
                _new(TEST_TAG, GetAllocator()) KSharedArray<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>>();

            for (std::uint32_t i = 0; i < count; i++)
            {
                int key = i + keySeedStart;
                std::int64_t sequenceNumber = i + sequenceNumberStart;

                InsertedVersionedItem<std::uint32_t>::SPtr valueSPtr = nullptr;
                ktl::StatusCode status = InsertedVersionedItem<std::uint32_t>::Create(GetAllocator(), valueSPtr);
                CODING_ERROR_ASSERT(ktl::status::succeeded(status));

                valueSPtr->SetValue(static_cast<std::uint32_t>(sequenceNumber));
                valueSPtr->SetValueSize(sizeof(std::uint32_t));
                valueSPtr->SetVersionSequenceNumber(sequenceNumber);
                KSharedPtr<VersionedItem<std::uint32_t>> item(&(*valueSPtr));

                KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>> pair(key, item);
                itemsArray->Append(pair);
            }

            return itemsArray;
        }

        ktl::Awaitable<CheckpointFile::SPtr> CreateCheckpointFileAsync(
            /* [in] */ KStringView & filename,
            /* [in] */ std::uint32_t fileId,
            /* [in] */ std::uint32_t numItems,
            /* [in] */ std::uint32_t keySeedStart = 0,
            /* [in] */ std::uint32_t sequenceNumberStart = 0)
        {
            KString::SPtr filepath = CreateFileString(filename);
            
            auto traceId = CreateTraceComponent();

            TestStateSerializer<int>::SPtr keySerializerSPtr;
            TestStateSerializer<int>::Create(GetAllocator(), keySerializerSPtr);

            TestStateSerializer<std::uint32_t>::SPtr valueSerializerSPtr;
            TestStateSerializer<std::uint32_t>::Create(GetAllocator(), valueSerializerSPtr);
            
            KSharedPtr<KSharedArray<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>>> checkpointFileData = GenerateCheckpointData(numItems, keySeedStart, sequenceNumberStart);
            KSharedPtr<KSharedArray<KeyValuePair<int, KSharedPtr<VersionedItem<std::uint32_t>>>> const> items = checkpointFileData.RawPtr();

            StorePerformanceCountersSPtr perfCounters = nullptr;
            auto checkpointFileSPtr = co_await CheckpointFile::CreateAsync<int, std::uint32_t>(
                fileId, 
                *filepath, 
                *(GetEnumerator(*items)),
                *keySerializerSPtr,
                *valueSerializerSPtr,
                1,
                GetAllocator(),
                *traceId,
                perfCounters,
                true);
            co_return checkpointFileSPtr;
         }

    private:
        KtlSystem* ktlSystem_;
#pragma region test functions
    public:
        ktl::Awaitable<void> Recover_EmptyMetadataTable_ShouldSucceed_Test()
        {
            MetadataTable::SPtr metadataTableSPtr;
            MetadataTable::Create(GetAllocator(), metadataTableSPtr);
            RecoveryStoreComponent<int, std::uint32_t>::SPtr recoveryStoreComponentSPtr;
            CreateRecoveryStoreComponent(*metadataTableSPtr, recoveryStoreComponentSPtr);
            co_await recoveryStoreComponentSPtr->RecoverAsync(CancellationToken::None);
            co_await metadataTableSPtr->CloseAsync();
            co_return;
        }

        ktl::Awaitable<void> Recover_MetadataTableOneEntry_OneKey_ShouldSucceed_Test()
        {
            KString::SPtr checkpointFileName;
            KString::Create(checkpointFileName, GetAllocator(), L"Recover_MetadataTableOneEntry_OneKey_ShouldSucceed_Checkpoint.txt");

            // Create checkpoint file and immediately close since recovery will re-open it
            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*checkpointFileName, 1, 1);
            co_await checkpointFileSPtr->CloseAsync();

            MetadataTable::SPtr metadataTableSPtr;
            MetadataTable::Create(GetAllocator(), metadataTableSPtr);

            FileMetadata::SPtr fileMetadataSPtr;
            FileMetadata::Create(1, *checkpointFileName, 1, 1, 1, 0, true, GetAllocator(), *CreateTraceComponent(), fileMetadataSPtr);

            MetadataManager::AddFile(*(metadataTableSPtr->Table), 1, *fileMetadataSPtr);

            RecoveryStoreComponent<int, std::uint32_t>::SPtr recoveryStoreComponentSPtr;
            CreateRecoveryStoreComponent(*metadataTableSPtr, recoveryStoreComponentSPtr);

            co_await recoveryStoreComponentSPtr->RecoverAsync(CancellationToken::None);

            co_await metadataTableSPtr->CloseAsync();
            co_return;
        }

        ktl::Awaitable<void> Recover_MetadataTableOneEntry_1000Keys_ShouldSucceed_Test()
        {
            KString::SPtr checkpointFileName;
            KString::Create(checkpointFileName, GetAllocator(), L"Recover_MetadataTableOneEntry_1000Keys_ShouldSucceed_Checkpoint.txt");

            // Create checkpoint file and immediately close since recovery will re-open it
            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*checkpointFileName, 1, 1000);
            co_await checkpointFileSPtr->CloseAsync();

            MetadataTable::SPtr metadataTableSPtr;
            MetadataTable::Create(GetAllocator(), metadataTableSPtr);

            FileMetadata::SPtr fileMetadataSPtr;
            FileMetadata::Create(1, *checkpointFileName, 1000, 1000, 1, 0, true, GetAllocator(), *CreateTraceComponent(), fileMetadataSPtr);

            MetadataManager::AddFile(*(metadataTableSPtr->Table), 1, *fileMetadataSPtr);

            RecoveryStoreComponent<int, std::uint32_t>::SPtr recoveryStoreComponentSPtr;
            CreateRecoveryStoreComponent(*metadataTableSPtr, recoveryStoreComponentSPtr);

            co_await recoveryStoreComponentSPtr->RecoverAsync(CancellationToken::None);

            co_await metadataTableSPtr->CloseAsync();
            co_return;
        }

        ktl::Awaitable<void> Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed_Test()
        {
            KString::SPtr checkpoint1FileName;
            KString::Create(checkpoint1FileName, GetAllocator(), L"Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed_1");

            KString::SPtr checkpoint2FileName;
            KString::Create(checkpoint2FileName, GetAllocator(), L"Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed_2");

            // Create checkpoint file and immediately close since recovery will re-open it
            auto checkpointFile1SPtr = co_await CreateCheckpointFileAsync(*checkpoint1FileName, 1, 100, 0, 0);
            co_await checkpointFile1SPtr->CloseAsync();
            auto checkpointFile2SPtr = co_await CreateCheckpointFileAsync(*checkpoint2FileName, 2, 100, 0, 100); // Same keys, newer sequence numbers
            co_await checkpointFile2SPtr->CloseAsync();

            MetadataTable::SPtr metadataTableSPtr;
            MetadataTable::Create(GetAllocator(), metadataTableSPtr);

            FileMetadata::SPtr file1MetadataSPtr;
            FileMetadata::Create(1, *checkpoint1FileName, 100, 100, 1, 0, true, GetAllocator(), *CreateTraceComponent(), file1MetadataSPtr);

            FileMetadata::SPtr file2MetadataSPtr;
            FileMetadata::Create(2, *checkpoint2FileName, 100, 100, 2, 0, true, GetAllocator(), *CreateTraceComponent(), file2MetadataSPtr);

            MetadataManager::AddFile(*(metadataTableSPtr->Table), 1, *file1MetadataSPtr);
            MetadataManager::AddFile(*(metadataTableSPtr->Table), 2, *file2MetadataSPtr);

            RecoveryStoreComponent<int, std::uint32_t>::SPtr recoveryStoreComponentSPtr;
            CreateRecoveryStoreComponent(*metadataTableSPtr, recoveryStoreComponentSPtr);

            co_await recoveryStoreComponentSPtr->RecoverAsync(CancellationToken::None);

            co_await metadataTableSPtr->CloseAsync();
            co_return;
        }

        ktl::Awaitable<void> Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed_Test()
        {
            KString::SPtr checkpoint1FileName;
            KString::Create(checkpoint1FileName, GetAllocator(), L"Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed_1");

            KString::SPtr checkpoint2FileName;
            KString::Create(checkpoint2FileName, GetAllocator(), L"Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed_2");

            // Create checkpoint file and immediately close since recovery will re-open it
            auto checkpointFile1SPtr = co_await CreateCheckpointFileAsync(*checkpoint1FileName, 1, 100, 0, 100);
            co_await checkpointFile1SPtr->CloseAsync();
            auto checkpointFile2SPtr = co_await CreateCheckpointFileAsync(*checkpoint2FileName, 2, 100, 0, 0); // Same keys, older sequence numbers
            co_await checkpointFile2SPtr->CloseAsync();

            MetadataTable::SPtr metadataTableSPtr;
            MetadataTable::Create(GetAllocator(), metadataTableSPtr);

            FileMetadata::SPtr file1MetadataSPtr;
            FileMetadata::Create(1, *checkpoint1FileName, 100, 100, 1, 0, true, GetAllocator(), *CreateTraceComponent(), file1MetadataSPtr);

            FileMetadata::SPtr file2MetadataSPtr;
            FileMetadata::Create(2, *checkpoint2FileName, 100, 100, 2, 0, true, GetAllocator(), *CreateTraceComponent(), file2MetadataSPtr);

            MetadataManager::AddFile(*(metadataTableSPtr->Table), 1, *file1MetadataSPtr);
            MetadataManager::AddFile(*(metadataTableSPtr->Table), 2, *file2MetadataSPtr);

            RecoveryStoreComponent<int, std::uint32_t>::SPtr recoveryStoreComponentSPtr;
            CreateRecoveryStoreComponent(*metadataTableSPtr, recoveryStoreComponentSPtr);

            co_await recoveryStoreComponentSPtr->RecoverAsync(CancellationToken::None);

            co_await metadataTableSPtr->CloseAsync();
            co_return;
        }

        ktl::Awaitable<void> Enumerate_MetadataTableSingleEntry_100Keys_ShouldSucceed_Test()
        {
            KString::SPtr checkpointFileName;
            KString::Create(checkpointFileName, GetAllocator(), L"Enumerate_MetadataTableSingleEntry_ShouldSucceed");

            // Create checkpoint file and immediately close since recovery will re-open it
            constexpr std::uint32_t itemCount = 100;
            constexpr std::uint32_t firstValue = 1000;
            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*checkpointFileName, 1, itemCount, 0, firstValue);
            co_await checkpointFileSPtr->CloseAsync();
            checkpointFileSPtr = nullptr;

            MetadataTable::SPtr metadataTableSPtr;
            MetadataTable::Create(GetAllocator(), metadataTableSPtr);

            FileMetadata::SPtr fileMetadataSPtr;
            FileMetadata::Create(1, *checkpointFileName, itemCount, itemCount, 1, 0, true, GetAllocator(), *CreateTraceComponent(), fileMetadataSPtr);

            MetadataManager::AddFile(*(metadataTableSPtr->Table), 1, *fileMetadataSPtr);

            RecoveryStoreComponent<int, std::uint32_t>::SPtr recoveryStoreComponentSPtr;
            CreateRecoveryStoreComponent(*metadataTableSPtr, recoveryStoreComponentSPtr);

            co_await recoveryStoreComponentSPtr->RecoverAsync(CancellationToken::None);

            auto enumeratorSPtr = recoveryStoreComponentSPtr->GetEnumerable();
            TestStateSerializer<std::uint32_t>::SPtr serializer;
            auto status = TestStateSerializer<std::uint32_t>::Create(GetAllocator(), serializer);
            expect(ktl::status::succeeded(status)) << fatal;

            std::uint32_t count = 0;
            while (enumeratorSPtr->MoveNext())
            {
                auto current = enumeratorSPtr->Current();
                expect(current.Key == static_cast<int>(count)) << fatal;
                auto value = co_await MetadataManager::ReadValueAsync(*metadataTableSPtr, *current.Value, *serializer);
                expect(value == firstValue + count) << fatal;
                count++;
            }
            expect(count == itemCount) << fatal;

            co_await metadataTableSPtr->CloseAsync();
            co_return;
        }
    #pragma endregion
    };

    namespace RecoveryStoreComponentTestSuite
    {
    struct Cases : RecoveryStoreComponentTest
    {
        void Recover_EmptyMetadataTable_ShouldSucceed();
        void Recover_MetadataTableOneEntry_OneKey_ShouldSucceed();
        void Recover_MetadataTableOneEntry_1000Keys_ShouldSucceed();
        void Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed();
        void Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed();
        void Enumerate_MetadataTableSingleEntry_100Keys_ShouldSucceed();
    };

    void Cases::Recover_EmptyMetadataTable_ShouldSucceed()
    {
        SyncAwait(Recover_EmptyMetadataTable_ShouldSucceed_Test());
    }

    void Cases::Recover_MetadataTableOneEntry_OneKey_ShouldSucceed()
    {
        SyncAwait(Recover_MetadataTableOneEntry_OneKey_ShouldSucceed_Test());
    }

    void Cases::Recover_MetadataTableOneEntry_1000Keys_ShouldSucceed()
    {
        SyncAwait(Recover_MetadataTableOneEntry_1000Keys_ShouldSucceed_Test());
    }

    void Cases::Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed()
    {
        SyncAwait(Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed_Test());
    }

    void Cases::Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed()
    {
        SyncAwait(Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed_Test());
    }

    void Cases::Enumerate_MetadataTableSingleEntry_100Keys_ShouldSucceed()
    {
        SyncAwait(Enumerate_MetadataTableSingleEntry_100Keys_ShouldSucceed_Test());
    }

    static const boost::ut::suite<"RecoveryStoreComponentTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "RecoveryStoreComponentTestSuite/Recover_EmptyMetadataTable_ShouldSucceed"_test = [] { Cases().Recover_EmptyMetadataTable_ShouldSucceed(); };
        "RecoveryStoreComponentTestSuite/Recover_MetadataTableOneEntry_OneKey_ShouldSucceed"_test = [] { Cases().Recover_MetadataTableOneEntry_OneKey_ShouldSucceed(); };
        "RecoveryStoreComponentTestSuite/Recover_MetadataTableOneEntry_1000Keys_ShouldSucceed"_test = [] { Cases().Recover_MetadataTableOneEntry_1000Keys_ShouldSucceed(); };
        "RecoveryStoreComponentTestSuite/Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed"_test = [] { Cases().Recover_MetadataTableTwoEntries_SecondEntryReplacesFirst_ShouldSucceed(); };
        "RecoveryStoreComponentTestSuite/Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed"_test = [] { Cases().Recover_MetadataTableTwoEntries_SecondEntryDoesNotReplaceFirst_ShouldSucceed(); };
        "RecoveryStoreComponentTestSuite/Enumerate_MetadataTableSingleEntry_100Keys_ShouldSucceed"_test = [] { Cases().Enumerate_MetadataTableSingleEntry_100Keys_ShouldSucceed(); };
    };
    }
}
