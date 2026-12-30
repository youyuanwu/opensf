// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "Common/EnumTrace.h"
#include "Common/VariableArgument.h"
#include "data/utilities/UtilityBase.h"
#include "data/utilities/StatusConverter.h"
#include "AbortReason.h"
#include "TransactionState.h"
#include "TransactionStateMachine.h"

import std;
import opensf.common.tracing;

using Data::Utilities::StatusConverter;
using namespace TxnReplicator;

TransactionStateMachine::SPtr TransactionStateMachine::Create(
    /* [in] */ std::int64_t transactionId,
    /* [in] */ KAllocator & allocator)
{
    TransactionStateMachine * pointer = _new(TRANSACTION_TAG, allocator) TransactionStateMachine(transactionId);

    THROW_ON_ALLOCATION_FAILURE(pointer);

    return TransactionStateMachine::SPtr(pointer);
}

TransactionStateMachine::TransactionStateMachine(/* [in] */ std::int64_t transactionId)
    : KObject()
    , KShared()
    , txId_(transactionId)
    , state_(TransactionState::Enum::Active)
    , stateLock_()
    , abortReason_(AbortReason::Enum::Invalid)
{
}

TransactionStateMachine::~TransactionStateMachine()
{
}

ktl::StatusCode TransactionStateMachine::OnBeginAtomicOperationAddAsync() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        if (state_ != TransactionState::Enum::Active)
        {
            ktl::StatusCode status = ValidateStateCallerHoldsLock();

            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        }

        state_ = TransactionState::Enum::Committing;
    }

    return STATUS_SUCCESS;
}

void TransactionStateMachine::OnAtomicOperationSuccess() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Committing,
            "Transcation state during OnAtomicOperationSuccess must be Committing. It is {0} for transaction id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Committed;
    }
}

void TransactionStateMachine::OnAtomicOperationFaulted() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Committing,
            "Transcation state during OnAtomicOperationFaulted must be Committing. It is {0} for transcation id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Faulted;
    }
}

void TransactionStateMachine::OnAtomicOperationRetry() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Committing,
            "Transaction state during OnAtomicOperationRetry must be Committing. It is {0} for transaction id {1}",
            state_,
            txId_);

        TransactionState::Enum::Active;
    }
}

ktl::StatusCode TransactionStateMachine::OnBeginRead() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        if (state_ != TransactionState::Enum::Active)
        {
            ktl::StatusCode status = ValidateStateCallerHoldsLock();

            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        }

        state_ = TransactionState::Enum::Reading;
    }

    return STATUS_SUCCESS;
}

void TransactionStateMachine::OnEndRead() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Reading,
            "Transaction state during OnEndRead must be Reading. It is {0} for transaction id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Active;
    }
}

ktl::StatusCode TransactionStateMachine::OnBeginCommit() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        if (state_ != TransactionState::Enum::Active)
        {
            ktl::StatusCode status = ValidateStateCallerHoldsLock();

            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        }

        state_ = TransactionState::Enum::Committing;
    }

    return STATUS_SUCCESS;
}

void TransactionStateMachine::OnCommitTimedoutOrCancelled() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Committing,
            "Transaction state during OnCommitTimedoutOrCancelled must be Committing. It is {0} for transaction id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Active;
    }
}

void TransactionStateMachine::OnCommitFaulted() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Committing,
            "Transaction state during OnCommitFaulted must be Committing. It is {0} for transaction id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Faulted;
    }
}

void TransactionStateMachine::OnCommitSuccessful() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Committing,
            "Transaction state during OnCommitSuccessful must be Committing. It is {0} for transaction id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Committed;
    }
}

ktl::StatusCode TransactionStateMachine::OnUserBeginAbort() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        if (state_ != TransactionState::Enum::Active)
        {
            ktl::StatusCode status = ValidateStateCallerHoldsLock();

            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        }

        state_ = TransactionState::Enum::Aborting;
        abortReason_ = AbortReason::Enum::UserAborted;
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode TransactionStateMachine::OnSystemInternallyAbort() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        if (state_ != TransactionState::Enum::Active)
        {
            ktl::StatusCode status = ValidateStateCallerHoldsLock();

            if (!ktl::status::succeeded(status))
            {
                return status;
            }
        }

        state_ = TransactionState::Enum::Aborting;
        abortReason_ = AbortReason::Enum::SystemAborted;
    }

    return STATUS_SUCCESS;
}

void TransactionStateMachine::OnAbortFaulted() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Aborting,
            "Transaction state during OnAbortFaulted must be Aborting. It is {0} for transaction id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Faulted;
    }
}

void TransactionStateMachine::OnAbortSuccessful() noexcept
{
    K_LOCK_BLOCK(stateLock_)
    {
        ASSERT_IFNOT(
            state_ == TransactionState::Enum::Aborting,
            "Transaction state during OnAbortSuccessful must be Aborting. It is {0} for transaction id {1}",
            state_,
            txId_);

        state_ = TransactionState::Enum::Aborted;
    }
}

ktl::StatusCode TransactionStateMachine::ValidateStateCallerHoldsLock() noexcept
{
    switch (state_)
    {
    case TransactionState::Enum::Active:
        ASSERT_IFNOT(false, "Transaction is active. Cannot throw exception");
        break;
    case TransactionState::Enum::Reading:
        return StatusConverter::MultithreadedTransactionsNotAllowed;
    case TransactionState::Enum::Committing:
    case TransactionState::Enum::Committed:
        return StatusConverter::TransactionNotActive;
    case TransactionState::Enum::Aborting:
    case TransactionState::Enum::Aborted:
    case TransactionState::Enum::Faulted:
        switch (abortReason_)
        {
        case AbortReason::Enum::Invalid:
        case AbortReason::Enum::UserAborted:
        case AbortReason::Enum::UserDisposed:
            return StatusConverter::TransactionNotActive;
        case AbortReason::Enum::SystemAborted:
            return StatusConverter::TransactionAborted;
        }
        ASSERT_IFNOT(false, "Unreachable codepath was reached.");
        break;
    }

    return STATUS_SUCCESS;
}
