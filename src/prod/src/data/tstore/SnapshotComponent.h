// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>

#define SNAPSHOT_COMPONENT_TAG 'snCT'

namespace Data
{
    namespace TStore
    {
        // Forward declaring to break circular dependency
        template<typename TKey, typename TValue>
        class SnapshotContainer; 

        template<typename TKey, typename TValue>
        class SnapshotComponent
            : public KObject<SnapshotComponent<TKey, TValue>>
            , public KShared<SnapshotComponent<TKey, TValue>>
        {
            K_FORCE_SHARED(SnapshotComponent)
        public:
            static ktl::StatusCode Create(
                /* [in] */ SnapshotContainer<TKey, TValue> & containerSPtr,
                /* [in] */ bool isValueAReferenceType,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ StoreTraceComponent & traceComponent,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr& result)
            {
                ktl::StatusCode status;

                SPtr output = _new(SNAPSHOT_COMPONENT_TAG, allocator) SnapshotComponent(containerSPtr, isValueAReferenceType, keyComparer, traceComponent);

                if (!output)
                {
                    return STATUS_INSUFFICIENT_RESOURCES;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return status;
            }

            __declspec(property(get = get_Size)) std::int64_t Size;
            std::int64_t get_Size() const
            {
                return size_.load();
            }

            __declspec(property(get = get_Count)) std::uint32_t Count;
            std::uint32_t get_Count() const
            {
                return static_cast<std::uint32_t>(componentSPtr_->Count);
            }

            void Add(/* [in] */ TKey & key, /* [in] */ VersionedItem<TValue> & value)
            {
                KSharedPtr<VersionedItem<TValue>> valueSPtr(&value);

                // TODO: Determine whether this is actually needed
                auto updateFunc = [&](/* [in] */ TKey, /* [in] */ KSharedPtr<VersionedItem<TValue>> currentValue)
                {
                    bool shouldUpdate = currentValue->GetVersionSequenceNumber() <= valueSPtr->GetVersionSequenceNumber();
                    if (shouldUpdate)
                    {
                        if (currentValue->IsInMemory())
                        {
                            auto remaining = size_ -= currentValue->GetValueSize();
                            STORE_ASSERT(remaining >= 0, "Size {1} should not be negative", remaining);
                        }

                        return valueSPtr;
                    }

                    return currentValue;
                };

                componentSPtr_->AddOrUpdate(key, valueSPtr, updateFunc);

                if (valueSPtr->IsInMemory())
                {
                    size_ += valueSPtr->GetValueSize();
                }
            }

            KSharedPtr<VersionedItem<TValue>> Read(/* [in] */ TKey& key, /* [in] */ std::int64_t visibilityLSN) const
            {
                KSharedPtr<VersionedItem<TValue>> versionedItemSPtr = nullptr;
                bool result = componentSPtr_->TryGetValue(key, versionedItemSPtr);
                if (result)
                {
                    if (versionedItemSPtr->GetVersionSequenceNumber() <= visibilityLSN)
                    {
                        return versionedItemSPtr;
                    }
                }

                return nullptr;
            }

            ktl::Awaitable<KSharedPtr<StoreComponentReadResult<TValue>>> ReadAsync(/* [in] */ TKey & key, /* [in] */ std::int64_t visibilityLSN, /* [in] */ ReadMode readMode)
            {
                KSharedPtr<VersionedItem<TValue>> versionedItemSPtr = nullptr;
                bool result = componentSPtr_->TryGetValue(key, versionedItemSPtr);

                if (result)
                {
                    TValue value = TValue();
                    bool shouldLoadFromDisk = false;

                    {
                        versionedItemSPtr->AcquireLock();
                        KFinally([&] { versionedItemSPtr->ReleaseLock(*traceComponent_); });

                        if (versionedItemSPtr->IsInMemory())
                        {
                            value = versionedItemSPtr->GetValue();
                        }
                        else
                        {
                            shouldLoadFromDisk = true;
                        }
                    }

                    if (shouldLoadFromDisk)
                    {
                        // Get file metadata table.
                        ConcurrentDictionary<std::uint32_t, FileMetadata::SPtr>::SPtr fileMetadataTableSPtr = nullptr;

                        ConcurrentDictionary<std::int64_t, ConcurrentDictionary<std::uint32_t, FileMetadata::SPtr>::SPtr>::SPtr fileMetadataTableLsnMapSPtr;
                        fileMetadataTableLsnMapSPtr = containerSPtr_->FileMetadataTableLsnMap;
                        
                        fileMetadataTableLsnMapSPtr->TryGetValue(visibilityLSN, fileMetadataTableSPtr);

                        STORE_ASSERT(fileMetadataTableSPtr != nullptr, "File metadata table is null.");
                        STORE_ASSERT(versionedItemSPtr->GetFileId() > 0, "FileId must be positive.");

                        FileMetadata::SPtr fileMetadataSPtr = nullptr;
                        bool foundMetadata = fileMetadataTableSPtr->TryGetValue(versionedItemSPtr->GetFileId(), fileMetadataSPtr);
                        STORE_ASSERT(foundMetadata, "Failed to find file id");

                        if (versionedItemSPtr->GetRecordKind() != RecordKind::DeletedVersion && readMode == ReadMode::CacheResult)
                        {
                            versionedItemSPtr->SetInUse(true);

                            // Increment size - concurrent loads may cause overcounting
                            size_ += versionedItemSPtr->GetValueSize();
                        }

                        // Load the value into memory.
                        value = co_await versionedItemSPtr->GetValueAsync(*fileMetadataSPtr, *containerSPtr_->ValueSerializer, readMode, *traceComponent_, ktl::CancellationToken::None);
                    }

                    if (versionedItemSPtr->GetVersionSequenceNumber() <= visibilityLSN)
                    {
                        KSharedPtr<StoreComponentReadResult<TValue>> readResultSPtr = nullptr;
                        StoreComponentReadResult<TValue>::Create(versionedItemSPtr, value, this->GetThisAllocator(), readResultSPtr);
                        co_return readResultSPtr;
                    }
                }

                versionedItemSPtr = nullptr;
                KSharedPtr<StoreComponentReadResult<TValue>> readResultSPtr = nullptr;
                TValue defaultValue = TValue();
                StoreComponentReadResult<TValue>::Create(versionedItemSPtr, defaultValue, this->GetThisAllocator(), readResultSPtr);
                co_return readResultSPtr;
            }

            KSharedPtr<IFilterableEnumerator<TKey>> GetEnumerable()
            {
                KSharedPtr<IFilterableEnumerator<TKey>> enumeratorSPtr;
                auto status = ConcurrentSkipListFilterableEnumerator<TKey, KSharedPtr<VersionedItem<TValue>>>::Create(*componentSPtr_, enumeratorSPtr);
                Diagnostics::Validate(status);
                return enumeratorSPtr;
            }

        private:
           SnapshotComponent(
              /* [in] */ SnapshotContainer<TKey, TValue> & containerSPtr,
              /* [in] */ bool isValueAReferenceType,
              /* [in] */ IComparer<TKey> & keyComparer,
              /* [in] */ StoreTraceComponent & traceComponent)
              : isValueAReferenceType_(isValueAReferenceType),
              containerSPtr_(&containerSPtr),
              componentSPtr_(nullptr),
              size_(0),
              traceComponent_(&traceComponent)
           {
              KSharedPtr<IComparer<TKey>> keyComparerSPtr = &keyComparer;
              ktl::StatusCode status = ConcurrentSkipList<TKey, KSharedPtr<VersionedItem<TValue>>>::Create(keyComparerSPtr, this->GetThisAllocator(), componentSPtr_);
              Diagnostics::Validate(status);
           }
            
            KSharedPtr<SnapshotContainer<TKey, TValue>> containerSPtr_;
            KSharedPtr<ConcurrentSkipList<TKey, KSharedPtr<VersionedItem<TValue>>>> componentSPtr_;
            bool isValueAReferenceType_;
            std::atomic<std::int64_t> size_;

            StoreTraceComponent::SPtr traceComponent_;
        };
        
        template <typename TKey, typename TValue>
        SnapshotComponent<TKey, TValue>::~SnapshotComponent()
        {
            containerSPtr_ = nullptr;
            componentSPtr_ = nullptr;
        }
    }
}
