// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        struct ITransactionStateManager
        {
            K_SHARED_INTERFACE(ITransactionStateManager)
            K_WEAKREF_INTERFACE(ITransactionStateManager)

        public:
            virtual ktl::StatusCode SingleOperationTransactionAbortUnlock(
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const & operationContext) noexcept = 0;

            virtual ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
                std::int64_t stateProviderId,
                std::int64_t transactionId) noexcept = 0;

            // Api for single operation transaction optimization where begin, first operation and end is encoded in one API.
            virtual ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                TxnReplicator::Transaction & transaction,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const  undo,
                Utilities::OperationData const * const  redo,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & commitLsn) noexcept = 0;

            virtual ktl::StatusCode BeginTransaction(
                TxnReplicator::Transaction & transaction,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const  undo,
                Utilities::OperationData const * const  redo,
                TxnReplicator::OperationContext const * const operationContext) = 0;

            virtual ktl::StatusCode AddOperation(
                TxnReplicator::Transaction & transaction,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const  undo,
                Utilities::OperationData const * const  redo,
                TxnReplicator::OperationContext const * const operationContext) = 0;

            virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicOperation & atomicOperation,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const  undo,
                Utilities::OperationData const * const  redo,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & commitLsn) noexcept = 0;

            virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                std::int64_t stateProviderId,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const  redo,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & commitLsn) noexcept = 0;
        };
    }
}
