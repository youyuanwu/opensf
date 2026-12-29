// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // Manages transaction state 
        //
        class TransactionManager final
            : public KObject<TransactionManager>
            , public KShared<TransactionManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(TransactionManager)

        public:
 
            static TransactionManager::SPtr Create(
                Utilities::PartitionedReplicaId const & traceId,
                RecoveredOrCopiedCheckpointState const & recoveredOrCopiedCheckpointLsn,
                TransactionMap & transactionMap,
                CheckpointManager & checkpointManager,
                ReplicatedLogManager & replicatedLogManager,
                OperationProcessor & operationProcessor,
                LogRecordLib::InvalidLogRecords & invalidLogRecords,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                KAllocator & allocator);

            __declspec(property(get = get_TransactionMap)) TransactionMap::SPtr TransactionMapObject;
            TransactionMap::SPtr get_TransactionMap() const
            {
                // Never re-assigned after construction. Safe to read
                return transactionMap_;
            }

            void CreateTransactionState(
                TxnReplicator::Epoch const & tailEpoch,
                LogRecordLib::TransactionLogRecord & record) noexcept;

            ktl::Awaitable<ktl::StatusCode> AbortTransactionAsync(
                TxnReplicator::Transaction & transaction,
                std::int64_t & abortLsn) noexcept;

            ktl::StatusCode AddOperation(
                TxnReplicator::Transaction & transaction,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext) noexcept;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicOperation & atomicOperation,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & commitLsn) noexcept;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & commitLsn) noexcept;

            ktl::StatusCode BeginTransaction(
                TxnReplicator::Transaction & transaction,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext) noexcept;

            ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                TxnReplicator::Transaction & transaction,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & commitLsn) noexcept;

            ktl::Awaitable<ktl::StatusCode> CommitTransactionAsync(
                TxnReplicator::Transaction & transaction,
                std::int64_t & commitLsn) noexcept;

            ktl::Awaitable<ktl::StatusCode> EndTransactionAsync(
                TxnReplicator::TransactionBase & transaction,
                bool isCommitted,
                bool isThisReplicaTransaction,
                LogRecordLib::EndTransactionLogRecord::SPtr & result) noexcept;

        private:

            // Interval at which to update the configuration values
            static const Common::TimeSpan ConfigUpdateIntervalInSeconds;

            TransactionManager(
                Utilities::PartitionedReplicaId const & traceId,
                RecoveredOrCopiedCheckpointState const & recoveredOrCopiedCheckpointLsn,
                TransactionMap & transactionMap,
                CheckpointManager & checkpointManager,
                ReplicatedLogManager & replicatedLogManager,
                OperationProcessor & operationProcessor,
                LogRecordLib::InvalidLogRecords & invalidLogRecords,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters);

            ktl::StatusCode InitiateLogicalRecordProcessingOnPrimary(LogRecordLib::LogicalLogRecord & record) noexcept;

            ktl::Task ProcessLogicalRecordOnPrimary(LogRecordLib::TransactionLogRecord & record);

            ktl::Awaitable<ktl::StatusCode> ProcessLogicalRecordOnPrimaryAsync(LogRecordLib::TransactionLogRecord & record) noexcept;

            ktl::StatusCode ReplicateAndLogLogicalRecord(LogRecordLib::TransactionLogRecord & record) noexcept;

            void InvokeUnlockCallback(LogRecordLib::TransactionLogRecord & record) noexcept;

            // Pointer to a config object shared throughout this replicator instance
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;

            // Refers to the last update of class values from the shared config object
            Common::Stopwatch configUpdateStopWatch_;

            RecoveredOrCopiedCheckpointState::CSPtr recoveredOrCopiedCheckpointState_;
            TransactionMap::SPtr transactionMap_;
            CheckpointManager::SPtr checkpointManager_;
            ReplicatedLogManager::SPtr replicatedLogManager_;
            OperationProcessor::SPtr operationProcessor_;
            LogRecordLib::InvalidLogRecords::SPtr invalidLogRecords_;

            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;
        };
    }
}
