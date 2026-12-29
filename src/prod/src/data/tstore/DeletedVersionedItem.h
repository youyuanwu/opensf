// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data 
{
    namespace TStore
    {
        template<typename TValue>
        class DeletedVersionedItem : public VersionedItem<TValue>
        {
            K_FORCE_SHARED(DeletedVersionedItem)

        public:
            static ktl::StatusCode Create(
                KAllocator & allocator,
                SPtr & result)
            {
                result = _new(VERSIONEDITEM_TAG, allocator) DeletedVersionedItem();

                if (!result)
                {
                    return STATUS_INSUFFICIENT_RESOURCES;
                }

                if (!ktl::status::succeeded(result->Status()))
                {
                    return std::move(result)->Status();
                }

                return STATUS_SUCCESS;
            }

            void Initialize()
            {
                this->versionSequenceNumber_ = 0;
            }

            void InitializeOnApply(std::int64_t versionSequenceNumber)
            {
                this->versionSequenceNumber_ = versionSequenceNumber;
            }

            void InitializeOnRecovery(
                std::int64_t versionSequenceNumber,
                std::uint32_t fileId)
            {
                versionSequenceNumber_ = versionSequenceNumber;
                fileId_ = fileId;
            }

            virtual RecordKind GetRecordKind() const
            {
                return RecordKind::DeletedVersion;
            }

            virtual TValue GetValue() const
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetValue(const TValue&)
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void UnSetValue()
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual std::int64_t GetOffset() const
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetOffset(std::int64_t, StoreTraceComponent&)
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual int GetValueSize() const
            {
                return 0;
            }

            virtual void SetValueSize(int)
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual std::uint64_t GetValueChecksum() const
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetValueChecksum(std::uint64_t)
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual bool GetInUse() const
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetInUse(bool) override
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual bool GetLockBit()
            {
               throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetLockBit(bool) override
            {
               throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual bool IsInMemory() const override
            {
               // Always true.
               return true;
            }

            virtual ktl::Awaitable<TValue> GetValueAsync(
               MetadataTable&,
               Data::StateManager::IStateSerializer<TValue>&,
               ReadMode,
               StoreTraceComponent &,
               ktl::CancellationToken const &) override
            {
               throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual ktl::Awaitable<TValue> GetValueAsync(
               FileMetadata&,
               Data::StateManager::IStateSerializer<TValue>&,
               ReadMode,
               StoreTraceComponent &,
               ktl::CancellationToken const &) override
            {
               throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }
        };

        template <typename TValue>
        DeletedVersionedItem<TValue>::DeletedVersionedItem()
        {
        }

        template <typename TValue>
        DeletedVersionedItem<TValue>::~DeletedVersionedItem()
        {
        }
    }
}
