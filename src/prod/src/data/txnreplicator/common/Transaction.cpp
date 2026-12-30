// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "TransactionCore.h"
#include "data/utilities/StatusConverter.h"
#include "AbortReason.h"
#include "TransactionStateMachine.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace TxnReplicator;
using namespace Data::Utilities;

Transaction::Transaction(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : TransactionBase(transactionId, isPrimaryTransaction)
    , isReplicatorAbortingBadTransaction_(false)
    , visibilityLsn_(FABRIC_INVALID_SEQUENCE_NUMBER)
    , firstOperation_()
    , transactionManagerForUnregistering_()
    , commitLatencyWatch_()
{
}

Transaction::Transaction(
    /* [in] */ ITransactionManager & replicator,
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : TransactionBase(replicator, transactionId, isPrimaryTransaction)
    , isReplicatorAbortingBadTransaction_(false)
    , visibilityLsn_(FABRIC_INVALID_SEQUENCE_NUMBER)
    , firstOperation_()
    , transactionManagerForUnregistering_()
    , commitLatencyWatch_()
{
    ktl::StatusCode status = replicator.GetWeakIfRef(transactionManagerForUnregistering_);
    ASSERT_IFNOT(ktl::status::succeeded(status) == true, "Could not get reference to replicator object: {0}", status);
}

Transaction::~Transaction()
{ 
}

Transaction::FirstOperation::FirstOperation(
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext)
    : metaData_(metaData)
    , undo_(undo)
    , redo_(redo)
    , context_(operationContext)
    , stateProviderId_(stateProviderId)
{
}

Transaction::FirstOperation::~FirstOperation()
{
}

Transaction::SPtr Transaction::CreateTransaction(
    /* [in] */ ITransactionManager & replicator,
    /* [in] */ KAllocator & allocator)
{
    std::int64_t id = TransactionBase::CreateTransactionId();

    bool isPrimaryTx = replicator.Role == FABRIC_REPLICA_ROLE_PRIMARY;

    Transaction* pointer = _new(TRANSACTION_TAG, allocator) Transaction(
        replicator, 
        id, 
        isPrimaryTx);

    THROW_ON_ALLOCATION_FAILURE(pointer);

    return Transaction::SPtr(pointer);
}

Transaction::FirstOperation::CSPtr Transaction::FirstOperation::Create(
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const context,
    /* [in] */ KAllocator & allocator)
{
    Transaction::FirstOperation* pointer = _new(TRANSACTION_TAG, allocator) Transaction::FirstOperation(
        metaData,
        undo,
        redo,
        stateProviderId,
        context);
    
    THROW_ON_ALLOCATION_FAILURE(pointer);

    return Transaction::FirstOperation::CSPtr(pointer);;
}

void Transaction::Dispose()
{
    if (IsDisposed)
    {
        return;
    }

    ASSERT_IFNOT(
        IsValidTransaction == true,
        "IsValidTransaction == true");

    AbortDuringDispose();

    __super::Dispose();
}

ktl::StatusCode Transaction::AddOperation(
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    auto callback = [&]() {
        return PrivateAddOperation(metaData, undo, redo, stateProviderId, operationContext);
    };

    return StateMachine->OnAddOperation(callback);
}

ktl::StatusCode Transaction::Abort() noexcept
{
    ktl::StatusCode status = StateMachine->OnUserBeginAbort();

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    Awaitable<void> task = PrivateAbortTask();
    ToTask(task);

    return status;
}

void Transaction::AbortBadTransaction() noexcept
{
    //Ignore any errors as this is best effort as user can be attempting to abort/commit/add operation
    ktl::StatusCode status = StateMachine->OnSystemInternallyAbort();

    if (!ktl::status::succeeded(status))
    {
        return;
    }

    Awaitable<void> task = PrivateAbortTask();
    ToTask(task);
}

ktl::StatusCode Transaction::AbortDuringDispose() noexcept
{
    auto callback = [&]() {
        if (visibilityLsn_ != FABRIC_INVALID_SEQUENCE_NUMBER)
        {
            ITransactionManager::SPtr txMgr;
            ktl::StatusCode status = GetTransactionManager(txMgr);

            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            return txMgr->UnRegister(visibilityLsn_);
        }

        return STATUS_SUCCESS;
    };

    ktl::StatusCode status = StateMachine->OnUserDisposeBeginAbort(callback);

    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    Awaitable<void> task = PrivateAbortTask();
    ToTask(task);

    return status;
}

Awaitable<ktl::StatusCode> Transaction::GetVisibilitySequenceNumberAsync(/* [out] */ FABRIC_SEQUENCE_NUMBER & vsn) noexcept
{
    ktl::StatusCode status = StateMachine->OnBeginRead();

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await PrivateGetVisibilitySequenceNumberAsync(vsn);

    StateMachine->OnEndRead();

    co_return status;
}

Awaitable<ktl::StatusCode> Transaction::CommitAsync() noexcept
{
    ktl::StatusCode status = StateMachine->OnBeginCommit();

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await PrivateCommitAsync(Common::TimeSpan::MaxValue, CancellationToken::None);

    co_return status;
}

Awaitable<ktl::StatusCode> Transaction::CommitAsync(
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    ktl::StatusCode status = StateMachine->OnBeginCommit();

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await PrivateCommitAsync(timeout, cancellationToken);

    co_return status;
}

ktl::StatusCode Transaction::PrivateAddOperation(
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in] */ std::int64_t stateProviderId,
    /* [in][optional] */ OperationContext const * const operationContext) noexcept
{
    ktl::StatusCode result = ErrorIfNotPrimaryTransaction(IsPrimaryTransaction);

    if (!ktl::status::succeeded(result))
    {
        return result;
    }

    ITransactionManager::SPtr txMgr;
    result = GetTransactionManager(txMgr);

    if (!ktl::status::succeeded(result))
    {
        return result;
    }

    if (IsWriteTransaction == false)
    {
        result = txMgr->ErrorIfStateProviderIsNotRegistered(
            stateProviderId,
            TransactionId);

        if (!ktl::status::succeeded(result))
        {
            return result;
        }

        IsWriteTransaction = true;
        firstOperation_ = FirstOperation::Create(
            metaData,
            undo,
            redo,
            stateProviderId,
            operationContext,
            GetThisAllocator());

        return STATUS_SUCCESS;
    }

    if (firstOperation_ != nullptr)
    {
        result = txMgr->BeginTransaction(
            *this,
            firstOperation_->Metadata.RawPtr(),
            firstOperation_->Undo.RawPtr(),
            firstOperation_->Redo.RawPtr(),
            firstOperation_->StateProdiverId,
            firstOperation_->Context.RawPtr());

        if (!ktl::status::succeeded(result))
        {
            return result;
        }

        firstOperation_.Reset();
    }

    return txMgr->AddOperation(
        *this,
        metaData,
        undo,
        redo,
        stateProviderId,
        operationContext);
}

Awaitable<void> Transaction::PrivateAbortTask() noexcept
{
    KCoShared$ApiEntry()

    if (IsAtomicOperation == false && IsWriteTransaction == true)
    {
        co_await AbortTransactionAsync();
        co_return;
    }

    StateMachine->OnAbortSuccessful();
    co_return;
}

Awaitable<ktl::StatusCode> Transaction::AbortTransactionAsync() noexcept
{
    ASSERT_IFNOT(
        IsAtomicOperation == false && IsWriteTransaction == true,
        "Incompatible atomic and write xacts: {0} {1}", IsAtomicOperation, IsWriteTransaction);

    ITransactionManager::SPtr txMgr;
    ktl::StatusCode status = GetTransactionManager(txMgr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    if (firstOperation_ != nullptr)
    {
        if (firstOperation_->Context != nullptr)
        {
            status = txMgr->SingleOperationTransactionAbortUnlock(
                firstOperation_->StateProdiverId,
                *firstOperation_->Context);

            ASSERT_IFNOT(
                ktl::status::succeeded(status),
                "SingleOperationTransactionAbortUnlock is not expected to throw an exception for transaction {0}",
                this->TransactionId);
        }

        firstOperation_.Reset();
        StateMachine->OnAbortSuccessful();
        co_return status;
    }

    do
    {
        std::int64_t lsn = 0;
        status = co_await txMgr->AbortTransactionAsync(*this, lsn);

        if (ktl::status::succeeded(status))
        {
            StateMachine->OnAbortSuccessful();
            co_return status;
        }

        bool isRetriable = IsRetriableNTSTATUS(status);

        if (!isRetriable)
        {
            // Do not throw exception here as the caller might not be waiting
            // This is because abort is sync from the user's public API
            StateMachine->OnAbortFaulted();
            co_return status;
        }

        status = co_await KTimer::StartTimerAsync(GetThisAllocator(), TRANSACTION_TAG, RetryDelayMilliseconds, nullptr);
        TESTASSERT_IFNOT(ktl::status::succeeded(status), "Failed to create a timer during abort delay");

        RetryDelayMilliseconds *= 2;
    } while (true);

    co_return status;
}

Awaitable<ktl::StatusCode> Transaction::PrivateGetVisibilitySequenceNumberAsync(/* [out] */ std::int64_t & lsn) noexcept
{
    ITransactionManager::SPtr txMgr;
    ktl::StatusCode status = GetTransactionManager(txMgr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    if (visibilityLsn_ == FABRIC_INVALID_SEQUENCE_NUMBER)
    {
        status = co_await txMgr->RegisterAsync(visibilityLsn_);
    }

    lsn = visibilityLsn_;
    co_return status;
}

Awaitable<ktl::StatusCode> Transaction::PrivateCommitAsync(
    /* [in] */ Common::TimeSpan const & timeout,
    /* [in] */ CancellationToken const & cancellationToken) noexcept
{
    ITransactionManager::SPtr txMgr;
    ktl::StatusCode status = GetTransactionManager(txMgr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    if (IsAtomicOperation == false && IsWriteTransaction == true)
    {
        commitLatencyWatch_.Start();

        do
        {
            std::int64_t lsn;

            if (firstOperation_ != nullptr)
            {
                status = co_await txMgr->BeginTransactionAsync(
                    *this,
                    firstOperation_->Metadata.RawPtr(),
                    firstOperation_->Undo.RawPtr(),
                    firstOperation_->Redo.RawPtr(),
                    firstOperation_->StateProdiverId,
                    firstOperation_->Context.RawPtr(),
                    lsn);
            }
            else
            {
                status = co_await txMgr->CommitTransactionAsync(*this, lsn);
            }

            if (ktl::status::succeeded(status))
            {
                StateMachine->OnCommitSuccessful();
                co_return status;
            }

            bool isRetriable = IsRetriableNTSTATUS(status);

            if (!isRetriable)
            {
                StateMachine->OnCommitFaulted();
                co_return status;
            }

            bool isCancellationRequested = cancellationToken.IsCancellationRequested;
            if (isCancellationRequested ||
                commitLatencyWatch_.Elapsed > timeout)
            {
                StateMachine->OnCommitTimedoutOrCancelled();

                // Reset the commit latency watch in case user retries
                commitLatencyWatch_.Stop();
                commitLatencyWatch_.Reset();

                if (isCancellationRequested)
                {
                    co_return STATUS_CANCELLED;
                }

                co_return StatusConverter::Timeout;
            }

            status = co_await KTimer::StartTimerAsync(GetThisAllocator(), TRANSACTION_TAG, RetryDelayMilliseconds, nullptr);
            TESTASSERT_IFNOT(ktl::status::succeeded(status), "Failed to create a timer during commit delay");

            RetryDelayMilliseconds *= 2;
        } while (true);
    }

    // A readonly transaction or atomic operation is considered committed
    StateMachine->OnCommitSuccessful();

    co_return status;
}
