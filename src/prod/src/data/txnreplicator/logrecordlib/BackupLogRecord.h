// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class BackupLogRecord final 
            : public LogicalLogRecord
        {
            K_FORCE_SHARED(BackupLogRecord)

        public:
            
            // Needed by BeginCheckpoint log record and is hence declared publicly
            static const std::uint32_t DiskSpaceUsed;

            static BackupLogRecord::SPtr Create(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            static BackupLogRecord::SPtr Create(
                KGuid const & backupId,
                TxnReplicator::Epoch const & highestBackedupEpoch,
                std::int64_t highestBackedupLsn,
                std::uint32_t backupLogRecordCount,
                std::uint32_t backupLogSize,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            static BackupLogRecord::SPtr BackupLogRecord::CreateZeroBackupLogRecord(
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            virtual std::wstring ToString() const override;

            __declspec(property(get = get_BackupId)) KGuid & BackupId;
            KGuid const & get_BackupId() const
            {
                return backupId_;
            }

            __declspec(property(get = get_HighestBackedupEpoch)) TxnReplicator::Epoch & HighestBackedupEpoch;
            TxnReplicator::Epoch const & get_HighestBackedupEpoch() const
            {
                return highestBackedUpEpoch_;
            }

            __declspec(property(get = get_HighestBackedupLsn)) std::int64_t HighestBackedupLsn;
            std::int64_t get_HighestBackedupLsn() const
            {
                return highestBackedupLsn_;
            }

            __declspec(property(get = get_BackupLogRecordCount)) std::uint32_t BackupLogRecordCount;
            std::uint32_t get_BackupLogRecordCount() const
            {
                return backupLogRecordCount_;
            }

            __declspec(property(get = get_BackupLogSize)) std::uint32_t BackupLogSize;
            std::uint32_t get_BackupLogSize() const
            {
                return backupLogSize_;
            }

            bool IsZeroBackupLogRecord() const;

            bool Test_Equals(LogRecord const & other) const override;

        private:
            static const std::uint32_t SizeOnWireIncrement;

            //
            // Read LogRecord.h base member for more info
            //
            void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead) override;

            //
            // Read LogRecord.h base member for more info
            //
            void ReadLogical(
                Utilities::OperationData const & operationData,
                int & index) override;

            //
            // Read LogRecord.h base member for more info
            //
            void Write(
                Utilities::BinaryWriter & binaryWriter,
                Utilities::OperationData & operationData,
                bool isPhysicalWrite,
                bool forceRecomputeOffsets) override;

            //
            // Read LogRecord.h base member for more info
            //
            std::uint32_t GetSizeOnWire() const override;

            BackupLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            BackupLogRecord(
                KGuid const & backupId,
                TxnReplicator::Epoch const & highestBackedupEpoch,
                std::int64_t highestBackedupLsn,
                std::uint32_t backupLogRecordCount,
                std::uint32_t backupLogSize,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            void ReadPrivate(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead);

            void UpdateApproximateDiskSize();

            KGuid backupId_;
            TxnReplicator::Epoch highestBackedUpEpoch_;
            std::int64_t highestBackedupLsn_;
            std::uint32_t backupLogRecordCount_;
            std::uint32_t backupLogSize_;
            KBuffer::SPtr replicatedData_;
        };
    }
}
