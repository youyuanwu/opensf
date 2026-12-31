// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "StoreTestTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;

#define TEST_TAG 'gtST'
namespace TStoreTests
{
    class CheckpointFileComprehensiveTest
    {
    public:
        CheckpointFileComprehensiveTest()
        {
            ktl::StatusCode status = KtlSystem::Initialize(false, &ktlSystem_);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));
            ktlSystem_->SetStrictAllocationChecks(true);
        }

        ~CheckpointFileComprehensiveTest()
        {
            // Adding a short delay as a temporary workaround for an assert in 
            // KtlSystem::Initialize that is sometimes hit in Linux debug builds
            ktlSystem_->Shutdown();
        }

        KAllocator& GetAllocator()
        {
            return ktlSystem_->NonPagedAllocator();
        }

        Common::Random GetRandom()
        {
            auto seed = Common::Stopwatch::Now().Ticks;
            Common::Random random(static_cast<int>(seed));
            std::cout << "Random seed (use this seed to reproduce test failures): " << seed << std::endl;
            return random;
        }

        KString::SPtr CreateFileString(/* [in] */ KStringView const & name, /* [in] */ KAllocator & allocator)
        {
            KString::SPtr fileName;

            auto const currentDirectory = Common::Directory::GetCurrentDirectory();

#if !defined(PLATFORM_UNIX)
            ktl::StatusCode status = KString::Create(fileName, allocator, L"\\??\\");
#else
            ktl::StatusCode status = KString::Create(fileName, allocator, L"");
#endif
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            bool concatSuccess = fileName->Concat(currentDirectory.c_str());
            CODING_ERROR_ASSERT(concatSuccess);

            concatSuccess = fileName->Concat(Common::Path::GetPathSeparatorWstr().c_str());
            CODING_ERROR_ASSERT(concatSuccess);

            concatSuccess = fileName->Concat(name);
            CODING_ERROR_ASSERT(concatSuccess);

            return fileName.RawPtr();
        }

        KBufferSerializer::SPtr CreateBufferSerializer()
        {
            KBufferSerializer::SPtr valueSerializerSPtr;
            auto status = KBufferSerializer::Create(GetAllocator(), valueSerializerSPtr);
            CODING_ERROR_ASSERT(ktl::status::succeeded(status));

            return valueSerializerSPtr;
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

        bool BufferEquals(/* [in] */ std::uint32_t size, /* [in] */ KBuffer::SPtr const & one, /* [in] */ KBuffer::SPtr const & two)
        {
            if (one == nullptr || two == nullptr)
            {
                return one == two;
            }

            auto oneBytes = static_cast<std::byte *>(one->GetBuffer());
            auto twoBytes = static_cast<std::byte *>(two->GetBuffer());

            for (std::uint32_t i = 0; i < size; i++)
            {
                if (oneBytes[i] != twoBytes[i])
                {
                    return false;
                }
            }
            return true;
        }

        KBuffer::SPtr CreateBuffer(/* [in] */ std::uint32_t size, /* [in] */ std::uint8_t storeValue=0)
        {
            KBuffer::SPtr bufferSPtr = nullptr;
            KBuffer::Create(size, bufferSPtr, GetAllocator());
            auto buffer = static_cast<std::byte*>(bufferSPtr->GetBuffer());
            for (std::uint32_t i = 0; i < size; i++)
            {
                buffer[i] = std::byte{storeValue};
            }
            return bufferSPtr;
        }

        KBuffer::SPtr CreateRandomBuffer(/* [in] */ std::uint32_t size, /* [in] */ Common::Random random)
        {
            KBuffer::SPtr bufferSPtr = nullptr;
            KBuffer::Create(size, bufferSPtr, GetAllocator());
            std::byte* buffer = static_cast<std::byte*>(bufferSPtr->GetBuffer());
            for (std::uint32_t i = 0; i < size; i++)
            {
                buffer[i] = static_cast<std::byte>(random.Next(UCHAR_MAX));
            }
            return bufferSPtr;
        }
        
        KSharedArray<KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>>::SPtr CreateEmptyArray()
        {
            KSharedArray<KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>>::SPtr resultSPtr =
                _new(TEST_TAG, GetAllocator()) KSharedArray<KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>>();
            return resultSPtr;
        }

        VersionedItem<KBuffer::SPtr>::SPtr CreateInsertedVersionedItem(
            /* [in] */ KBuffer::SPtr const & valueBufferSPtr,
            /* [in] */ std::uint32_t valueSize,
            /* [in] */ std::uint32_t versionSequenceNumber = -1)
        {
            InsertedVersionedItem<KBuffer::SPtr>::SPtr itemSPtr;
            InsertedVersionedItem<KBuffer::SPtr>::Create(GetAllocator(), itemSPtr);

            itemSPtr->InitializeOnApply(versionSequenceNumber, valueBufferSPtr);
            itemSPtr->SetValueSize(valueSize);

            return itemSPtr.DownCast<VersionedItem<KBuffer::SPtr>>();
        }

        VersionedItem<KBuffer::SPtr>::SPtr CreateDeletedVersionedItem(/* [in] */ std::uint32_t versionSequenceNumber = -1)
        {
            DeletedVersionedItem<KBuffer::SPtr>::SPtr itemSPtr;
            DeletedVersionedItem<KBuffer::SPtr>::Create(GetAllocator(), itemSPtr);
            itemSPtr->InitializeOnApply(versionSequenceNumber);
            return itemSPtr.DownCast<VersionedItem<KBuffer::SPtr>>();
        }

        KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr> MakeKeyValuePair(/* [in] */ KBuffer::SPtr const & key, /* [in] */ VersionedItem<KBuffer::SPtr>::SPtr value)
        {
            return KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>(key, value);
        }

        KSharedArray<KBuffer::SPtr>::SPtr CreateKeysArrayFromItems(/* [in] */ KSharedArray<KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>>::SPtr const & items)
        {
            KSharedArray<KBuffer::SPtr>::SPtr keysSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<KBuffer::SPtr>();

            for (std::uint32_t i = 0; i < items->Count(); i++)
            {
                keysSPtr->Append((*items)[i].Key);
            }
           
            return keysSPtr;
        }

        ktl::Awaitable<KSharedArray<KeyData<KBuffer::SPtr, KBuffer::SPtr>::SPtr>::SPtr> ReadItemsFromEnumeratorAsync(/* [in] */ KeyCheckpointFileAsyncEnumerator<KBuffer::SPtr, KBuffer::SPtr>::SPtr const & enumeratorSPtr)
        {
            KSharedArray<KeyData<KBuffer::SPtr, KBuffer::SPtr>::SPtr>::SPtr resultSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<KeyData<KBuffer::SPtr, KBuffer::SPtr>::SPtr>();
            while (co_await enumeratorSPtr->MoveNextAsync(CancellationToken::None))
            {
                resultSPtr->Append(enumeratorSPtr->GetCurrent());
            }

            co_return resultSPtr;
        }

#pragma region Checkpoint File Utilities

        KSharedPtr<IEnumerator<KeyValuePair<KBuffer::SPtr, KSharedPtr<VersionedItem<KBuffer::SPtr>>>>> GetEnumerator(
           /* [in] */ KSharedArray<KeyValuePair<KSharedPtr<KBuffer>, KSharedPtr<VersionedItem<KSharedPtr<KBuffer>>>>> const & items)
        {
           KSharedPtr<ArrayKeyVersionedItemEnumerator<KBuffer::SPtr, KBuffer::SPtr>> arrayEnumeratorSPtr = nullptr;
           ktl::StatusCode status = ArrayKeyVersionedItemEnumerator<KBuffer::SPtr, KBuffer::SPtr>::Create(items, GetAllocator(), arrayEnumeratorSPtr);
           CODING_ERROR_ASSERT(ktl::status::succeeded(status));

           KSharedPtr<IEnumerator<KeyValuePair<KBuffer::SPtr, KSharedPtr<VersionedItem<KBuffer::SPtr>>>>> enumeratorSPtr = 
              static_cast<IEnumerator<KeyValuePair<KBuffer::SPtr, KSharedPtr<VersionedItem<KBuffer::SPtr>>>> *>(arrayEnumeratorSPtr.RawPtr());

           CODING_ERROR_ASSERT(enumeratorSPtr != nullptr);
           return enumeratorSPtr;
        }

        ktl::Awaitable<CheckpointFile::SPtr> CreateCheckpointFileAsync(
           /* [in] */ KStringView & filepath,
           /* [in] */ KSharedArray<KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>>::SPtr const & items,
           /* [in] */ std::uint32_t fileId = 1)
        {
           auto bufferSerializerSPtr = CreateBufferSerializer();
           StorePerformanceCountersSPtr perfCounters = nullptr;
           co_return co_await CheckpointFile::CreateAsync<KBuffer::SPtr, KBuffer::SPtr>(
              fileId,
              filepath,
              *GetEnumerator(*items),
              *bufferSerializerSPtr,
              *bufferSerializerSPtr,
              1,
              GetAllocator(),
              *CreateTraceComponent(),
              perfCounters,
              true);
        }

        ktl::Awaitable<CheckpointFile::SPtr> OpenCheckpointFileAsync(/* [in] */ KStringView const & filepath)
        {
            KStringView path = const_cast<KStringView &>(filepath);
            co_return co_await CheckpointFile::OpenAsync(
                path,
                *CreateTraceComponent(),
                GetAllocator(),
                true
            );
        }

        ktl::Awaitable<void> CleanupCheckpointFileAsync(/* [in] */ CheckpointFile::SPtr const & checkpointFileSPtr)
        {
            co_await checkpointFileSPtr->CloseAsync();
            auto keyCheckpointNameSPtr = checkpointFileSPtr->KeyCheckpointFileNameSPtr;
            auto valueCheckpointNameSPtr = checkpointFileSPtr->ValueCheckpointFileNameSPtr;
            Common::File::Delete(checkpointFileSPtr->KeyCheckpointFileNameSPtr->operator wchar_t const *());
            Common::File::Delete(checkpointFileSPtr->ValueCheckpointFileNameSPtr->operator wchar_t const *());
            co_return;
        }
#pragma endregion

        ktl::Awaitable<void> CheckpointCreateAndOpenTestAsync(/* [in] */ KStringView const & filename, /* [in] */ std::uint32_t numItems, /* [in] */ std::uint32_t keySize, /* [in] */ std::uint32_t valueSize)
        {
            std::uint32_t fileId = 7;
            std::uint32_t versionSequenceNumber = 87;

            auto testKeySPtr = CreateBuffer(keySize, UCHAR_MAX);
            auto testValueSPtr = CreateBuffer(valueSize);

            auto filepathSPtr = CreateFileString(filename, GetAllocator());
            auto bufferSerializerSPtr = CreateBufferSerializer();
            
            auto itemsSPtr = CreateEmptyArray();
            for (std::uint32_t i = 0; i < numItems; i++)
            {
                auto key = testKeySPtr;
                auto insertedItem = CreateInsertedVersionedItem(testValueSPtr, 0, versionSequenceNumber);
                itemsSPtr->Append(MakeKeyValuePair(key, insertedItem));
            }

            auto createdCheckpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, fileId);
            
            ASSERT_IFNOT(createdCheckpointFileSPtr->KeyCount == numItems, "Checkpoint file should have {0} keys", numItems);
            ASSERT_IFNOT(createdCheckpointFileSPtr->ValueCount == numItems, "Checkpoint file should have {0} values", numItems);

            for (std::uint32_t i = 0; i < itemsSPtr->Count(); i++)
            {
                auto item = (*itemsSPtr)[i];
                auto result = co_await createdCheckpointFileSPtr->ReadValueAsync<KBuffer::SPtr>(*item.Value, *bufferSerializerSPtr);
                ASSERT_IFNOT(BufferEquals(valueSize, item.Value->GetValue(), result), "CheckpointFile failed to read the result from disk");
            }
            co_await createdCheckpointFileSPtr->CloseAsync();

            auto openedCheckpointFileSPtr = co_await OpenCheckpointFileAsync(*filepathSPtr);

            ASSERT_IFNOT(openedCheckpointFileSPtr->KeyCount == numItems, "Checkpoint file should {0} keys", numItems);
            ASSERT_IFNOT(openedCheckpointFileSPtr->ValueCount == numItems, "Checkpoint file should {0} values", numItems);
            ASSERT_IFNOT(openedCheckpointFileSPtr->DeletedKeyCount == 0, "Checkpoint file should have no deleted keys");

            auto enumeratorSPtr = openedCheckpointFileSPtr->GetAsyncEnumerator<KBuffer::SPtr, KBuffer::SPtr>(*bufferSerializerSPtr);
            while (co_await enumeratorSPtr->MoveNextAsync(CancellationToken::None))
            {
                auto keyResult = enumeratorSPtr->GetCurrent()->Key;
                auto expectedKeyEnumerableSPtr = CreateKeysArrayFromItems(itemsSPtr);
                CODING_ERROR_ASSERT(expectedKeyEnumerableSPtr->Count() == numItems);

                bool isKeySuccess = false;
                for (std::uint32_t i = 0; i < expectedKeyEnumerableSPtr->Count(); i++)
                {
                    auto key = (*expectedKeyEnumerableSPtr)[i];
                    isKeySuccess = BufferEquals(keySize, key, keyResult);
                    if (isKeySuccess) 
                    {
                        break;
                    }
                }
                ASSERT_IFNOT(isKeySuccess, "CheckpointFile failed to read the result from disk");

                ASSERT_IFNOT(enumeratorSPtr->GetCurrent()->Value->GetVersionSequenceNumber() == versionSequenceNumber, "Expected version sequence number {0}", versionSequenceNumber);
                ASSERT_IFNOT(enumeratorSPtr->GetCurrent()->Value->GetFileId() == fileId, "Expected file ID to be {0}", fileId);

                auto result = co_await openedCheckpointFileSPtr->ReadValueAsync<KBuffer::SPtr>(*enumeratorSPtr->GetCurrent()->Value, *bufferSerializerSPtr);
                ASSERT_IFNOT(BufferEquals(valueSize, testValueSPtr, result), "CheckpointFile failed to read the result from disk");
            }

            co_await enumeratorSPtr->CloseAsync();

            co_await CleanupCheckpointFileAsync(openedCheckpointFileSPtr);
            co_return;
        }

        ktl::Awaitable<void> ValidateCheckpointFileAsync(
            /* [in] */ KStringView const & filepath,
            /* [in] */ KSharedArray<KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>>::SPtr const & itemsSPtr,
            /* [in] */ KSharedArray<std::uint32_t>::SPtr const & keySizesSPtr,
            /* [in] */ KSharedArray<std::uint32_t>::SPtr const & valueSizesSPtr)
        {
            auto bufferSerializerSPtr = CreateBufferSerializer();
            auto checkpointFileSPtr = co_await OpenCheckpointFileAsync(filepath);

            for (std::uint32_t i = 0; i < itemsSPtr->Count(); i++)
            {
                auto item = (*itemsSPtr)[i];
                if (item.Value->GetRecordKind() != RecordKind::DeletedVersion)
                {
                    KBuffer::SPtr result = co_await checkpointFileSPtr->ReadValueAsync<KBuffer::SPtr>(*item.Value, *bufferSerializerSPtr);
                    ASSERT_IFNOT(BufferEquals((*valueSizesSPtr)[i], item.Value->GetValue(), result), "CheckpointFile failed to read the result from disk after Open");
                }
            }
                
            auto enumeratorSPtr = checkpointFileSPtr->GetAsyncEnumerator<KBuffer::SPtr, KBuffer::SPtr>(*bufferSerializerSPtr);
            auto readItemsSPtr = co_await ReadItemsFromEnumeratorAsync(enumeratorSPtr);

            for (std::uint32_t j = 0; j < readItemsSPtr->Count(); j++)
            {
                auto expectedItem = (*itemsSPtr)[j];
                auto actualItemSPtr = (*readItemsSPtr)[j];
                CODING_ERROR_ASSERT(BufferEquals((*keySizesSPtr)[j], expectedItem.Key, actualItemSPtr->Key));
                CODING_ERROR_ASSERT(expectedItem.Value->GetRecordKind() == actualItemSPtr->Value->GetRecordKind());
                CODING_ERROR_ASSERT(expectedItem.Value->GetVersionSequenceNumber() == actualItemSPtr->Value->GetVersionSequenceNumber());

                if (expectedItem.Value->GetRecordKind() != RecordKind::DeletedVersion)
                {
                    CODING_ERROR_ASSERT(expectedItem.Value->GetOffset() == expectedItem.Value->GetOffset());
                    CODING_ERROR_ASSERT(expectedItem.Value->GetValueSize() == expectedItem.Value->GetValueSize());
                    CODING_ERROR_ASSERT(expectedItem.Value->GetValueChecksum() == expectedItem.Value->GetValueChecksum());

                    KBuffer::SPtr actualValue = co_await checkpointFileSPtr->ReadValueAsync<KBuffer::SPtr>(
                        *actualItemSPtr->Value,
                        *bufferSerializerSPtr);
                    CODING_ERROR_ASSERT(BufferEquals((*valueSizesSPtr)[j], expectedItem.Value->GetValue(), actualValue));
                }
            }

            co_await enumeratorSPtr->CloseAsync();

            co_await CleanupCheckpointFileAsync(checkpointFileSPtr);
            co_return;
        }

    private:
        KtlSystem* ktlSystem_;

