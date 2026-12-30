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
        class InsertedVersionedItem : public VersionedItem<TValue>
        {
            K_FORCE_SHARED(InsertedVersionedItem)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result)
            {
                ktl::StatusCode status;
                SPtr output = _new(VERSIONEDITEM_TAG, allocator) InsertedVersionedItem();

                if (!output)
                {
                    status = STATUS_INSUFFICIENT_RESOURCES;
                    return status;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return STATUS_SUCCESS;
            }

            virtual TValue GetValue() const
            {
                return value_;
            }

            virtual void SetValue(/* [in] */ const TValue& value)
            {
                value_ = value;
                this->SetIsInMemory(true);
            }

            virtual void UnSetValue()
            {
                this->SetIsInMemory(false);
                value_ = TValue();
            }

            virtual RecordKind GetRecordKind() const
            {
                return RecordKind::InsertedVersion;
            }

            // todo: Make overloaded create methods instead
            void Initialize(/* [in] */ const TValue& value)
            {
                this->versionSequenceNumber_ = 0;
                value_ = value;
                this->SetIsInMemory(true);
                this->SetInUse(true);
            }

            void InitializeOnApply(
                /* [in] */ std::int64_t versionSequenceNumber,
                /* [in] */ const TValue& value)
            {
                this->versionSequenceNumber_ = versionSequenceNumber;
                this->value_ = value;
                this->SetIsInMemory(true);
                this->valueSize_ = -1;
                this->SetInUse(true);
            }

            void InitializeOnRecovery(
                /* [in] */ std::int64_t versionSequenceNumber,
                /* [in] */ std::uint32_t fileId,
                /* [in] */ std::int64_t fileOffset,
                /* [in] */ int valueSize,
                /* [in] */ std::uint64_t valueChecksum)
            {
                this->versionSequenceNumber_ = versionSequenceNumber;
                this->fileId_ = fileId;
                this->valueOffset_ = fileOffset;
                this->valueSize_ = valueSize;
                this->valueChecksum_ = valueChecksum;
                this->SetInUse(false);
                this->SetIsInMemory(false);
            }

        private:
            TValue value_;
        };

        template <typename TValue>
        InsertedVersionedItem<TValue>::InsertedVersionedItem()
        {
        }

        template <typename TValue>
        InsertedVersionedItem<TValue>::~InsertedVersionedItem()
        {
        }
    }
}
