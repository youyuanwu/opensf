// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        //
        // The copy metadata.
        //
        class CopyMetadata final
            : public KObject<CopyMetadata>
            , public KShared<CopyMetadata>
        {
            K_FORCE_SHARED(CopyMetadata)

        public:
            static CopyMetadata::SPtr Create(
                /* [in] */ std::uint32_t copyStateMetadataVersion,
                /* [in] */ ProgressVector & progressVector,
                /* [in] */ TxnReplicator::Epoch & startingEpoch,
                /* [in] */ std::int64_t startingLogicalSequenceNumber,
                /* [in] */ std::int64_t checkpointLsn,
                /* [in] */ std::int64_t uptoLsn,
                /* [in] */ std::int64_t highestStateProviderCopiedLsn,
                /* [in] */ KAllocator & allocator);

            static CopyMetadata::SPtr Deserialize(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in] */ KAllocator & allocator);

            static KBuffer::SPtr Serialize(
                /* [in] */ CopyMetadata const & copyMetadata,
                /* [in] */ KAllocator & allocator);

            __declspec(property(get = get_CopyStateMetadataVersion)) std::uint32_t CopyStateMetadataVersion;
            std::uint32_t get_CopyStateMetadataVersion() const
            {
                return copyStateMetadataVersion_;
            }

            __declspec(property(get = get_ProgressVector)) ProgressVector::SPtr ProgressVectorValue;
            ProgressVector::SPtr get_ProgressVector() const
            {
                return progressVector_;
            }

            __declspec(property(get = get_StartingEpoch)) TxnReplicator::Epoch & StartingEpoch;
            TxnReplicator::Epoch const & get_StartingEpoch() const
            {
                return startingEpoch_;
            }

            __declspec(property(get = get_StartingLogicalSequenceNumber)) std::int64_t StartingLogicalSequenceNumber;
            std::int64_t get_StartingLogicalSequenceNumber() const
            {
                return startingLogicalSequenceNumber_;
            }

            __declspec(property(get = get_CheckpointLsn)) std::int64_t CheckpointLsn;
            std::int64_t get_CheckpointLsn() const
            {
                return checkpointLsn_;
            }

            __declspec(property(get = get_UptoLsn)) std::int64_t UptoLsn;
            std::int64_t get_UptoLsn() const
            {
                return uptoLsn_;
            }

            __declspec(property(get = get_HighestStateProviderCopiedLsn)) std::int64_t HighestStateProviderCopiedLsn;
            std::int64_t get_HighestStateProviderCopiedLsn() const
            {
                return highestStateProviderCopiedLsn_;
            }

        private:
            // Initializes a new instance of the CopyMetadata class.
            CopyMetadata(
                /* [in] */ std::uint32_t copyStateMetadataVersion,
                /* [in] */ ProgressVector & progressVector,
                /* [in] */ TxnReplicator::Epoch & startingEpoch,
                /* [in] */ std::int64_t startingLogicalSequenceNumber,
                /* [in] */ std::int64_t checkpointLsn,
                /* [in] */ std::int64_t uptoLsn,
                /* [in] */ std::int64_t highestStateProviderCopiedLsn);

            // The copy state metadata version.
            std::uint32_t copyStateMetadataVersion_;

            // The progress vector.
            ProgressVector::SPtr progressVector_;

            // The starting epoch.
            TxnReplicator::Epoch startingEpoch_;

            // The starting logical sequence number.
            std::int64_t startingLogicalSequenceNumber_;

            // The checkpoing lsn.
            std::int64_t checkpointLsn_;

            // The upto lsn.
            std::int64_t uptoLsn_;

            // The highest state provider copied lsn.
            std::int64_t highestStateProviderCopiedLsn_;
        };
    }
}
