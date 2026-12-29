// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class LogTruncationManager final
            : public ILogTruncationManager
            , public KObject<LogTruncationManager>
            , public KShared<LogTruncationManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(LogTruncationManager)
            K_SHARED_INTERFACE_IMP(ILogTruncationManager)

        public:
            static LogTruncationManager::SPtr Create(
                Utilities::PartitionedReplicaId const & traceId,
                ReplicatedLogManager const & replicatedLogManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                KAllocator & allocator);

            ktl::Awaitable<void> BlockSecondaryPumpIfNeeded(std::int64_t lastStableLsn) override;

            KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> GetOldTransactions(TransactionMap & transactionMap) override;

            bool IsGoodLogHeadCandidate(LogRecordLib::IndexingLogRecord & proposedLogHead);

            ReplicatedLogManager::IsGoodLogHeadCandidateCalculator GetGoodLogHeadCandidateCalculator() override;

            bool ShouldBlockOperationsOnPrimary() override;

            bool ShouldCheckpointOnPrimary(
                TransactionMap & transactionMap,
                KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> & abortTxList) override;

            bool ShouldCheckpointOnSecondary(TransactionMap & transactionMap) override;

            bool ShouldIndex() override;

            bool ShouldTruncateHead() override;

            void ForceCheckpoint();

            void OnCheckpointCompleted(
                ktl::StatusCode status,
                Data::LogRecordLib::CheckpointState::Enum checkpointState,
                bool isRecoveredCheckpoint) override;

            void OnTruncationCompleted() override;

            void InitiatePeriodicCheckpoint() override;

            __declspec(property(get = get_PeriodicTruncationState)) PeriodicCheckpointTruncationState::Enum PeriodicCheckpointTruncationState;
            PeriodicCheckpointTruncationState::Enum get_PeriodicTruncationState() const override
            {
                return periodicCheckpointTruncationState_;
            }

            void Recover(
                std::int64_t recoveredCheckpointTime,
                std::int64_t recoveredTruncationTime) override;

        private:
            
            static const std::uint32_t ThrottleAfterPendingCheckpointCount;

            // If an old transaction blocks checkpoint, it gets aborted.
            // The transaction record offset must be older by this factor of the current log usage
            static const std::uint32_t AbortOldTxFactor;
            static const std::uint32_t MBtoBytesMultiplier;

            // Factor used for deciding whether it is worth truncating.
            static const std::uint32_t MinTruncationFactor;
            static const std::uint32_t NumberOfIndexRecordsPerCheckpoint;

            // Interval at which to update the configuration values
            static const Common::TimeSpan ConfigUpdateIntervalInSeconds;

            LogTruncationManager(
                Utilities::PartitionedReplicaId const & traceId,
                ReplicatedLogManager const & replicatedLogManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            std::uint64_t GetBytesUsed(LogRecordLib::LogRecord const & startingRecord);

            std::uint64_t GetCurrentTailPosition();

            //
            // Gets the min truncation amount threshold in bytes.
            //
            std::uint64_t GetMinTruncationAmountInBytes(std::uint64_t checkpointThresholdInBytes);

            //
            // Gets the throttle threshold in bytes.
            // 0 MinLogSizeInMB indicates that CheckpointThresholdInMB / DefaultMinLogDivider needs to be used.
            //
            std::uint64_t GetThrottleThresholdInBytes(
                int64 throttleThresholdFactor,
                std::uint64_t checkpointThresholdInBytes,
                std::uint64_t minLogSizeInBytes);

            bool ShouldCheckpoint(
                TransactionMap & transactionMap,
                KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> & abortTxList);

            // Updates the configuration values if the set duration has passed
            void RefreshConfigurationValues(bool forceRefresh = false);

            // Initiates periodic checkpoint if the configured interval has passed
            bool ShouldInitiatePeriodicCheckpoint();

            // Initiates periodic truncation if a periodic checkpoint has completed
            bool ShouldInitiatePeriodicTruncation();

            // Pointer to a config object shared throughout this replicator instance
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;

            // Refers to the last update of class values from the shared config object
            Common::Stopwatch configUpdateStopWatch_;

            // We try to checkpoint after this size of non-checkpointed data
            std::uint64_t checkpointIntervalBytes_;

            // Minimum size of the log we would like to keep.
            std::uint64_t minLogSizeInBytes_;

            // We try to truncate the log when it reaches this usage
            std::uint64_t truncationThresholdInBytes_;

            // Size of the log at which throttling will be initiated.
            std::uint64_t throttleAtLogUsageBytes_;

            // Minimum size of the log we would like to keep.
            std::uint64_t minTruncationAmountInBytes_;

            // We try to insert an indexing log record after this size of log since the last index log record.
            std::uint64_t indexIntervalBytes_;

            // Threshold above which in-flight transactions will start getting aborted.
            std::uint64_t txnAbortThresholdInBytes_;

            ReplicatedLogManager::CSPtr replicatedLogManager_;

            Common::atomic_bool forceCheckpoint_;

            PeriodicCheckpointTruncationState::Enum periodicCheckpointTruncationState_;
        };
    }
}
