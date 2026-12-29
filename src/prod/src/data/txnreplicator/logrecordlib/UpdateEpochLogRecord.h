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
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            static UpdateEpochLogRecord::SPtr Create(
                TxnReplicator::Epoch const & epoch,
                std::int64_t primaryReplicaId,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            static UpdateEpochLogRecord::SPtr CreateZeroUpdateEpochLogRecord(
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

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

            bool Test_Equals(LogRecord const & other) const override;

        private:

            virtual void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead) override;

            virtual void ReadLogical(
                Utilities::OperationData const & operationData,
                int & index) override;

            virtual void Write(
                Utilities::BinaryWriter & binaryWriter,
                Utilities::OperationData & operationData,
                bool isPhysicalWrite,
                bool forceRecomputeOffsets) override;

            std::uint32_t GetSizeOnWire() const override;

            UpdateEpochLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            UpdateEpochLogRecord(
                TxnReplicator::Epoch const & epoch,
                std::int64_t primaryReplicaId,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            UpdateEpochLogRecord(PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;
            static const std::uint32_t SizeOnWireIncrement;

            void UpdateApproximateDiskSize();

            void ReadPrivate(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead);

            TxnReplicator::Epoch epoch_;
            std::int64_t primaryReplicaId_;
            Common::DateTime timeStamp_;
        };
    }
}
