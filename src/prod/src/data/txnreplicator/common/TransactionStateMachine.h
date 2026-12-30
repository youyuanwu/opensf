// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace TxnReplicator
{
    // <summary>
    // Transaction State machine
    // 
    // The accepted state transitions are:
    // 
    // Active  ->Reading       ->Active
    // 
    // Active  ->Committing    ->Committed     (Happy path)
    // 
    //                         ->Active        (Can only happen for atomic or atomicredo operations)
    //                     
    //                         ->Faulted       (When commit fails due to terminal exception like object closed or not primary)
    //
    //                         ->Active        (When commit is timed out or cancelled)
    //                         
    //                     
    // Active  ->Aborting      ->Aborted       (Happy path for abort)
    //       
    //                         ->Faulted       (When abort fails due to terminal exception like object closed or not primary)
    //                         
    // </summary>
    class TransactionStateMachine
        : public KObject<TransactionStateMachine>
        , public KShared<TransactionStateMachine>
    {
        K_FORCE_SHARED(TransactionStateMachine)

    public:

        static TransactionStateMachine::SPtr Create(
            /* [in] */ std::int64_t transactionId,
            /* [in] */ KAllocator & allocator);

        __declspec(property(get = get_State)) TransactionState::Enum State;
        TransactionState::Enum get_State()
        {
            TransactionState::Enum result = TransactionState::Aborted;
            K_LOCK_BLOCK(stateLock_)
            {
                result = state_;
            }

            return result;
        }

        __declspec(property(get = get_AbortedReason)) AbortReason::Enum AbortReason;
        AbortReason::Enum get_AbortedReason()
        {
            AbortReason::Enum result = AbortReason::Invalid;
            K_LOCK_BLOCK(stateLock_)
            {
                result = abortReason_;
            }

            return result;
        }
        
        template<typename AddOperationAction>
        ktl::StatusCode OnAddOperation(/* [in] */ AddOperationAction addOperationAction) noexcept
        {
            ktl::StatusCode status = STATUS_SUCCESS;

            K_LOCK_BLOCK(stateLock_)
            {
                if (state_ != TransactionState::Enum::Active)
                {
                    status = ValidateStateCallerHoldsLock();

                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }
                }

                status = addOperationAction();
            }

            return status;
        }

        template<typename UnregisterAction>
        ktl::StatusCode OnUserDisposeBeginAbort(/* [in] */ UnregisterAction unregisterAction) noexcept
        {
            ktl::StatusCode status = STATUS_SUCCESS;

            K_LOCK_BLOCK(stateLock_)
            {
                ASSERT_IFNOT(
                    state_ != TransactionState::Enum::Committing && state_ != TransactionState::Enum::Reading,
                    "Transaction state during OnUserDisposeBeginAbort cannot be Committing or Reading for transaction id {0}. It is {1}",
                    txId_,
                    state_);

                unregisterAction(); //do the unregister first

                if (state_ != TransactionState::Enum::Active)
                {
                    status = ValidateStateCallerHoldsLock();

                    if (!ktl::status::succeeded(status))
                    {
                        return status;
                    }
                }

                state_ = TransactionState::Enum::Aborting;
                abortReason_ = AbortReason::Enum::UserDisposed;
            }

            return status;
        }

        ktl::StatusCode OnBeginAtomicOperationAddAsync() noexcept;
        void OnAtomicOperationSuccess() noexcept;
        void OnAtomicOperationFaulted() noexcept;
        void OnAtomicOperationRetry() noexcept;
        ktl::StatusCode OnBeginRead() noexcept;
        void OnEndRead() noexcept;
        ktl::StatusCode OnBeginCommit() noexcept;
        void OnCommitTimedoutOrCancelled() noexcept;
        void OnCommitFaulted() noexcept;
        void OnCommitSuccessful() noexcept;
        ktl::StatusCode OnUserBeginAbort() noexcept;

        ktl::StatusCode OnSystemInternallyAbort() noexcept;
        void OnAbortFaulted() noexcept;
        void OnAbortSuccessful() noexcept;

    private:

        TransactionStateMachine(/* [in] */ std::int64_t transactionId);

        ktl::StatusCode ValidateStateCallerHoldsLock() noexcept;

        std::int64_t const txId_;
        std::mutex stateLock_;
        TransactionState::Enum state_;
        AbortReason::Enum abortReason_;
    };
}
