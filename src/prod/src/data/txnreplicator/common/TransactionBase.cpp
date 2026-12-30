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
using Data::Utilities::StatusConverter;

std::uint32_t const TransactionBase::MaxRetryDelayMilliseconds = 4096;
std::int64_t TransactionBase::lastTransactionId_ = KDateTime::Now();
std::mutex TransactionBase::transactionIdLock_;

TransactionBase::TransactionBase(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : KObject()
    , KShared()
    , transactionId_(transactionId)
    , isPrimaryTransaction_(isPrimaryTransaction)
    , lockContexts_(GetThisAllocator())
    , transactionManager_()
    , isWriteTransaction_(false)
    , retryDelay_(32)
    , commitLsn_(FABRIC_INVALID_SEQUENCE_NUMBER)
    , transactionManagerLock_()
    , state_(TransactionState::Enum::Active)
    , stateMachine_(TransactionStateMachine::Create(transactionId_, GetThisAllocator()).RawPtr())
    , isDisposed_(false)
{
    THROW_ON_CONSTRUCTOR_FAILURE(lockContexts_);
}

TransactionBase::TransactionBase(
    /* [in] */ ITransactionManager & replicator,
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction)
    : KObject()
    , KShared()
    , transactionId_(transactionId)
    , isPrimaryTransaction_(isPrimaryTransaction)
    , lockContexts_(GetThisAllocator())
    , transactionManager_()
    , isWriteTransaction_(false)
    , retryDelay_(32)
    , commitLsn_(FABRIC_INVALID_SEQUENCE_NUMBER)
    , transactionManagerLock_()
    , state_(TransactionState::Enum::Active)
    , stateMachine_(TransactionStateMachine::Create(transactionId_, GetThisAllocator()).RawPtr())
    , isDisposed_(false)
{
    THROW_ON_CONSTRUCTOR_FAILURE(lockContexts_);

    ktl::StatusCode status = replicator.GetWeakIfRef(transactionManager_);
    ASSERT_IFNOT(ktl::status::succeeded(status), "Could not get reference to replicator object: {0}", status);
}

TransactionBase::~TransactionBase()
{
    if (isPrimaryTransaction_ == true)
    {
        TESTASSERT_IFNOT(isDisposed_, "Transaction {0} not disposed on primary", transactionId_);
    }
    
    if (!isDisposed_)
    {
        for (std::uint32_t i = 0; i < lockContexts_.Count(); i++)
        {
            if (lockContexts_[i]->IsTrackingContext() == false)
            {
                lockContexts_[i]->Unlock();
            }
        }
    }
}

std::int64_t TransactionBase::CreateTransactionId()
{
    std::int64_t transactionId = KDateTime::Now();

    K_LOCK_BLOCK(transactionIdLock_)
    {
        if (transactionId > lastTransactionId_)
        {
            lastTransactionId_ = transactionId;
        }
        else
        {
            ++lastTransactionId_;
            transactionId = lastTransactionId_;
        }
    }

    return transactionId;
}

TransactionBase::SPtr TransactionBase::CreateTransaction(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ bool isPrimaryTransaction,
    /* [in] */ KAllocator & allocator)
{
    std::int64_t positiveTransactionId;
    TransactionBase::SPtr transaction;

    if (transactionId >= 0)
    {
        positiveTransactionId = transactionId;
        transaction = _new(TRANSACTION_TAG, allocator) Transaction(transactionId, isPrimaryTransaction);
        THROW_ON_ALLOCATION_FAILURE(transaction);
    }
    else
    {
        positiveTransactionId = -transactionId;
        transaction = _new(TRANSACTION_TAG, allocator) AtomicOperation(transactionId, isPrimaryTransaction);
        THROW_ON_ALLOCATION_FAILURE(transaction);
    }

    K_LOCK_BLOCK(transactionIdLock_)
    {
        if (positiveTransactionId > lastTransactionId_)
        {
            lastTransactionId_ = positiveTransactionId;
        }
    }

    return transaction;
}

TransactionState::Enum TransactionBase::get_State()
{
    return stateMachine_.Get()->State;
}

TransactionStateMachine::SPtr TransactionBase::get_StateMachine()
{
    return stateMachine_.Get();
}

ktl::StatusCode TransactionBase::GetTransactionManager(ITransactionManager::SPtr & result)
{
    ITransactionManager::SPtr local;

    K_LOCK_BLOCK(transactionManagerLock_)
    {
        if (transactionManager_ != nullptr)
        {
            local = transactionManager_->TryGetTarget();
        }
    }

    if (local == nullptr)
    {
        return StatusConverter::ObjectClosed;
    }

    result = local;
    return STATUS_SUCCESS;
}

void TransactionBase::Dispose()
{
    if (isDisposed_)
    {
        return;
    }

    ASSERT_IFNOT(IsValidTransaction, "Transaction {0} not valid during dispose", transactionId_);

    for (std::uint32_t i = 0; i < lockContexts_.Count(); i++)
    {
        if (lockContexts_[i]->IsTrackingContext() == false)
        {
            lockContexts_[i]->Unlock();
        }
    }
    
    isDisposed_ = true;
}

void TransactionBase::set_CommitSequenceNumber(FABRIC_SEQUENCE_NUMBER value)
{
    ASSERT_IFNOT(
        commitLsn_ == FABRIC_INVALID_SEQUENCE_NUMBER,
        "Commit sequence number can only be set once, current value: {0}", commitLsn_);
    
    ASSERT_IFNOT(value > 0, "Commit sequence number must be positive: {0}", value);

    commitLsn_ = value;
}

bool TransactionBase::IsRetriableException(Exception const & e)
{
    return IsRetriableNTSTATUS(e.GetStatus());
}

bool TransactionBase::IsRetriableNTSTATUS(
    /* [in] */ ktl::StatusCode status) noexcept
{
    return status == StatusConverter::NoWriteQuorum ||
        status == StatusConverter::ReconfigurationPending ||
        status == StatusConverter::ReplicationQueueFull ||
        status == StatusConverter::ServiceTooBusy;
}

bool TransactionBase::operator==(TransactionBase const &other) const
{
    return
        this->transactionId_ == other.transactionId_ &&
        this->isPrimaryTransaction_ == other.isPrimaryTransaction_;
}

bool TransactionBase::operator>(TransactionBase const &other) const
{
    return this->transactionId_ > other.transactionId_;
}

bool TransactionBase::operator>=(TransactionBase const &other) const
{
    return this->transactionId_ > other.transactionId_;
}

bool TransactionBase::operator<(TransactionBase const &other) const
{
    return !(*this >= other);
}

bool TransactionBase::operator<=(TransactionBase const &other) const
{
    return !(*this > other);
}

bool TransactionBase::operator!=(TransactionBase const &other) const
{
    return !(*this == other);
}

ktl::StatusCode TransactionBase::AddLockContext(
    /* [in] */ LockContext & lockContext) noexcept
{
    return lockContexts_.Append(&lockContext);
}

ktl::StatusCode TransactionBase::ErrorIfNotPrimaryTransaction(bool isPrimaryTransaction)
{
    if (isPrimaryTransaction == false)
    {
        return StatusConverter::TransactionNotActive;
    }

    return STATUS_SUCCESS;
}
