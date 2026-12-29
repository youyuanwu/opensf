// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct ITransactionManager
        : public ITransactionVersionManager
    {
        K_SHARED_INTERFACE(ITransactionManager)
        K_WEAKREF_INTERFACE(ITransactionManager)

    public:
        __declspec(property(get = get_Role)) FABRIC_REPLICA_ROLE Role;
        virtual FABRIC_REPLICA_ROLE get_Role() const = 0;

        // Create Transaction
        virtual ktl::StatusCode CreateTransaction(KSharedPtr<Transaction> & transaction) noexcept = 0;
        virtual ktl::StatusCode CreateAtomicOperation(KSharedPtr<AtomicOperation> & atomicOperation) noexcept = 0;
        virtual ktl::StatusCode CreateAtomicRedoOperation(KSharedPtr<AtomicRedoOperation> & atomicRedoOperation) noexcept = 0;

        virtual ktl::StatusCode SingleOperationTransactionAbortUnlock(
            std::int64_t stateProviderId,
            OperationContext const & operationContext) noexcept = 0;

        virtual ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
            std::int64_t stateProviderId,
            std::int64_t transactionId) noexcept = 0;

        virtual ktl::StatusCode BeginTransaction(
            Transaction & transaction,
            Data::Utilities::OperationData const * const metaData,
            Data::Utilities::OperationData const * const undo,
            Data::Utilities::OperationData const * const redo,
            std::int64_t stateProviderId,
            OperationContext const * const operationContext) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
            Transaction & transaction,
            Data::Utilities::OperationData const * const metaData,
            Data::Utilities::OperationData const * const undo,
            Data::Utilities::OperationData const * const redo,
            std::int64_t stateProviderId,
            OperationContext const * const operationContext,
            std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode AddOperation(
            Transaction & transaction,
            Data::Utilities::OperationData const * const metaData,
            Data::Utilities::OperationData const * const undo,
            Data::Utilities::OperationData const * const redo,
            std::int64_t stateProviderId,
            OperationContext const * const operationContext) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
            AtomicOperation & atomicOperation,
            Data::Utilities::OperationData const * const metaData,
            Data::Utilities::OperationData const * const undo,
            Data::Utilities::OperationData const * const redo,
            std::int64_t stateProviderId,
            OperationContext const * const operationContext,
            std::int64_t & lsn) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
            AtomicRedoOperation & atomicRedoOperation,
            Data::Utilities::OperationData const * const metaData,
            Data::Utilities::OperationData const * const redo,
            std::int64_t stateProviderId,
            OperationContext const * const operationContext,
            std::int64_t & lsn) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> CommitTransactionAsync(
            Transaction & transaction,
            std::int64_t & commitLsn) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> AbortTransactionAsync(
            Transaction & transaction,
            std::int64_t & abortLsn) noexcept = 0;
    };
}
