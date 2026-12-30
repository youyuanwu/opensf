// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class BeginCheckpointLogRecord final
            : public PhysicalLogRecord
        {
            friend class InvalidLogRecords;

            K_FORCE_SHARED(BeginCheckpointLogRecord)

        public:

            //
            // Used during initialization of a brand new log by the logmanager
            //
            static BeginCheckpointLogRecord::SPtr CreateZeroBeginCheckpointLogRecord(
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BeginTransactionOperationLogRecord & invalidBeginTx,
                /* [in] */ KAllocator & allocator);

            //
            // Used during recovery
            //
            static BeginCheckpointLogRecord::SPtr Create(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BeginTransactionOperationLogRecord & invalidBeginTx,
                /* [in] */ KAllocator & allocator);

            static BeginCheckpointLogRecord::SPtr Create(
                /* [in] */ bool isFirstCheckpointOnFullCopy,
                /* [in] */ ProgressVector & progressVector,
                /* [in][optional] */ BeginTransactionOperationLogRecord * const earliestPendingTransaction,
                /* [in] */ TxnReplicator::Epoch const & headEpoch,
                /* [in] */ TxnReplicator::Epoch const & epoch,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BackupLogRecord const & lastCompletedBackupLogRecord,
                /* [in] */ std::uint32_t progressVectorMaxEntries,
                /* [in] */ std::int64_t periodicCheckpointTimeTicks,
                /* [in] */ std::int64_t periodicTruncationTimeTicks,
                /* [in] */ KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> AwaitCompletionPhase1FirstCheckpointOnFullCopy();

            virtual std::wstring ToString() const override;

            void SignalExceptionForPhase1OfFirstCheckpointOnFullCopy(/* [in] */ ktl::StatusCode error);

            void SignalCompletionPhase1FirstCheckpointOnFullCopy();

            //
            // Number of log records that have been backed up.
            // Used for deciding whether incremental backup can be allowed
            //
            __declspec(property(get = get_BackupLogRecordCount)) std::uint32_t BackupLogRecordCount;
            std::uint32_t get_BackupLogRecordCount() const
            {
                return backupLogRecordCount_;
            }

            //
            // Current size of the backup log in KB
            //
            __declspec(property(get = get_BackupLogSize)) std::uint32_t BackupLogSize;
            std::uint32_t get_BackupLogSize() const
            {
                return backupLogSize_;
            }

            //
            // Epoch of the highest log record that is backed up.
            // This will be used to decide whether incremental backup is possible
            //
            __declspec(property(get = get_HighestBackedUpEpoch)) TxnReplicator::Epoch & HighestBackedUpEpoch;
            TxnReplicator::Epoch const & get_HighestBackedUpEpoch() const
            {
                return highestBackedUpEpoch_;
            }

            //
            // Highest logical sequence number that has been backed up.
            // This will be used to decide whether incremental backup is possible
            //
            __declspec(property(get = get_HighestBackedUpLsn)) std::int64_t HighestBackedUpLsn;
            std::int64_t get_HighestBackedUpLsn() const
            {
                return highestBackedUpLsn_;
            }

            //
            // Id of the backup
            //
            __declspec(property(get = get_BackupId)) KGuid & LastBackupId;
            KGuid const & get_BackupId() const
            {
                return backupId_;
            }

            __declspec(property(get = get_LastStableLsn, put = set_LastStableLsn)) std::int64_t LastStableLsn;
            std::int64_t get_LastStableLsn() const
            {
                return lastStableLsn_;
            }
            void set_LastStableLsn(std::int64_t lsn)
            {
                lastStableLsn_ = lsn;
            }

            __declspec(property(get = get_EarliestPendingTransaction, put = set_EarliestPendingTransaction)) BeginTransactionOperationLogRecord::SPtr EarliestPendingTransaction;
            BeginTransactionOperationLogRecord::SPtr get_EarliestPendingTransaction() const
            {
                ASSERT_IF(
                    earliestPendingTransactionInvalidated_.load(),
                    "Cannot access earliest pending tx for checkpoint record as it is invalidated lsn: {0} psn: {1}",
                    Lsn,
                    Psn);

                return earliestPendingTransaction_;
            }
            void set_EarliestPendingTransaction(/* [in][optional] */ BeginTransactionOperationLogRecord * const value)
            {
                ASSERT_IFNOT(
                    LogRecord::IsInvalid(earliestPendingTransaction_.RawPtr()), 
                    "Invalid earliest pending xact log record in setter");

                earliestPendingTransaction_ = value;
                if (earliestPendingTransaction_ != nullptr)
                {
                    earliestPendingTransaction_->RecordEpoch = epoch_;
                }
            }

            __declspec(property(get = get_EarliestPendingTransactionLsn)) std::int64_t EarliestPendingTransactionLsn;
            std::int64_t get_EarliestPendingTransactionLsn()
            {
                ASSERT_IF(
                    earliestPendingTransactionInvalidated_.load(),
                    "Cannot access earliest pending tx lsn for checkpoint record as it is invalidated lsn: {0} psn: {1}",
                    Lsn,
                    Psn);

                if (earliestPendingTransaction_ == nullptr || LogRecord::IsInvalid(earliestPendingTransaction_.RawPtr()))
                {
                    return Lsn;
                }

                return earliestPendingTransaction_->Lsn;
            }

            __declspec(property(get = get_CheckpointState, put = set_CheckpointState)) CheckpointState::Enum CheckpointState;
            CheckpointState::Enum const & get_CheckpointState() const
            {
                return checkpointState_;
            }
            void set_CheckpointState(CheckpointState::Enum value)
            {
                ASSERT_IFNOT(
                    checkpointState_ < value,
                    "New value of checkpoint state should be > existing state in setter: {0} {1}",
                    checkpointState_, value);

                checkpointState_ = value;
            }

            __declspec(property(get = get_EarliestPendingTransactionOffset)) std::uint64_t EarliestPendingTransactionOffest;
            std::uint64_t get_EarliestPendingTransactionOffset() const
            {
                return earliestPendingTransactionOffset_;
            }

            __declspec(property(get = get_EpochValue)) TxnReplicator::Epoch & EpochValue;
            TxnReplicator::Epoch const & get_EpochValue() const
            {
                return epoch_;
            }

            __declspec(property(get = get_EarliestPendingTransactionRecordPosition)) std::uint64_t EarliestPendingTransactionRecordPosition;
            std::uint64_t get_EarliestPendingTransactionRecordPosition() const
            {
                return RecordPosition - earliestPendingTransactionOffset_;
            }

            __declspec(property(get = get_ProgressVector)) ProgressVector::SPtr CurrentProgressVector;
            ProgressVector::SPtr get_ProgressVector()
            {
                return progressVector_;
            }

            __declspec(property(get = get_FirstCheckpointPhase1CompletionTcs)) ktl::AwaitableCompletionSource<ktl::StatusCode>::SPtr & FirstCheckpointPhase1CompletionTcs;
            ktl::AwaitableCompletionSource<ktl::StatusCode>::SPtr const & get_FirstCheckpointPhase1CompletionTcs() const
            {
                return firstCheckpointPhase1CompletionTcs_.Get();
            }

            __declspec(property(get = get_IsFirstCheckpointOnFullCopy)) bool IsFirstCheckpointOnFullCopy;
            bool get_IsFirstCheckpointOnFullCopy()
            {
                return isFirstCheckpointOnFullCopy_;
            }

            __declspec(property(get = get_periodicCheckpointTimeTicks)) std::int64_t PeriodicCheckpointTimeTicks;
            std::int64_t get_periodicCheckpointTimeTicks() const
            {
                return periodicCheckpointTimeTicks_;
            }

            __declspec(property(get = get_PeriodicTruncationTimeStamp)) std::int64_t PeriodicTruncationTimeStampTicks;
            std::int64_t get_PeriodicTruncationTimeStamp()
            {
                return periodicTruncationTimeTicks_;
            }

            bool FreePreviousLinksLowerThanPsn(
                /* [in] */ std::int64_t newHeadPsn,
                /* [in] */ InvalidLogRecords & invalidLogRecords) override;

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        protected:

            void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

        private:

            BeginCheckpointLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BeginTransactionOperationLogRecord & invalidBeginTx);

            BeginCheckpointLogRecord(
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BeginTransactionOperationLogRecord & invalidBeginTx,
                /* [in] */ bool dummy);

            BeginCheckpointLogRecord(
                /* [in] */ bool isFirstCheckpointOnFullCopy,
                /* [in] */ ProgressVector & progressVector,
                /* [in][optional] */ BeginTransactionOperationLogRecord * const earliestPendingTransaction,
                /* [in] */ TxnReplicator::Epoch const & headEpoch,
                /* [in] */ TxnReplicator::Epoch const & epoch,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BackupLogRecord const & lastCompletedBackupLogRecord,
                /* [in] */ std::uint32_t progressVectorMaxEntries,
                /* [in] */ std::int64_t periodicCheckpointTimeTicks,
                /* [in] */ std::int64_t periodicTruncationTimeTicks);

            static const std::uint32_t DiskSpaceUsed;

            // Indicates if this is the first checkpoint on a full copy
            const bool isFirstCheckpointOnFullCopy_;

            void UpdateApproximateDiskSize();

            KGuid backupId_;
            std::uint32_t backupLogRecordCount_;
            std::uint32_t backupLogSize_;
            CheckpointState::Enum checkpointState_;
            TxnReplicator::Epoch epoch_;
            std::uint64_t earliestPendingTransactionOffset_;
            TxnReplicator::Epoch highestBackedUpEpoch_;
            std::int64_t highestBackedUpLsn_;
            std::int64_t lastStableLsn_;
            ProgressVector::SPtr progressVector_;
            std::int64_t periodicCheckpointTimeTicks_;
            std::int64_t periodicTruncationTimeTicks_;

            // Phase1 for first checkpoint on full copy on idle is when prepare and perform checkpoint are completed.
            // Phase2 is when copy pump drains the last lsn from the v1 repl and invokes complete checkpoint along with log rename
            Data::Utilities::ThreadSafeSPtrCache<ktl::AwaitableCompletionSource<ktl::StatusCode>> firstCheckpointPhase1CompletionTcs_;

            // The following fields are not persisted
            BeginTransactionOperationLogRecord::SPtr earliestPendingTransaction_;

            // Once the earliest pending tx chain is released due to a truncation of the head, we mark this flag
            // Anyone trying to access this later can get incorrect results and should hence assert
            Common::atomic_bool earliestPendingTransactionInvalidated_;
        };
    }
}
