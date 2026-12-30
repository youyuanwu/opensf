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
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            static BackupLogRecord::SPtr Create(
                /* [in] */ KGuid const & backupId,
                /* [in] */ TxnReplicator::Epoch const & highestBackedupEpoch,
                /* [in] */ std::int64_t highestBackedupLsn,
                /* [in] */ std::uint32_t backupLogRecordCount,
                /* [in] */ std::uint32_t backupLogSize,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            static BackupLogRecord::SPtr BackupLogRecord::CreateZeroBackupLogRecord(
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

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

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        private:
            static const std::uint32_t SizeOnWireIncrement;

            //
            // Read LogRecord.h base member for more info
            //
            void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            //
            // Read LogRecord.h base member for more info
            //
            void ReadLogical(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in][out] */ int & index) override;

            //
            // Read LogRecord.h base member for more info
            //
            void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

            //
            // Read LogRecord.h base member for more info
            //
            std::uint32_t GetSizeOnWire() const override;

            BackupLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            BackupLogRecord(
                /* [in] */ KGuid const & backupId,
                /* [in] */ TxnReplicator::Epoch const & highestBackedupEpoch,
                /* [in] */ std::int64_t highestBackedupLsn,
                /* [in] */ std::uint32_t backupLogRecordCount,
                /* [in] */ std::uint32_t backupLogSize,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            void ReadPrivate(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead);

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
