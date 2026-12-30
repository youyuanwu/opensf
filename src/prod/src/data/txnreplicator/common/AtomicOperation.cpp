// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "TransactionCore.h"
#include "AbortReason.h"
#include "TransactionStateMachine.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace TxnReplicator;
using namespace Data::Utilities;

AtomicOperation::AtomicOperation(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : TransactionBase(transactionId, isPrimaryTransaction)
{
}

AtomicOperation::AtomicOperation(
    /* [in] */ ITransactionManager & replicator,
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : TransactionBase(replicator, transactionId, isPrimaryTransaction)
{
}

AtomicOperation::~AtomicOperation()
{
}

AtomicOperation::SPtr AtomicOperation::CreateAtomicOperation(
    /* [in] */ ITransactionManager & replicator,
    /* [in] */ KAllocator & allocator)
{
    std::int64_t id = TransactionBase::CreateTransactionId();

    bool isPrimaryTx = replicator.Role == FABRIC_REPLICA_ROLE_PRIMARY;

    AtomicOperation* pointer = _new(TRANSACTION_TAG, allocator) AtomicOperation(
        replicator, 
        -id, 
        isPrimaryTx);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return AtomicOperation::SPtr(pointer);
}

AtomicOperation::SPtr AtomicOperation::CreateAtomicOperation(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction,
    /* [in] */ KAllocator & allocator)
{
    AtomicOperation* pointer = _new(TRANSACTION_TAG, allocator) AtomicOperation(
        transactionId,
        isPrimaryTransaction);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return AtomicOperation::SPtr(pointer);
}

Awaitable<ktl::StatusCode> AtomicOperation::AddOperationAsync(
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    ktl::StatusCode status = ErrorIfNotPrimaryTransaction(IsPrimaryTransaction);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    ITransactionManager::SPtr txMgr;
    status = GetTransactionManager(txMgr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = StateMachine->OnBeginAtomicOperationAddAsync();

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    std::int64_t lsn;
    status = co_await txMgr->AddOperationAsync(
        *this,
        metaData,
        undo,
        redo,
        stateProviderId,
        operationContext,
        lsn);

    if (ktl::status::succeeded(status))
    {
        StateMachine->OnAtomicOperationSuccess();
        co_return status;
    }

    if (IsRetriableNTSTATUS(status))
    {
        StateMachine->OnAtomicOperationRetry();
    }
    else
    {
        StateMachine->OnAtomicOperationFaulted();
    }

    co_return status;
}
