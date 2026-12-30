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
        virtual ktl::StatusCode CreateTransaction(/* [out] */ KSharedPtr<Transaction> & transaction) noexcept = 0;
        virtual ktl::StatusCode CreateAtomicOperation(/* [out] */ KSharedPtr<AtomicOperation> & atomicOperation) noexcept = 0;
        virtual ktl::StatusCode CreateAtomicRedoOperation(KSharedPtr<AtomicRedoOperation> & atomicRedoOperation) noexcept = 0;

        virtual ktl::StatusCode SingleOperationTransactionAbortUnlock(
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ OperationContext const & operationContext) noexcept = 0;

        virtual ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ std::int64_t transactionId) noexcept = 0;

        virtual ktl::StatusCode BeginTransaction(
            /* [in] */ Transaction & transaction,
            /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
            /* [in][optional] */ Data::Utilities::OperationData const * const undo,
            /* [in][optional] */ Data::Utilities::OperationData const * const redo,
            /* [in] */ std::int64_t stateProviderId,
            /* [in][optional] */ OperationContext const * const operationContext) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
            /* [in] */ Transaction & transaction,
            /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
            /* [in][optional] */ Data::Utilities::OperationData const * const undo,
            /* [in][optional] */ Data::Utilities::OperationData const * const redo,
            /* [in] */ std::int64_t stateProviderId,
            /* [in][optional] */ OperationContext const * const operationContext,
            /* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode AddOperation(
            /* [in] */ Transaction & transaction,
            /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
            /* [in][optional] */ Data::Utilities::OperationData const * const undo,
            /* [in][optional] */ Data::Utilities::OperationData const * const redo,
            /* [in] */ std::int64_t stateProviderId,
            /* [in][optional] */ OperationContext const * const operationContext) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
            /* [in] */ AtomicOperation & atomicOperation,
            /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
            /* [in][optional] */ Data::Utilities::OperationData const * const undo,
            /* [in][optional] */ Data::Utilities::OperationData const * const redo,
            /* [in] */ std::int64_t stateProviderId,
            /* [in][optional] */ OperationContext const * const operationContext,
            /* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
            /* [in] */ AtomicRedoOperation & atomicRedoOperation,
            /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
            /* [in][optional] */ Data::Utilities::OperationData const * const redo,
            /* [in] */ std::int64_t stateProviderId,
            /* [in][optional] */ OperationContext const * const operationContext,
            /* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> CommitTransactionAsync(
            /* [in] */ Transaction & transaction,
            /* [out] */ std::int64_t & commitLsn) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> AbortTransactionAsync(
            /* [in] */ Transaction & transaction,
            /* [out] */ std::int64_t & abortLsn) noexcept = 0;
    };
}
