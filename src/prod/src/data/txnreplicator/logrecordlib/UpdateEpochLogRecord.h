// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class UpdateEpochLogRecord final 
            : public LogicalLogRecord
        {
            K_FORCE_SHARED(UpdateEpochLogRecord)

        public:

            static UpdateEpochLogRecord::SPtr Create(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            static UpdateEpochLogRecord::SPtr Create(
                /* [in] */ TxnReplicator::Epoch const & epoch,
                /* [in] */ std::int64_t primaryReplicaId,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            static UpdateEpochLogRecord::SPtr CreateZeroUpdateEpochLogRecord(
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            virtual std::wstring ToString() const override;

            __declspec(property(get = get_Epoch)) TxnReplicator::Epoch & EpochValue;
            TxnReplicator::Epoch const & get_Epoch() const
            {
                return epoch_;
            }

            __declspec(property(get = get_PrimaryReplicaId)) std::int64_t PrimaryReplicaId;
            std::int64_t get_PrimaryReplicaId() const
            {
                return primaryReplicaId_;
            }

            __declspec(property(get = get_TimeStamp)) Common::DateTime TimeStamp;
            Common::DateTime get_TimeStamp() const
            {
                return timeStamp_;
            }

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        private:

            virtual void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            virtual void ReadLogical(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in][out] */ int & index) override;

            virtual void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

            std::uint32_t GetSizeOnWire() const override;

            UpdateEpochLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            UpdateEpochLogRecord(
                /* [in] */ TxnReplicator::Epoch const & epoch,
                /* [in] */ std::int64_t primaryReplicaId,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            UpdateEpochLogRecord(/* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;
            static const std::uint32_t SizeOnWireIncrement;

            void UpdateApproximateDiskSize();

            void ReadPrivate(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead);

            TxnReplicator::Epoch epoch_;
            std::int64_t primaryReplicaId_;
            Common::DateTime timeStamp_;
        };
    }
}