#pragma region test functions
    public:
        ktl::Awaitable<void> OneCheckpoint_NoItems_ShouldSucceed_Test()
        {
       
            auto itemsSPtr = CreateEmptyArray();
            KStringView filename = L"OneCheckpoint_NoItems_ShouldSucceed";
            auto filepath = CreateFileString(filename, GetAllocator());

            auto createdCheckpointFileSPtr = co_await CreateCheckpointFileAsync(*filepath, itemsSPtr);
            ASSERT_IFNOT(Common::File::Exists(createdCheckpointFileSPtr->KeyCheckpointFileNameSPtr->operator wchar_t const *()), "Key checkpoint file does not exist");
            ASSERT_IFNOT(Common::File::Exists(createdCheckpointFileSPtr->ValueCheckpointFileNameSPtr->operator wchar_t const *()), "Value checkpoint file does not exist");
            ASSERT_IFNOT(createdCheckpointFileSPtr->KeyCount == 0, "Empty checkpoint should have no keys");
            ASSERT_IFNOT(createdCheckpointFileSPtr->ValueCount == 0, "Empty checkpoint should have no values");
            co_await createdCheckpointFileSPtr->CloseAsync();

            auto openedCheckpointFileSPtr = co_await OpenCheckpointFileAsync(*filepath);
            auto enumeratorSPtr = openedCheckpointFileSPtr->GetAsyncEnumerator<KBuffer::SPtr, KBuffer::SPtr>(*CreateBufferSerializer());
            ASSERT_IFNOT(co_await enumeratorSPtr->MoveNextAsync(CancellationToken::None) == false, "Enumerator should not have any values");
            co_await enumeratorSPtr->CloseAsync();
        
            co_await CleanupCheckpointFileAsync(openedCheckpointFileSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_OneInsertedItemSmallerThanSingleBlock_ShouldSucceed_Test()
        {
            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = (1024 * 4) - 10;
            std::uint32_t serializerOverhead = 4;

            auto keySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + keyMetadataSize + blockChecksumSize);
            auto valueSize = expectedBlockSize;
        
            KStringView filename = L"Checkpoint_OneInsertedItemSmallerThanSingleBlock_ShouldSucceed";
            co_await CheckpointCreateAndOpenTestAsync(filename, 1, keySize, valueSize);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_OneInsertedItemLargerThanSingleBlock_ShouldSucceed_Test()
        {
            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = (1024 * 4) + 10;
            std::uint32_t serializerOverhead = 4;

            auto keySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + keyMetadataSize + blockChecksumSize);
            auto valueSize = expectedBlockSize;
        
            KStringView filename = L"Checkpoint_OneInsertedItemLargerThanSingleBlock_ShouldSucceed";
            co_await CheckpointCreateAndOpenTestAsync(filename, 1, keySize, valueSize);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_OneInsertedItemExactlyOneBlock_ShouldSucceed_Test()
        {
            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = (1024 * 4);
            std::uint32_t serializerOverhead = 4;

            auto keySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + keyMetadataSize + blockChecksumSize);
            auto valueSize = expectedBlockSize;
        
            KStringView filename = L"Checkpoint_OneInsertedItemExactlyOneBlock_ShouldSucceed";
            co_await CheckpointCreateAndOpenTestAsync(filename, 1, keySize, valueSize);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_OneInsertedItemExactlyTwoBlocks_ShouldSucceed_Test()
        {
            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = (1024 * 4) * 2;
            std::uint32_t serializerOverhead = 4;

            auto keySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + keyMetadataSize + blockChecksumSize);
            auto valueSize = expectedBlockSize;
        
            KStringView filename = L"Checkpoint_OneInsertedItemExactlyTwoBlocks_ShouldSucceed";
            co_await CheckpointCreateAndOpenTestAsync(filename, 1, keySize, valueSize);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_OneInsertedItemLargerThanTwoBlocks_ShouldSucceed_Test()
        {
            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = ((1024 * 4) * 2) + 10;
            std::uint32_t serializerOverhead = 4;

            auto keySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + keyMetadataSize + blockChecksumSize);
            auto valueSize = expectedBlockSize;
        
            KStringView filename = L"Checkpoint_OneInsertedItemLargerThanTwoBlocks_ShouldSucceed";
            co_await CheckpointCreateAndOpenTestAsync(filename, 1, keySize, valueSize);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_TwoInsertedItemsExactlyTwoBlocks_ShouldSucceed_Test()
        {
            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = (1024 * 4) * 2;
            std::uint32_t serializerOverhead = 4;

            auto keySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + keyMetadataSize + blockChecksumSize);
            auto valueSize = expectedBlockSize;
        
            KStringView filename = L"Checkpoint_TwoInsertedItemsExactlyTwoBlocks_ShouldSucceed";
            co_await CheckpointCreateAndOpenTestAsync(filename, 2, keySize, valueSize);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_ManyInsertedItemsExactlyTwoBlocks_ShouldSucceed_Test()
        {
            std::uint32_t numItems = 10; // TODO: Managed has this at 512, but it takes way too long right now

            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = (1024 * 4) * 2;
            std::uint32_t serializerOverhead = 4;

            auto keySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + keyMetadataSize + blockChecksumSize);
            auto valueSize = expectedBlockSize;
        
            KStringView filename = L"Checkpoint_ManyInsertedItemsExactlyTwoBlocks_ShouldSucceed";
            co_await CheckpointCreateAndOpenTestAsync(filename, numItems, keySize, valueSize);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeAndNoStraddlingBoundaries_ShouldSucceed_Test()
        {
            std::uint32_t keyMetadataSize = 40;
            std::uint32_t blockChecksumSize = 8;
            std::uint32_t expectedBlockSize = 1024;
            std::uint32_t serializerOverhead = 4;

            auto firstKeySize = expectedBlockSize - (KeyChunkMetadata::Size + serializerOverhead + blockChecksumSize + keyMetadataSize);
            auto otherKeySize = expectedBlockSize - (serializerOverhead + keyMetadataSize);

            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();

            for (std::uint8_t count = 0; count < 64; count++)
            {
                auto keySize = (count % 4 == 0) ? firstKeySize : otherKeySize;
                auto key = CreateBuffer(keySize, count);

                auto valueBufferSPtr = CreateBuffer(1020);
                auto value = CreateInsertedVersionedItem(valueBufferSPtr, 1024);
            
                keySizesSPtr->Append(keySize);
                valueSizesSPtr->Append(1020);
                itemsSPtr->Append(MakeKeyValuePair(key, value));
            }
        
            KStringView filename = L"Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeAndNoStraddlingBoundaries_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            ASSERT_IFNOT(checkpointFileSPtr->KeyBlockHandleSPtr->Size == (64 / 4) * (4 * 1024), "Value section should have expanded to exactly 4k aligned");
            co_await checkpointFileSPtr->CloseAsync();

            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeButStraddle_ShouldSucceed_Test()
        {
            std::uint32_t keySize = 3 * 1024;

            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();

            for (std::uint8_t count = 0; count < 20; count++)
            {
                auto key = CreateBuffer(keySize, count);
                auto valueBufferSPtr = CreateBuffer(1020);
                auto value = CreateInsertedVersionedItem(valueBufferSPtr, 1024);
            
                keySizesSPtr->Append(keySize);
                valueSizesSPtr->Append(1020);
                itemsSPtr->Append(MakeKeyValuePair(key, value));
            }
        
            KStringView filename = L"Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeButStraddle_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            ASSERT_IFNOT(checkpointFileSPtr->KeyBlockHandleSPtr->Size == (20) * (4 * 1024), "Value section should have expanded to exactly 4k aligned");
            co_await checkpointFileSPtr->CloseAsync();

            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_KeysWithIndvidualRecordsBiggerThanBlockSize_ShouldSucceed_Test()
        {
            std::uint32_t keySize = 5 * 1024;

            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();

            for (std::uint8_t count = 0; count < 20; count++)
            {
                auto key = CreateBuffer(keySize, count);
                auto valueBufferSPtr = CreateBuffer(1020);
                auto value = CreateInsertedVersionedItem(valueBufferSPtr, 1024);
            
                keySizesSPtr->Append(keySize);
                valueSizesSPtr->Append(1020);
                itemsSPtr->Append(MakeKeyValuePair(key, value));
            }
        
            KStringView filename = L"Checkpoint_KeysWithIndividualRecordsBiggerThanBlockSize_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            ASSERT_IFNOT(checkpointFileSPtr->KeyBlockHandleSPtr->Size == (20 * 2) * (4 * 1024), "Value section should have expanded to exactly 4k aligned");
            co_await checkpointFileSPtr->CloseAsync();

            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_KeysWithRandomSizes_ShouldSucceed_Test()
        {
            auto random = GetRandom();

            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();

            for (std::uint32_t count = 0; count < 50; count++)
            {
                auto keySize = random.Next(16, 5 * 1024);
                auto key = CreateRandomBuffer(keySize, random);

                auto valueBufferSPtr = CreateBuffer(1020);

                VersionedItem<KBuffer::SPtr>::SPtr value;
                if (count % 10 == 0)
                {
                    value = CreateDeletedVersionedItem();
                }
                else
                {
                    value = CreateInsertedVersionedItem(valueBufferSPtr, 1024);
                }
            
                keySizesSPtr->Append(keySize);
                valueSizesSPtr->Append(1020);
                itemsSPtr->Append(MakeKeyValuePair(key, value));
            }
        
            KStringView filename = L"Checkpoint_KeysWithRandomSizes_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            co_await checkpointFileSPtr->CloseAsync();
            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_KeysAndValuesWithRandomSizes_ShouldSucceed_Test()
        {
            auto random = GetRandom();

            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();

            for (std::uint32_t count = 0; count < 50; count++)
            {
                auto keySize = random.Next(16, 5 * 1024);
                auto key = CreateRandomBuffer(keySize, random);

                VersionedItem<KBuffer::SPtr>::SPtr value;
                if (count % 10 == 0)
                {
                    value = CreateDeletedVersionedItem();
                    valueSizesSPtr->Append(0);
                }
                else
                { 
                    // Values must be at least 1 byte big because serializer fails for empty buffers
                    auto valueSize = random.Next(1, 12 * 1024);
                    auto valueBufferSPtr = CreateRandomBuffer(valueSize, random);
                    value = CreateInsertedVersionedItem(valueBufferSPtr, 1024);
                    valueSizesSPtr->Append(valueSize);
                }
            
                keySizesSPtr->Append(keySize);
                itemsSPtr->Append(MakeKeyValuePair(key, value));
            }
        
            KStringView filename = L"Checkpoint_KeysAndValuesWithRandomSizes_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            co_await checkpointFileSPtr->CloseAsync();
            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_ValuesThatOverflow64KOnResize_ShouldSucceed_Test()
        {
            auto random = GetRandom();

            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
        
            // Create the first item
            auto firstKey = CreateRandomBuffer(16, random);
            auto firstValue = CreateInsertedVersionedItem(CreateRandomBuffer(1 * 1024, random), 0);
            keySizesSPtr->Append(16);
            valueSizesSPtr->Append(1 * 1024);
            itemsSPtr->Append(MakeKeyValuePair(firstKey, firstValue));

            // Create the second item
            auto secondKey = CreateRandomBuffer(16, random);
            auto secondValue = CreateInsertedVersionedItem(CreateRandomBuffer(60 * 1024, random), 0);
            keySizesSPtr->Append(16);
            valueSizesSPtr->Append(60 * 1024);
            itemsSPtr->Append(MakeKeyValuePair(secondKey, secondValue));
        
            KStringView filename = L"Checkpoint_CreateValuesThatOverflow64KOnResize_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            co_await checkpointFileSPtr->CloseAsync();
            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_ValuesThatOverflow32KOnResize_ShouldSucceed_Test()
        {
            auto random = GetRandom();

            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
        
            // Create the first item
            auto firstKey = CreateRandomBuffer(16, random);
            auto firstValue = CreateInsertedVersionedItem(CreateRandomBuffer(1 * 1024, random), 0);
            keySizesSPtr->Append(16);
            valueSizesSPtr->Append(1 * 1024);
            itemsSPtr->Append(MakeKeyValuePair(firstKey, firstValue));

            // Create the second item
            auto secondKey = CreateRandomBuffer(16, random);
            auto secondValue = CreateInsertedVersionedItem(CreateRandomBuffer(30 * 1024, random), 0);
            keySizesSPtr->Append(16);
            valueSizesSPtr->Append(6 * 1024);
            itemsSPtr->Append(MakeKeyValuePair(secondKey, secondValue));
        
            KStringView filename = L"Checkpoint_CreateValuesThatOverflow32KOnResize_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            co_await checkpointFileSPtr->CloseAsync();
            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_InconsistentValueSerialization_ShouldSucceed_Test()
        {
            auto itemsSPtr = CreateEmptyArray();
            KSharedArray<std::uint32_t>::SPtr keySizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
            KSharedArray<std::uint32_t>::SPtr valueSizesSPtr = _new(TEST_TAG, GetAllocator()) KSharedArray<std::uint32_t>();
        
            // 2K but claims to be bigger (3K)
            std::uint32_t firstValueSize = (2 * 1024) - sizeof(std::uint32_t);
            auto firstKey = CreateBuffer(16);
            auto firstValue = CreateInsertedVersionedItem(CreateBuffer(firstValueSize), 3 * 1024);
            keySizesSPtr->Append(16);
            valueSizesSPtr->Append(firstValueSize);
            itemsSPtr->Append(MakeKeyValuePair(firstKey, firstValue));
        
            // 1K but claims to be smaller (16 bytes)
            std::uint32_t secondValueSize = (1 * 1024) - sizeof(std::uint32_t);
            auto secondKey = CreateBuffer(16);
            auto secondValue = CreateInsertedVersionedItem(CreateBuffer(secondValueSize), 16);
            keySizesSPtr->Append(16);
            valueSizesSPtr->Append(secondValueSize);
            itemsSPtr->Append(MakeKeyValuePair(secondKey, secondValue));

            // 5K but claims to be smaller (16 bytes)
            std::uint32_t thirdValueSize = (1 * 1024) - sizeof(std::uint32_t);
            auto thirdKey = CreateBuffer(16);
            auto thirdValue = CreateInsertedVersionedItem(CreateBuffer(thirdValueSize), 16);
            keySizesSPtr->Append(16);
            valueSizesSPtr->Append(thirdValueSize);
            itemsSPtr->Append(MakeKeyValuePair(thirdKey, thirdValue));

            KStringView filename = L"Checkpoint_InconsistenValueSerialization_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            auto checkpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, 1);
            co_await checkpointFileSPtr->CloseAsync();
            co_await ValidateCheckpointFileAsync(*filepathSPtr, itemsSPtr, keySizesSPtr, valueSizesSPtr);
            co_return;
        }

        ktl::Awaitable<void> Checkpoint_OneSmallDeletedItem_ReadAsync_ShouldFail_Test()
        {
            std::uint32_t fileId = 7;
            KStringView filename = L"Checkpoint_OneSmallDeletedItem_ShouldSucceed";
            auto filepathSPtr = CreateFileString(filename, GetAllocator());

            KBuffer::SPtr testKey = CreateBuffer(8);
            auto bufferSerializerSPtr = CreateBufferSerializer();

            auto itemsSPtr = CreateEmptyArray();
            itemsSPtr->Append(KeyValuePair<KBuffer::SPtr, VersionedItem<KBuffer::SPtr>::SPtr>(testKey, CreateDeletedVersionedItem()));

            auto createdCheckpointFileSPtr = co_await CreateCheckpointFileAsync(*filepathSPtr, itemsSPtr, fileId);

            ASSERT_IFNOT(createdCheckpointFileSPtr->KeyCount == 1, "Checkpoint file should have 1 key");
            ASSERT_IFNOT(createdCheckpointFileSPtr->ValueCount == 0, "Checkpoint file should have no values");
            co_await createdCheckpointFileSPtr->CloseAsync();

            // Since ValueCheckpointFile::ReadValueAsync asserts (instead of throwing an exception) on deleted items, that assertion is skipped

            auto openedCheckpointFileSPtr = co_await OpenCheckpointFileAsync(*filepathSPtr);
        
            auto enumeratorSPtr = openedCheckpointFileSPtr->GetAsyncEnumerator<KBuffer::SPtr, KBuffer::SPtr>(*bufferSerializerSPtr);
            CODING_ERROR_ASSERT(co_await enumeratorSPtr->MoveNextAsync(CancellationToken::None) == true);
            CODING_ERROR_ASSERT(BufferEquals(8, testKey, enumeratorSPtr->GetCurrent()->Key));
            CODING_ERROR_ASSERT(enumeratorSPtr->GetCurrent()->Value->GetRecordKind() == RecordKind::DeletedVersion);
            CODING_ERROR_ASSERT(co_await enumeratorSPtr->MoveNextAsync(CancellationToken::None) == false);
            co_await enumeratorSPtr->CloseAsync();

            co_await CleanupCheckpointFileAsync(openedCheckpointFileSPtr);
            co_return;
        }
#pragma endregion
    };

    namespace CheckpointFileComprehensiveTestSuite
    {
    struct Cases : CheckpointFileComprehensiveTest
    {
        void OneCheckpoint_NoItems_ShouldSucceed();
        void Checkpoint_OneInsertedItemSmallerThanSingleBlock_ShouldSucceed();
        void Checkpoint_OneInsertedItemLargerThanSingleBlock_ShouldSucceed();
        void Checkpoint_OneInsertedItemExactlyOneBlock_ShouldSucceed();
        void Checkpoint_OneInsertedItemExactlyTwoBlocks_ShouldSucceed();
        void Checkpoint_OneInsertedItemLargerThanTwoBlocks_ShouldSucceed();
        void Checkpoint_TwoInsertedItemsExactlyTwoBlocks_ShouldSucceed();
        void Checkpoint_ManyInsertedItemsExactlyTwoBlocks_ShouldSucceed();
        void Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeAndNoStraddlingBoundaries_ShouldSucceed();
        void Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeButStraddle_ShouldSucceed();
        void Checkpoint_KeysWithIndvidualRecordsBiggerThanBlockSize_ShouldSucceed();
        void Checkpoint_KeysWithRandomSizes_ShouldSucceed();
        void Checkpoint_KeysAndValuesWithRandomSizes_ShouldSucceed();
        void Checkpoint_ValuesThatOverflow64KOnResize_ShouldSucceed();
        void Checkpoint_ValuesThatOverflow32KOnResize_ShouldSucceed();
        void Checkpoint_InconsistentValueSerialization_ShouldSucceed();
        void Checkpoint_OneSmallDeletedItem_ReadAsync_ShouldFail();
    };
    
    void Cases::OneCheckpoint_NoItems_ShouldSucceed()
    {
        SyncAwait(OneCheckpoint_NoItems_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_OneInsertedItemSmallerThanSingleBlock_ShouldSucceed()
    {
        SyncAwait(Checkpoint_OneInsertedItemSmallerThanSingleBlock_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_OneInsertedItemLargerThanSingleBlock_ShouldSucceed()
    {
        SyncAwait(Checkpoint_OneInsertedItemLargerThanSingleBlock_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_OneInsertedItemExactlyOneBlock_ShouldSucceed()
    {
        SyncAwait(Checkpoint_OneInsertedItemExactlyOneBlock_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_OneInsertedItemExactlyTwoBlocks_ShouldSucceed()
    {
        SyncAwait(Checkpoint_OneInsertedItemExactlyTwoBlocks_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_OneInsertedItemLargerThanTwoBlocks_ShouldSucceed()
    {
        SyncAwait(Checkpoint_OneInsertedItemLargerThanTwoBlocks_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_TwoInsertedItemsExactlyTwoBlocks_ShouldSucceed()
    {
        SyncAwait(Checkpoint_TwoInsertedItemsExactlyTwoBlocks_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_ManyInsertedItemsExactlyTwoBlocks_ShouldSucceed()
    {
        SyncAwait(Checkpoint_ManyInsertedItemsExactlyTwoBlocks_ShouldSucceed_Test());
    }
    
    void Cases::Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeAndNoStraddlingBoundaries_ShouldSucceed()
    {
        SyncAwait(Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeAndNoStraddlingBoundaries_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeButStraddle_ShouldSucceed()
    {
        SyncAwait(Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeButStraddle_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_KeysWithIndvidualRecordsBiggerThanBlockSize_ShouldSucceed()
    {
        SyncAwait(Checkpoint_KeysWithIndvidualRecordsBiggerThanBlockSize_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_KeysWithRandomSizes_ShouldSucceed()
    {
        SyncAwait(Checkpoint_KeysWithRandomSizes_ShouldSucceed_Test());
    }
    
    void Cases::Checkpoint_KeysAndValuesWithRandomSizes_ShouldSucceed()
    {
        SyncAwait(Checkpoint_KeysAndValuesWithRandomSizes_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_ValuesThatOverflow64KOnResize_ShouldSucceed()
    {
        SyncAwait(Checkpoint_ValuesThatOverflow64KOnResize_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_ValuesThatOverflow32KOnResize_ShouldSucceed()
    {
        SyncAwait(Checkpoint_ValuesThatOverflow32KOnResize_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_InconsistentValueSerialization_ShouldSucceed()
    {
        SyncAwait(Checkpoint_InconsistentValueSerialization_ShouldSucceed_Test());
    }

    void Cases::Checkpoint_OneSmallDeletedItem_ReadAsync_ShouldFail()
    {
        SyncAwait(Checkpoint_OneSmallDeletedItem_ReadAsync_ShouldFail_Test());
    }

    static const boost::ut::suite<"CheckpointFileComprehensiveTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "CheckpointFileComprehensiveTestSuite/OneCheckpoint_NoItems_ShouldSucceed"_test = [] { Cases().OneCheckpoint_NoItems_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_OneInsertedItemSmallerThanSingleBlock_ShouldSucceed"_test = [] { Cases().Checkpoint_OneInsertedItemSmallerThanSingleBlock_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_OneInsertedItemLargerThanSingleBlock_ShouldSucceed"_test = [] { Cases().Checkpoint_OneInsertedItemLargerThanSingleBlock_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_OneInsertedItemExactlyOneBlock_ShouldSucceed"_test = [] { Cases().Checkpoint_OneInsertedItemExactlyOneBlock_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_OneInsertedItemExactlyTwoBlocks_ShouldSucceed"_test = [] { Cases().Checkpoint_OneInsertedItemExactlyTwoBlocks_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_OneInsertedItemLargerThanTwoBlocks_ShouldSucceed"_test = [] { Cases().Checkpoint_OneInsertedItemLargerThanTwoBlocks_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_TwoInsertedItemsExactlyTwoBlocks_ShouldSucceed"_test = [] { Cases().Checkpoint_TwoInsertedItemsExactlyTwoBlocks_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_ManyInsertedItemsExactlyTwoBlocks_ShouldSucceed"_test = [] { Cases().Checkpoint_ManyInsertedItemsExactlyTwoBlocks_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeAndNoStraddlingBoundaries_ShouldSucceed"_test = [] { Cases().Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeAndNoStraddlingBoundaries_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeButStraddle_ShouldSucceed"_test = [] { Cases().Checkpoint_KeysWithIndividualRecordsSmallerThanBlockSizeButStraddle_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_KeysWithIndvidualRecordsBiggerThanBlockSize_ShouldSucceed"_test = [] { Cases().Checkpoint_KeysWithIndvidualRecordsBiggerThanBlockSize_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_KeysWithRandomSizes_ShouldSucceed"_test = [] { Cases().Checkpoint_KeysWithRandomSizes_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_KeysAndValuesWithRandomSizes_ShouldSucceed"_test = [] { Cases().Checkpoint_KeysAndValuesWithRandomSizes_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_ValuesThatOverflow64KOnResize_ShouldSucceed"_test = [] { Cases().Checkpoint_ValuesThatOverflow64KOnResize_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_ValuesThatOverflow32KOnResize_ShouldSucceed"_test = [] { Cases().Checkpoint_ValuesThatOverflow32KOnResize_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_InconsistentValueSerialization_ShouldSucceed"_test = [] { Cases().Checkpoint_InconsistentValueSerialization_ShouldSucceed(); };
        "CheckpointFileComprehensiveTestSuite/Checkpoint_OneSmallDeletedItem_ReadAsync_ShouldFail"_test = [] { Cases().Checkpoint_OneSmallDeletedItem_ReadAsync_ShouldFail(); };
    };
    }
    
}
