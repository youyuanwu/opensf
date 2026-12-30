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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ RecoveredOrCopiedCheckpointState const & recoveredOrCopiedCheckpointLsn,
                /* [in] */ TransactionMap & transactionMap,
                /* [in] */ CheckpointManager & checkpointManager,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ OperationProcessor & operationProcessor,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ KAllocator & allocator);

            __declspec(property(get = get_TransactionMap)) TransactionMap::SPtr TransactionMapObject;
            TransactionMap::SPtr get_TransactionMap() const
            {
                // Never re-assigned after construction. Safe to read
                return transactionMap_;
            }

            void CreateTransactionState(
                /* [in] */ TxnReplicator::Epoch const & tailEpoch,
                /* [in] */ LogRecordLib::TransactionLogRecord & record) noexcept;

            ktl::Awaitable<ktl::StatusCode> AbortTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [out] */ std::int64_t & abortLsn) noexcept;

            ktl::StatusCode AddOperation(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const undo,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) noexcept;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicOperation & atomicOperation,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const undo,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & commitLsn) noexcept;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & commitLsn) noexcept;

            ktl::StatusCode BeginTransaction(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const undo,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) noexcept;

            ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const undo,
                /* [in][optional] */ Utilities::OperationData const * const redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & commitLsn) noexcept;

            ktl::Awaitable<ktl::StatusCode> CommitTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [out] */ std::int64_t & commitLsn) noexcept;

            ktl::Awaitable<ktl::StatusCode> EndTransactionAsync(
                /* [in] */ TxnReplicator::TransactionBase & transaction,
                /* [in] */ bool isCommitted,
                /* [in] */ bool isThisReplicaTransaction,
                /* [out] */ LogRecordLib::EndTransactionLogRecord::SPtr & result) noexcept;

        private:

            // Interval at which to update the configuration values
            static const Common::TimeSpan ConfigUpdateIntervalInSeconds;

            TransactionManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ RecoveredOrCopiedCheckpointState const & recoveredOrCopiedCheckpointLsn,
                /* [in] */ TransactionMap & transactionMap,
                /* [in] */ CheckpointManager & checkpointManager,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ OperationProcessor & operationProcessor,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters);

            ktl::StatusCode InitiateLogicalRecordProcessingOnPrimary(/* [in] */ LogRecordLib::LogicalLogRecord & record) noexcept;

            ktl::Task ProcessLogicalRecordOnPrimary(/* [in] */ LogRecordLib::TransactionLogRecord & record);

            ktl::Awaitable<ktl::StatusCode> ProcessLogicalRecordOnPrimaryAsync(/* [in] */ LogRecordLib::TransactionLogRecord & record) noexcept;

            ktl::StatusCode ReplicateAndLogLogicalRecord(/* [in] */ LogRecordLib::TransactionLogRecord & record) noexcept;

            void InvokeUnlockCallback(/* [in] */ LogRecordLib::TransactionLogRecord & record) noexcept;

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
