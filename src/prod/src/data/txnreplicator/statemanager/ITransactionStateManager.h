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
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ TxnReplicator::OperationContext const & operationContext) noexcept = 0;

            virtual ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t transactionId) noexcept = 0;

            // Api for single operation transaction optimization where begin, first operation and end is encoded in one API.
            virtual ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const  undo,
                /* [in][optional] */ Utilities::OperationData const * const  redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & commitLsn) noexcept = 0;

            virtual ktl::StatusCode BeginTransaction(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const  undo,
                /* [in][optional] */ Utilities::OperationData const * const  redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) = 0;

            virtual ktl::StatusCode AddOperation(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const  undo,
                /* [in][optional] */ Utilities::OperationData const * const  redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) = 0;

            virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicOperation & atomicOperation,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const  undo,
                /* [in][optional] */ Utilities::OperationData const * const  redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & commitLsn) noexcept = 0;

            virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ Utilities::OperationData const * const metaData,
                /* [in][optional] */ Utilities::OperationData const * const  redo,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & commitLsn) noexcept = 0;
        };
    }
}
