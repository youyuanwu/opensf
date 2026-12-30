// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define VERSIONEDITEM_TAG 'mtIV'

namespace Data
{
   namespace TStore
   {
      class MetadataTable;
      class FileMetadata;

      template<typename TValue>
      class VersionedItem : public KObject<VersionedItem<TValue>>, public KShared<VersionedItem<TValue>>
      {
         K_FORCE_SHARED_WITH_INHERITANCE(VersionedItem);

      public:

         virtual std::uint32_t GetFileId() const
         {
            return fileId_;
         }

         virtual void SetFileId(/* [in] */ std::uint32_t value)
         {
            fileId_ = value;
         }

         virtual bool IsInMemory() const
         {
            return (valueOffset_ & VersionedItem<TValue>::IsInMemoryFlag) == VersionedItem<TValue>::IsInMemoryFlag;
         }

         virtual void SetIsInMemory(/* [in] */ bool value)
         {
            if (value) { valueOffset_.fetch_or(IsInMemoryFlag); }
            else { valueOffset_.fetch_and(~IsInMemoryFlag); }
         }

         std::int64_t GetVersionSequenceNumber() const
         {
            return versionSequenceNumber_;
         }

         void SetVersionSequenceNumber(/* [in] */ std::int64_t value)
         {
            versionSequenceNumber_ = value;
         }

         virtual std::int32_t GetValueSize() const
         {
            return valueSize_;
         }

         virtual void SetValueSize(/* [in] */ std::int32_t valueSize)
         {
            valueSize_ = valueSize;
         }

         virtual std::uint64_t GetValueChecksum() const
         {
            return valueChecksum_;
         }

         virtual void SetValueChecksum(/* [in] */ std::uint64_t checksum)
         {
            valueChecksum_ = checksum;
         }

         virtual bool GetInUse() const
         {
            return (valueOffset_ & VersionedItem<TValue>::InUseFlag) == VersionedItem<TValue>::InUseFlag;
         }

         virtual void SetInUse(/* [in] */ bool value)
         {
            if (value) { valueOffset_.fetch_or(InUseFlag); }
            else { valueOffset_.fetch_and(~InUseFlag); }
         }

         virtual bool GetLockBit()
         {
            return (valueOffset_ & VersionedItem<TValue>::LockFlag) == VersionedItem<TValue>::LockFlag;
         }

         virtual void SetLockBit(/* [in] */ bool value)
         {
            if (!value)
            {
               valueOffset_.fetch_and(~LockFlag);
               return;
            }
            auto offset = valueOffset_.load();
            do
            {
               while (offset & LockFlag) { offset = valueOffset_.load(); }
            } while (!valueOffset_.compare_exchange_weak(offset, offset | LockFlag));
         }

         virtual std::int64_t GetOffset() const
         {
            return (valueOffset_ & (~VersionedItem<TValue>::MetadataMask));
         }

         virtual void SetOffset(/* [in] */ std::int64_t value, /* [in] */ StoreTraceComponent & traceComponent)
         {
            ASSERT_IFNOT((value & MetadataMask) == 0, "{0}: Offset exceeds 61 bits", traceComponent.AssertTag);

            auto offset = valueOffset_.load();
            while (!valueOffset_.compare_exchange_weak(offset, (offset & MetadataMask) | value)) {}
         }

         virtual void AcquireLock()
         {
            // if sweep is not enabled
            SetLockBit(true);
         }

         virtual void ReleaseLock(StoreTraceComponent & traceComponent)
         {
            if ((valueOffset_ & VersionedItem::LockFlag) == 0i64) // already unlocked
            {
               ASSERT_IFNOT(false, "{0}: It is not valid to unset the lock bit when it is already unset.", traceComponent.AssertTag);
            }

            SetLockBit(false);
         }

