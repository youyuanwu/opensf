// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // Co-ordinates checkpoints with the state manager and also manages the lifetime of the checkpoints
        // Interacts with log truncation manager to checkpoint, index and truncate head when needed
        // Finally, also ensures barriers are added when requested by the secondary or primary operation processor
        //
        class CheckpointManager final
            : public ICheckpointManager
            , public KObject<CheckpointManager>
            , public KShared<CheckpointManager>
            , public KWeakRefType<CheckpointManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(CheckpointManager);
            K_SHARED_INTERFACE_IMP(ICheckpointManager);
            K_WEAKREF_INTERFACE_IMP(ICheckpointManager, CheckpointManager);

        public:

            static CheckpointManager::SPtr Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ILogTruncationManager & logtruncationManager,
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ TransactionMap & transactionMap,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ IBackupLog & backupManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ KAllocator & allocator);

            static std::uint32_t CalculateTruncationTimerDurationMs(
                /* [in] */ Common::DateTime lastPeriodicCheckpointTime,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ PeriodicCheckpointTruncationState::Enum const & state);

            __declspec(property(get = get_LastStableLsn)) std::int64_t LastStableLsn;
            std::int64_t get_LastStableLsn() const override
            {
                std::int64_t lastStableLsn = 0;

                K_LOCK_BLOCK(thisLock_)
                {
                    lastStableLsn = lastStableLsn_;
                }

                return lastStableLsn;
            }

            __declspec(property(get = get_CompletedRecordsProcessor, put = set_CompletedRecordsProcessor)) ICompletedRecordsProcessor::SPtr CompletedRecordsProcessor;
            ICompletedRecordsProcessor::SPtr get_CompletedRecordsProcessor()
            {
                ICompletedRecordsProcessor::SPtr lock = completedRecordsProcessor_->TryGetTarget();
                return lock;
            }
            void set_CompletedRecordsProcessor(ICompletedRecordsProcessor & processor)
            {
                ktl::StatusCode status = processor.GetWeakIfRef(completedRecordsProcessor_);
                ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to get weak ref to completed records processor in CheckpointManager");
            }

            __declspec(property(get = get_LastPeriodicCheckpointTime, put = set_LastPeriodicCheckpointTime)) Common::DateTime LastPeriodicCheckpointTime;
            Common::DateTime get_LastPeriodicCheckpointTime() const
            {
                return lastPeriodicCheckpointTime_;
            }

            __declspec(property(get = get_LastPeriodicTruncationTime, put = set_LastPeriodicTruncationTime)) Common::DateTime LastPeriodicTruncationTime;
            Common::DateTime get_LastPeriodicTruncationTime() const
            {
                return lastPeriodicTruncationTime_;
            }

            //
            // Invoked when the replica is about to close
            // Marks the state to "Aborted" if the record has not yet been applied. If the record is already applied, the close waits for the pending checkpoint to complete 
            //
            // Refer to checkpoint states for different possible states of the checkpoint.
            //
            void AbortPendingCheckpoint();

            //
            // Invoked when the replica is about to close
            // Marks the state to "Aborted" if the record has not yet been applied. If the record is already applied, the close waits for the pending truncation to complete 
            //
            void AbortPendingLogHeadTruncation();

            //
            // Backup consistency locks around logging EndCheckpoint, calling CompleteCheckpoint and logging CompleteCheckpoint.
            // Locking around endcheckpoint allows efficient way of making sure the low water mark does not get truncated without blocking all truncates.
            // Locking around completeCheckpoint ensures that all checkpoint files being backed up belong to the same checkpoint.
            //
            ktl::Awaitable<bool> AcquireBackupAndCopyConsistencyLockAsync(
                /* [in] */ KStringView const locker,
                /* [in] */ KDuration const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<bool> AcquireBackupAndCopyConsistencyLockAsync(/* [in] */ KStringView const locker);

            //
            // Protects backup, preparecheckpoint and performcheckpoint
            //
            ktl::Awaitable<bool> AcquireStateManagerApiLockAsync(
                /* [in] */ KStringView const locker,
                /* [in] */ KDuration const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> CancelFirstCheckpointOnIdleDueToIncompleteCopy(
                /* [in] */ LogRecordLib::BeginCheckpointLogRecord & checkpointRecord,
                /* [in] */ std::int64_t copiedUptoLsn
            );

            ktl::Awaitable<void> CompleteFirstCheckpointOnIdleAndRenameLog(
                /* [in] */ LogRecordLib::BeginCheckpointLogRecord & checkpointRecord,
                /* [in] */ std::int64_t copiedUptoLsn
            );

            void AppendBarrierOnSecondary(/* [in] */ LogRecordLib::BarrierLogRecord & barrierRecord);

            //
            // Calls prepare, waits for the lsn to become stable and marks the log record as applied if
            // record was successfully flushed and prepared.
            //
            ktl::Awaitable<void> ApplyCheckpointIfPermittedAsync(
                /* [in] */ LogRecordLib::LogRecord & record,
                /* [in] */ ktl::StatusCode flushError) override;

            void ApplyLogHeadTruncationIfPermitted(
                /* [in] */ LogRecordLib::LogRecord & record,
                /* [in] */ ktl::StatusCode flushError) override;

            //
            // If a pending checkpoint or log truncation is taking too long, secondary stops pumping additional operations until the pending operation completes
            // This is to ensure the log does not grow out of bounds
            //
            ktl::Awaitable<void> BlockSecondaryPumpIfNeeded();

            //
            // Invoked during full copy on an idle replica
            //
            void FirstBeginCheckpointOnIdleSecondary();

            //
            // Invoked by the primary copy stream class to retreive a log records enumerator during copy
            // It needs to go through the checkpoint manager as a checkpoint could alter the state of the log records to be copied
            //
            LogRecordLib::CopyModeFlag::Enum GetLogRecordsToCopy(
                /* [in] */ LogRecordLib::ProgressVector & targetProgressVector,
                /* [in] */ TxnReplicator::Epoch const & targetLogHeadEpoch,
                /* [in] */ std::int64_t targetLogHeadLsn,
                /* [in] */ std::int64_t targetLogTailLsn,
                /* [in] */ std::int64_t lastRecoveredAtomicRedoOperationLsn,
                /* [in] */ std::int64_t targetReplicaId,
                /* [out] */ std::int64_t & sourceStartingLsn,
                /* [out] */ std::int64_t & targetStartingLsn,
                /* [out] */ Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr & logRecordsToCopy,
                /* [out] */ LogRecordLib::BeginCheckpointLogRecord::SPtr & completedBeginCheckpointRecord) override;

            //
            // Uses the truncation manager to decide to index or truncate the log
            //
            void InsertPhysicalRecordsIfNecessary();

            void InsertPhysicalRecordsIfNecessary(
                /* [out] */ bool & addedIndex,
                /* [out] */ bool & addedTruncateHead);

            void InsertPhysicalRecordsIfNecessaryOnSecondary(
                /* [in] */ std::int64_t copiedUptoLsn,
                /* [in] */ DrainingStream::Enum drainingStream,
                /* [in] */ LogRecordLib::LogicalLogRecord & record);

            //
            // Uses the truncation manager to decide to checkpoint based on the thresholds.
            // Additionally, this is invoked by the ReplicatedLogManager when it has a group commit(barrier) record appended
            //
            LogRecordLib::BeginCheckpointLogRecord::SPtr CheckpointIfNecessary(/* [in] */ bool isPrimary);

            void ReleaseBackupAndCopyConsistencyLock(/* [in] */ KStringView const & lockReleaser) override;

            void ReleaseStateManagerApiLock(/* [in] */ KStringView const & lockReleaser) override;

            ktl::StatusCode ReplicateBarrier(/* [out] */ LogRecordLib::BarrierLogRecord::SPtr & result);

            //
            // Used by the primary to request a new group commit after a commit transaction
            //
            void RequestGroupCommit();

            void ResetStableLsn(/* [in] */ std::int64_t lsn);

            void Reuse();

            ktl::StatusCode ErrorIfThrottled(/* [in] */ LogRecordLib::LogicalLogRecord const & record) noexcept;

            // Resume the periodic checkpoint/truncation lifecycle as necessary
            void Recover(
                /* [in] */ Data::LogRecordLib::BeginCheckpointLogRecord::SPtr & lastCompletedBeginCheckpointRecord,
                /* [in] */ std::int64_t recoveredTruncationTime);

            void CancelPeriodicCheckpointTimer();

        private:

            //
            // ArmGroupCommit method uses this work item to schedule a group commit on a different thread
            //
            class GroupCommitWorkItem
                : public KObject<GroupCommitWorkItem>
                , public KShared<GroupCommitWorkItem>
                , public KThreadPool::WorkItem
            {
                K_FORCE_SHARED(GroupCommitWorkItem)

            public:
                GroupCommitWorkItem(/* [in] */ CheckpointManager & parent);

                void Execute();

            private:

                CheckpointManager::SPtr parent_;
            };

            //
            // If an old transaction(s) is/are blocking checkpoints, this work item is trigerred by the checkpoint logic
            // to abort old transactions
            //
            class AbortOldTransactionsWorkItem
                : public KObject<AbortOldTransactionsWorkItem>
                , public KShared<AbortOldTransactionsWorkItem>
                , public KThreadPool::WorkItem
                , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
            {
                K_FORCE_SHARED(AbortOldTransactionsWorkItem)

            public:
                AbortOldTransactionsWorkItem(
                    /* [in] */ CheckpointManager & parent,
                    /* [in] */ KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> && abortTxList,
                    /* [in] */ std::int64_t checkpointPreventedAtLsn);

                void Execute();

            private:

                std::int64_t checkpointPreventedAtLsn_;
                KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> abortTxList_;
            };

            CheckpointManager(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ILogTruncationManager & logtruncationManager,
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ TransactionMap & transactionMap,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ IBackupLog & backupManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords);

            void AbortOldTransactions(
                /* [in] */ KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> && abortTxList,
                /* [in] */ std::int64_t checkpointPreventedAtLsn);

            ktl::Awaitable<bool> AcquireStateManagerApiLockAsync(/* [in] */ KStringView const locker);

            void ApplyCheckpointOrLogHeadTruncationIfNecessaryCallerHoldsLock();

            ktl::Task ArmGroupCommitCallerHoldsLock();

            ktl::Task ArmGroupCommitTimerCallerHoldsLock(/* [in] */ std::uint32_t delayInMilliseconds);

            void CheckpointApply(/* [in] */ ktl::StatusCode flushError);

            ktl::Awaitable<ktl::StatusCode> CompleteStateProviderCheckpointAsync(/* [in] */ LogRecordLib::BeginCheckpointLogRecord & checkpointRecord);

            ktl::Task GroupCommit();

            bool IndexIfNecessary();

            ktl::Task InitiateCheckpoint(
                /* [in] */ bool isPrimary,
                /* [in] */ bool isFirstCheckpointOnFullCopy,
                /* [out] */ LogRecordLib::BeginCheckpointLogRecord::SPtr & beginCheckpoint);

            void LogHeadTruncationApply(
                /* [in] */ LogRecordLib::TruncateHeadLogRecord & truncateHeadRecord,
                /* [in] */ ktl::StatusCode flushError);

            ktl::Awaitable<void> LogHeadTruncationProcessAsync();

            ktl::Task PerformCheckpointAsync(/* [in] */ ktl::StatusCode processingError);

            ktl::Awaitable<ktl::StatusCode> PerformStateProviderCheckpointAsync(/* [in] */ LogRecordLib::BeginCheckpointLogRecord & checkpointRecord);

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAndRenameIfNeeded(
                /* [in] */ LogRecordLib::BeginCheckpointLogRecord & checkpointRecord,
                /* [in] */ bool renameCopyLog);

            void ProcessBarrierRecord(
                /* [in] */ LogRecordLib::BarrierLogRecord & barrierRecord,
                /* [in] */ ktl::StatusCode errorCode,
                /* [in] */ bool isPrimary);

            ktl::Task ProcessBarrierRecordOnSecondaryAsync(/* [in] */ LogRecordLib::BarrierLogRecord & barrierRecord);

            void ProcessError(
                /* [in] */ LogRecordLib::LogRecord & record,
                /* [in] */ KStringView const & messagePrefix,
                /* [in] */ ktl::StatusCode errorCode);

            void ProcessStableLsnCallerHoldsLock(
                /* [in] */ std::int64_t stableLsn,
                /* [in] */ LogRecordLib::BarrierLogRecord & barrierRecord);

            ktl::StatusCode ReplicateBarrier(/* [in] */ LogRecordLib::BarrierLogRecord & record);

            ktl::Task ScheduleProcessingOnPrimary(/* [in] */ LogRecordLib::BarrierLogRecord & record);

            ktl::Task TruncateHeadIfNecessary(bool addedTruncateHead);

            void InvokeLogicalRecordProcessedCallback(/* [in] */ LogRecordLib::LogicalLogRecord & logicalRecord);

            void InvokePhysicalRecordProcessedCallback(/* [in] */ LogRecordLib::PhysicalLogRecord & physicalRecord);

            void OnCompletePendingLogHeadTruncation(/* [in] */ Data::LogRecordLib::TruncationState::Enum truncationState);
 
            void OnCompletePendingCheckpoint(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ Data::LogRecordLib::CheckpointState::Enum checkpointState);

            void TimerCallback();

            void StartPeriodicCheckpointTimer();

            TransactionMap::SPtr const transactionMap_;
            ILogTruncationManager::SPtr const logTruncationManager_;
            ReplicatedLogManager::SPtr const replicatedLogManager_;
            IBackupLog::SPtr const backupManager_;
            RecoveredOrCopiedCheckpointState::SPtr const recoveredOrCopiedCheckpointState_;
            // Pointer to a config object shared throughout this replicator instance
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            LogRecordLib::InvalidLogRecords::SPtr const invalidLogRecords_;
            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;

            KWeakRef<ICompletedRecordsProcessor>::SPtr completedRecordsProcessor_;

            // Ensures that the last End Checkpoint and Complete Checkpoint records in the full backup log correspond to State Provider checkpoints that were backed up.
            Utilities::ReaderWriterAsyncLock::SPtr backupAndCopyConsistencyLock_;

            std::mutex headTruncationLock_;
            mutable std::mutex thisLock_;

            KWeakRef<TxnReplicator::IStateProviderManager>::SPtr stateManager_;
            ReplicatedLogManager::IsGoodLogHeadCandidateCalculator goodLogHeadCalculator_;

            // Protects backup, preparecheckpoint and performcheckpoint
            Utilities::ReaderWriterAsyncLock::SPtr stateManagerApiLock_;

            std::uint32_t groupCommitDelay_;
            bool groupCommitNeeded_;
            ktl::AwaitableCompletionSource<void>::SPtr groupCommitTask_;
            std::int64_t lastStableLsn_;

            // Timer to fire at configured interval and initiate checkpoint/truncation
            Common::TimerSPtr checkpointTimerSPtr_;

            // Fields used to maintain periodic checkpoint + truncation state machine
            Common::DateTime lastPeriodicCheckpointTime_;
            Common::DateTime lastPeriodicTruncationTime_;
        };
    }
}
