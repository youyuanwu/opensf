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

AtomicRedoOperation::AtomicRedoOperation(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : TransactionBase(transactionId, isPrimaryTransaction)
{
}

AtomicRedoOperation::AtomicRedoOperation(
    /* [in] */ ITransactionManager & replicator,
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : TransactionBase(replicator, transactionId, isPrimaryTransaction)
{
}

AtomicRedoOperation::~AtomicRedoOperation()
{
}

AtomicRedoOperation::SPtr AtomicRedoOperation::CreateAtomicRedoOperation(
    /* [in] */ ITransactionManager & replicator,
    /* [in] */ KAllocator & allocator)
{
    std::int64_t id = TransactionBase::CreateTransactionId();

    bool isPrimaryTx = replicator.Role == FABRIC_REPLICA_ROLE_PRIMARY;

    AtomicRedoOperation* pointer = _new(TRANSACTION_TAG, allocator) AtomicRedoOperation(
        replicator, 
        -id, 
        isPrimaryTx);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return AtomicRedoOperation::SPtr(pointer);
}

AtomicRedoOperation::SPtr AtomicRedoOperation::CreateAtomicRedoOperation(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction,
    /* [in] */ KAllocator & allocator)
{
    ASSERT_IFNOT(transactionId < 0, "Invalid xact id creating atomic redo op: {0}", transactionId);

    AtomicRedoOperation* pointer = _new(TRANSACTION_TAG, allocator) AtomicRedoOperation(
        transactionId, 
        isPrimaryTransaction);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return AtomicRedoOperation::SPtr(pointer);
}

Awaitable<ktl::StatusCode> AtomicRedoOperation::AddOperationAsync(
    /* [in][optional] */ OperationData const * const metaData,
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
        redo,
        stateProviderId,
        operationContext,
        lsn);

    if (ktl::status::succeeded(status))
    {
        StateMachine->OnAtomicOperationSuccess();

        co_return status;
    }
    
    if(IsRetriableNTSTATUS(status))
    {
        StateMachine->OnAtomicOperationRetry();
    }
    else
    {
        StateMachine->OnAtomicOperationFaulted();
    }

    co_return status;
}