         virtual ktl::Awaitable<TValue> GetValueAsync(
            /* [in] */ MetadataTable& metadataTable,
            /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueSerializer,
            /* [in] */ ReadMode readMode,
            /* [in] */ StoreTraceComponent & traceComponent,
            /* [in] */ ktl::CancellationToken const & cancellationToken)
         {
            static_cast<void>(cancellationToken);
            MetadataTable::SPtr metadataTableSPtr = &metadataTable;
            bool loadValueFromDisk = false;

            StoreTraceComponent::SPtr traceComponentSPtr = &traceComponent;

            if (readMode == ReadMode::Off)
            {
                // Since we don't care about values for ReadMode::Off, it is OK to not take a lock
                co_return this->GetValue();
            }

            // Check if value needs to be loaded from the disk.
            {
               this->AcquireLock();

               KFinally([&]
               {
                  this->ReleaseLock(*traceComponentSPtr);
               });

               if (this->IsInMemory() == false)
               {
                  loadValueFromDisk = true;
               }
               else
               {
                  this->SetInUse(true);

                  // Always call set and get within the lock - if TValue is a shared ptr its access should be protected.
                  co_return this->GetValue();
               }
            }

            // load it from disk
            TValue value = co_await MetadataManager::ReadValueAsync<TValue>(*metadataTableSPtr, *this, valueSerializer);

            // Acquire lock before setting the flags

            if (readMode == ReadMode::CacheResult)
            {
                this->AcquireLock();

                KFinally([&]
                {
                    this->ReleaseLock(*traceComponentSPtr);
                });

                // Always call set and get within the lock - if TValue is a shared ptr its access should be protected.
                this->SetValue(value);

                // Update in memory after setting value
                this->SetIsInMemory(true);

                // Set in use only after updating the value
                this->SetInUse(true);
            }

            co_return value;
         }

         virtual ktl::Awaitable<TValue> GetValueAsync(
            /* [in] */ FileMetadata& fileMetadata,
            /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueSerializer,
            /* [in] */ ReadMode readMode,
            /* [in] */ StoreTraceComponent & traceComponent,
            /* [in] */ ktl::CancellationToken const & cancellationToken)
         {
            static_cast<void>(cancellationToken);
            FileMetadata::SPtr fileMetadataSPtr = &fileMetadata;
            bool loadValueFromDisk = false;

            StoreTraceComponent::SPtr traceComponentSPtr = &traceComponent;

            if (readMode == ReadMode::Off)
            {
                // Since we don't care about values for ReadMode::Off, it is OK to not take a lock
                co_return this->GetValue();
            }

            // Check if value needs to be loaded.
            {
               this->AcquireLock();

               KFinally([&]
               {
                  this->ReleaseLock(*traceComponentSPtr);
               });

               if (this->IsInMemory() == false)
               {
                  loadValueFromDisk = true;
               }
               else
               {
                  // Always call set and get within the lock - if TValue is a shared ptr its access should be protected.
                  co_return this->GetValue();
               }
            }

            // load it from disk
            TValue value = co_await MetadataManager::ReadValueAsync<TValue>(*fileMetadataSPtr, *this, valueSerializer);

            if (readMode == ReadMode::CacheResult)
            {
                // Acquire lock before setting the flags
                this->AcquireLock();

                KFinally([&]
                {
                    this->ReleaseLock(*traceComponentSPtr);
                });

                // Always call set and get within the lock - if TValue is a shared ptr its access should be protected.
                this->SetValue(value);

                // Update in memory after setting value
                this->SetIsInMemory(true);

                // Set in use only after updating the value
                this->SetInUse(true);
            }

            co_return value;
         }

         virtual RecordKind GetRecordKind() const = 0;
         virtual TValue GetValue() const = 0;
         virtual void SetValue(/* [in] */ const TValue& value) = 0;
         virtual void UnSetValue() = 0;

      protected:
         std::atomic<std::int64_t> valueOffset_ = 0;
         std::int64_t          versionSequenceNumber_ = 0;

         std::uint32_t     fileId_ = 0;
         std::int32_t      valueSize_ = -1;
         std::uint64_t    valueChecksum_ = 0;

      private:
         static const std::int64_t IsInMemoryFlag = 1LL << 63;  // Most significant bit
         static const std::int64_t InUseFlag = 1LL << 62;     // Most significant second bit
         static const std::int64_t LockFlag = 1LL << 61; // Most significant third bit
         static const std::int64_t MetadataMask = VersionedItem<TValue>::IsInMemoryFlag | VersionedItem<TValue>::InUseFlag | VersionedItem<TValue>::LockFlag;
      };

      template <typename TValue>
      VersionedItem<TValue>::VersionedItem()
      {
      }

      template <typename TValue>
      VersionedItem<TValue>::~VersionedItem()
      {
      }
   }
}
