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
        // Core logic of determining the order in which transactions are dispatched to the user
        // Also determines the parallel applies that can be dispatched to the user
        //
        class ParallelLogRecordsDispatcher
            : public LogRecordsDispatcher
        {
            K_FORCE_SHARED(ParallelLogRecordsDispatcher)

        public:

            static LogRecordsDispatcher::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ IOperationProcessor & processor,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ KAllocator & allocator);

        protected:

            ktl::Awaitable<bool> ProcessLoggedRecords() override;

        private:

            typedef KSharedArray<LogRecordLib::TransactionLogRecord::SPtr>::SPtr TransactionChainSPtr;

            ParallelLogRecordsDispatcher(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ IOperationProcessor & processor,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            ktl::Awaitable<void> ProcessAtomicOperation(/* [in] */ LogRecordLib::LogRecord & atomicOperation);

            void ProcessConcurrentTransactions(/* [in] */ std::unordered_map<std::int64_t, TransactionChainSPtr> & concurrentTransactions);

            void ProcessConcurrentAtomicOperations(/* [in] */ KArray<LogRecordLib::LogRecord::SPtr> & atomicOperations);

            //
            // Dispatches apply for a single transaction in order
            //
            ktl::Task ProcessSpawnedTransaction(/* [in] */ TransactionChainSPtr & transaction);

            ktl::Task ProcessSpawnedAtomicOperation(/* [in] */ LogRecordLib::LogRecord & atomicOperation);

            //
            // Invoked after processing a transaction or atomic operation
            //
            void ProcessedSpawnedTransaction();

            //
            // Dispatches apply for a single transaction in order
            //
            ktl::Awaitable<void> ProcessTransaction(/* [in] */ TransactionChainSPtr & transaction);

            //
            // Determines the parallel apply logic amongst a set of unrelated transactions
            //
            ktl::Awaitable<std::int32_t> SeparateTransactions();

            KArray<LogRecordLib::LogRecord::SPtr> concurrentRecords_;
            std::uint32_t processingIndex_;
        };
    }
}
