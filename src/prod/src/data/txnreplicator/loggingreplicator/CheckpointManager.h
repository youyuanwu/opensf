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
                Data::Utilities::PartitionedReplicaId const & traceId,
                ILogTruncationManager & logtruncationManager,
                RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                ReplicatedLogManager & replicatedLogManager,
                TransactionMap & transactionMap,
                TxnReplicator::IStateProviderManager & stateManager,
                IBackupLog & backupManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                LogRecordLib::InvalidLogRecords & invalidLogRecords,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                KAllocator & allocator);

            static std::uint32_t CalculateTruncationTimerDurationMs(
                Common::DateTime lastPeriodicCheckpointTime,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                PeriodicCheckpointTruncationState::Enum const & state);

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
                KStringView const locker,
                KDuration const & timeout,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<bool> AcquireBackupAndCopyConsistencyLockAsync(KStringView const locker);

            //
            // Protects backup, preparecheckpoint and performcheckpoint
            //
            ktl::Awaitable<bool> AcquireStateManagerApiLockAsync(
                KStringView const locker,
                KDuration const & timeout,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> CancelFirstCheckpointOnIdleDueToIncompleteCopy(
                LogRecordLib::BeginCheckpointLogRecord & checkpointRecord,
                std::int64_t copiedUptoLsn
            );

            ktl::Awaitable<void> CompleteFirstCheckpointOnIdleAndRenameLog(
                LogRecordLib::BeginCheckpointLogRecord & checkpointRecord,
                std::int64_t copiedUptoLsn
            );

            void AppendBarrierOnSecondary(LogRecordLib::BarrierLogRecord & barrierRecord);

            //
            // Calls prepare, waits for the lsn to become stable and marks the log record as applied if
            // record was successfully flushed and prepared.
            //
            ktl::Awaitable<void> ApplyCheckpointIfPermittedAsync(
                LogRecordLib::LogRecord & record,
                ktl::StatusCode flushError) override;

            void ApplyLogHeadTruncationIfPermitted(
                LogRecordLib::LogRecord & record,
                ktl::StatusCode flushError) override;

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
                LogRecordLib::ProgressVector & targetProgressVector,
                TxnReplicator::Epoch const & targetLogHeadEpoch,
                std::int64_t targetLogHeadLsn,
                std::int64_t targetLogTailLsn,
                std::int64_t lastRecoveredAtomicRedoOperationLsn,
                std::int64_t targetReplicaId,
                std::int64_t & sourceStartingLsn,
                std::int64_t & targetStartingLsn,
                Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr & logRecordsToCopy,
                LogRecordLib::BeginCheckpointLogRecord::SPtr & completedBeginCheckpointRecord) override;

            //
            // Uses the truncation manager to decide to index or truncate the log
            //
            void InsertPhysicalRecordsIfNecessary();

            void InsertPhysicalRecordsIfNecessary(
                bool & addedIndex,
                bool & addedTruncateHead);

            void InsertPhysicalRecordsIfNecessaryOnSecondary(
                std::int64_t copiedUptoLsn,
                DrainingStream::Enum drainingStream,
                LogRecordLib::LogicalLogRecord & record);

            //
            // Uses the truncation manager to decide to checkpoint based on the thresholds.
            // Additionally, this is invoked by the ReplicatedLogManager when it has a group commit(barrier) record appended
            //
            LogRecordLib::BeginCheckpointLogRecord::SPtr CheckpointIfNecessary(bool isPrimary);

            void ReleaseBackupAndCopyConsistencyLock(KStringView const & lockReleaser) override;

            void ReleaseStateManagerApiLock(KStringView const & lockReleaser) override;

            ktl::StatusCode ReplicateBarrier(LogRecordLib::BarrierLogRecord::SPtr & result);

            //
            // Used by the primary to request a new group commit after a commit transaction
            //
            void RequestGroupCommit();

            void ResetStableLsn(std::int64_t lsn);

            void Reuse();

            ktl::StatusCode ErrorIfThrottled(LogRecordLib::LogicalLogRecord const & record) noexcept;

            // Resume the periodic checkpoint/truncation lifecycle as necessary
            void Recover(
                Data::LogRecordLib::BeginCheckpointLogRecord::SPtr & lastCompletedBeginCheckpointRecord,
                std::int64_t recoveredTruncationTime);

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
                GroupCommitWorkItem(CheckpointManager & parent);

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
                    CheckpointManager & parent,
                    KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> && abortTxList,
                    std::int64_t checkpointPreventedAtLsn);

                void Execute();

            private:

                std::int64_t checkpointPreventedAtLsn_;
                KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> abortTxList_;
            };

            CheckpointManager(
                Data::Utilities::PartitionedReplicaId const & traceId,
                ILogTruncationManager & logtruncationManager,
                RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                ReplicatedLogManager & replicatedLogManager,
                TransactionMap & transactionMap,
                TxnReplicator::IStateProviderManager & stateManager,
                IBackupLog & backupManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                LogRecordLib::InvalidLogRecords & invalidLogRecords);

            void AbortOldTransactions(
                KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> && abortTxList,
                std::int64_t checkpointPreventedAtLsn);

            ktl::Awaitable<bool> AcquireStateManagerApiLockAsync(KStringView const locker);

            void ApplyCheckpointOrLogHeadTruncationIfNecessaryCallerHoldsLock();

            ktl::Task ArmGroupCommitCallerHoldsLock();

            ktl::Task ArmGroupCommitTimerCallerHoldsLock(std::uint32_t delayInMilliseconds);

            void CheckpointApply(ktl::StatusCode flushError);

            ktl::Awaitable<ktl::StatusCode> CompleteStateProviderCheckpointAsync(LogRecordLib::BeginCheckpointLogRecord & checkpointRecord);

            ktl::Task GroupCommit();

            bool IndexIfNecessary();

            ktl::Task InitiateCheckpoint(
                bool isPrimary,
                bool isFirstCheckpointOnFullCopy,
                LogRecordLib::BeginCheckpointLogRecord::SPtr & beginCheckpoint);

            void LogHeadTruncationApply(
                LogRecordLib::TruncateHeadLogRecord & truncateHeadRecord,
                ktl::StatusCode flushError);

            ktl::Awaitable<void> LogHeadTruncationProcessAsync();

            ktl::Task PerformCheckpointAsync(ktl::StatusCode processingError);

            ktl::Awaitable<ktl::StatusCode> PerformStateProviderCheckpointAsync(LogRecordLib::BeginCheckpointLogRecord & checkpointRecord);

            ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAndRenameIfNeeded(
                LogRecordLib::BeginCheckpointLogRecord & checkpointRecord,
                bool renameCopyLog);

            void ProcessBarrierRecord(
                LogRecordLib::BarrierLogRecord & barrierRecord,
                ktl::StatusCode errorCode,
                bool isPrimary);

            ktl::Task ProcessBarrierRecordOnSecondaryAsync(LogRecordLib::BarrierLogRecord & barrierRecord);

            void ProcessError(
                LogRecordLib::LogRecord & record,
                KStringView const & messagePrefix,
                ktl::StatusCode errorCode);

            void ProcessStableLsnCallerHoldsLock(
                std::int64_t stableLsn,
                LogRecordLib::BarrierLogRecord & barrierRecord);

            ktl::StatusCode ReplicateBarrier(LogRecordLib::BarrierLogRecord & record);

            ktl::Task ScheduleProcessingOnPrimary(LogRecordLib::BarrierLogRecord & record);

            ktl::Task TruncateHeadIfNecessary(bool addedTruncateHead);

            void InvokeLogicalRecordProcessedCallback(LogRecordLib::LogicalLogRecord & logicalRecord);

            void InvokePhysicalRecordProcessedCallback(LogRecordLib::PhysicalLogRecord & physicalRecord);

            void OnCompletePendingLogHeadTruncation(Data::LogRecordLib::TruncationState::Enum truncationState);
 
            void OnCompletePendingCheckpoint(
                ktl::StatusCode status,
                Data::LogRecordLib::CheckpointState::Enum checkpointState);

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
