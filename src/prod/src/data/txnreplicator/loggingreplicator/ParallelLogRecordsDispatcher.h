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
                Utilities::PartitionedReplicaId const & traceId,
                IOperationProcessor & processor,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                KAllocator & allocator);

        protected:

            ktl::Awaitable<bool> ProcessLoggedRecords() override;

        private:

            typedef KSharedArray<LogRecordLib::TransactionLogRecord::SPtr>::SPtr TransactionChainSPtr;

            ParallelLogRecordsDispatcher(
                Utilities::PartitionedReplicaId const & traceId,
                IOperationProcessor & processor,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            ktl::Awaitable<void> ProcessAtomicOperation(LogRecordLib::LogRecord & atomicOperation);

            void ProcessConcurrentTransactions(std::unordered_map<std::int64_t, TransactionChainSPtr> & concurrentTransactions);

            void ProcessConcurrentAtomicOperations(KArray<LogRecordLib::LogRecord::SPtr> & atomicOperations);

            //
            // Dispatches apply for a single transaction in order
            //
            ktl::Task ProcessSpawnedTransaction(TransactionChainSPtr & transaction);

            ktl::Task ProcessSpawnedAtomicOperation(LogRecordLib::LogRecord & atomicOperation);

            //
            // Invoked after processing a transaction or atomic operation
            //
            void ProcessedSpawnedTransaction();

            //
            // Dispatches apply for a single transaction in order
            //
            ktl::Awaitable<void> ProcessTransaction(TransactionChainSPtr & transaction);

            //
            // Determines the parallel apply logic amongst a set of unrelated transactions
            //
            ktl::Awaitable<std::int32_t> SeparateTransactions();

            KArray<LogRecordLib::LogRecord::SPtr> concurrentRecords_;
            std::uint32_t processingIndex_;
        };
    }
}
