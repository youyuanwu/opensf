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
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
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

            void InitializeOnApply(/* [in] */ std::int64_t versionSequenceNumber)
            {
                this->versionSequenceNumber_ = versionSequenceNumber;
            }

            void InitializeOnRecovery(
                /* [in] */ std::int64_t versionSequenceNumber,
                /* [in] */ std::uint32_t fileId)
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

            virtual void SetValue(/* [in] */ const TValue&)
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

            virtual void SetOffset(/* [in] */ std::int64_t, /* [in] */ StoreTraceComponent&)
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual int GetValueSize() const
            {
                return 0;
            }

            virtual void SetValueSize(/* [in] */ int)
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual std::uint64_t GetValueChecksum() const
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetValueChecksum(/* [in] */ std::uint64_t)
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual bool GetInUse() const
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetInUse(/* [in] */ bool) override
            {
                throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual bool GetLockBit()
            {
               throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual void SetLockBit(/* [in] */ bool) override
            {
               throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual bool IsInMemory() const override
            {
               // Always true.
               return true;
            }

            virtual ktl::Awaitable<TValue> GetValueAsync(
               /* [in] */ MetadataTable&,
               /* [in] */ Data::StateManager::IStateSerializer<TValue>&,
               /* [in] */ ReadMode,
               /* [in] */ StoreTraceComponent &,
               /* [in] */ ktl::CancellationToken const &) override
            {
               throw ktl::Exception(Data::Utilities::StatusConverter::InvalidOperation);
            }

            virtual ktl::Awaitable<TValue> GetValueAsync(
               /* [in] */ FileMetadata&,
               /* [in] */ Data::StateManager::IStateSerializer<TValue>&,
               /* [in] */ ReadMode,
               /* [in] */ StoreTraceComponent &,
               /* [in] */ ktl::CancellationToken const &) override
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
