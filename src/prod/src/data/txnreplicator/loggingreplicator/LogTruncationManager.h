// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ReplicatedLogManager const & replicatedLogManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ KAllocator & allocator);

            ktl::Awaitable<void> BlockSecondaryPumpIfNeeded(/* [in] */ std::int64_t lastStableLsn) override;

            KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> GetOldTransactions(/* [in] */ TransactionMap & transactionMap) override;

            bool IsGoodLogHeadCandidate(/* [in] */ LogRecordLib::IndexingLogRecord & proposedLogHead);

            ReplicatedLogManager::IsGoodLogHeadCandidateCalculator GetGoodLogHeadCandidateCalculator() override;

            bool ShouldBlockOperationsOnPrimary() override;

            bool ShouldCheckpointOnPrimary(
                /* [in] */ TransactionMap & transactionMap,
                /* [out] */ KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> & abortTxList) override;

            bool ShouldCheckpointOnSecondary(/* [in] */ TransactionMap & transactionMap) override;

            bool ShouldIndex() override;

            bool ShouldTruncateHead() override;

            void ForceCheckpoint();

            void OnCheckpointCompleted(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ Data::LogRecordLib::CheckpointState::Enum checkpointState,
                /* [in] */ bool isRecoveredCheckpoint) override;

            void OnTruncationCompleted() override;

            void InitiatePeriodicCheckpoint() override;

            __declspec(property(get = get_PeriodicTruncationState)) PeriodicCheckpointTruncationState::Enum PeriodicCheckpointTruncationState;
            PeriodicCheckpointTruncationState::Enum get_PeriodicTruncationState() const override
            {
                return periodicCheckpointTruncationState_;
            }

            void Recover(
                /* [in] */ std::int64_t recoveredCheckpointTime,
                /* [in] */ std::int64_t recoveredTruncationTime) override;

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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ReplicatedLogManager const & replicatedLogManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            std::uint64_t GetBytesUsed(/* [in] */ LogRecordLib::LogRecord const & startingRecord);

            std::uint64_t GetCurrentTailPosition();

            //
            // Gets the min truncation amount threshold in bytes.
            //
            std::uint64_t GetMinTruncationAmountInBytes(/* [in] */ std::uint64_t checkpointThresholdInBytes);

            //
            // Gets the throttle threshold in bytes.
            // 0 MinLogSizeInMB indicates that CheckpointThresholdInMB / DefaultMinLogDivider needs to be used.
            //
            std::uint64_t GetThrottleThresholdInBytes(
                /* [in] */ std::int64_t throttleThresholdFactor,
                /* [in] */ std::uint64_t checkpointThresholdInBytes,
                /* [in] */ std::uint64_t minLogSizeInBytes);

            bool ShouldCheckpoint(
                /* [in] */ TransactionMap & transactionMap,
                /* [out] */ KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> & abortTxList);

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
