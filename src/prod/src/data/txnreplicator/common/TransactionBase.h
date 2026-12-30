// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace LoggingReplicatorTests { class TestTransaction; }

namespace TxnReplicator
{
    struct ITransactionManager;
    class TransactionStateMachine;

    //
    // Base class for all types of transactions -
    //  1. Transaction
    //  2. AtomicOperation
    //  3. AtomicRedoOperation
    //
    class TransactionBase
        : public KObject<TransactionBase>
        , public KShared<TransactionBase>
        , public Data::Utilities::IDisposable
    {
        friend class LoggingReplicatorTests::TestTransaction;

        K_FORCE_SHARED_WITH_INHERITANCE(TransactionBase)
        K_SHARED_INTERFACE_IMP(IDisposable)

    public:

        // Invoked when replicator creates transaction/atomic operation from disk during recovery
        static TransactionBase::SPtr CreateTransaction(
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction,
            /* [in] */ KAllocator & allocator);

        static bool IsRetriableException(ktl::Exception const & e);
        static bool TransactionBase::IsRetriableNTSTATUS(
            /* [in] */ ktl::StatusCode status) noexcept;

        bool operator==(TransactionBase const & other) const;
        bool operator>(TransactionBase const & other) const;
        bool operator<(TransactionBase const & other) const;
        bool operator>=(TransactionBase const & other) const;
        bool operator<=(TransactionBase const & other) const;
        bool operator!=(TransactionBase const & other) const;

        //
        // The transaction was created on a primary replica
        //
        __declspec(property(get = get_IsPrimaryTransaction)) bool IsPrimaryTransaction;
        bool get_IsPrimaryTransaction() const
        {
            return isPrimaryTransaction_;
        }

        __declspec(property(get = get_TransactionId)) std::int64_t TransactionId;
        std::int64_t get_TransactionId() const
        {
            return transactionId_;
        }

        __declspec(property(get = get_IsAtomicOperation)) bool IsAtomicOperation;
        bool get_IsAtomicOperation() const
        {
            return (transactionId_ < 0);
        }

        __declspec(property(get = get_IsValidTransaction)) bool IsValidTransaction;
        bool get_IsValidTransaction() const
        {
            return (transactionId_ != 0);
        }

        __declspec(property(get = get_State, put = set_State)) TransactionState::Enum StateValue;
        TransactionState::Enum get_State() const
        {
            return state_;
        }

        __declspec(property(get = get_CommitSequenceNumber, put = set_CommitSequenceNumber)) std::int64_t CommitSequenceNumber;
        std::int64_t get_CommitSequenceNumber() const
        {
            return commitLsn_;
        }
        void set_CommitSequenceNumber(/* [in] */ std::int64_t value);

        virtual void Dispose() override;

        ktl::StatusCode AddLockContext(/* [in] */ LockContext & lockContext) noexcept;

    protected:

        static const std::uint32_t MaxRetryDelayMilliseconds;
        static std::int64_t CreateTransactionId();
        static ktl::StatusCode ErrorIfNotPrimaryTransaction(bool isPrimaryTransaction);

        TransactionBase(
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction);

        TransactionBase(
            /* [in] */ ITransactionManager & replicator,
            /* [in] */ std::int64_t transactionId,
            /* [in] */ bool isPrimaryTransaction);

        __declspec(property(get = get_IsWriteTransaction, put = set_IsWriteTransaction)) bool IsWriteTransaction;
        bool get_IsWriteTransaction() const
        {
            return isWriteTransaction_;
        }
        void set_IsWriteTransaction(bool value)
        {
            isWriteTransaction_ = value;
        }

        __declspec(property(get = get_RetryDelay, put = set_RetryDelay)) std::uint32_t RetryDelayMilliseconds;
        std::uint32_t get_RetryDelay() const
        {
            return retryDelay_;
        }
        void set_RetryDelay(std::uint32_t value)
        {
            if (value > MaxRetryDelayMilliseconds)
            {
                retryDelay_ = MaxRetryDelayMilliseconds;
            }
        }

        __declspec(property(get = get_IsDisposed)) bool IsDisposed;
        bool get_IsDisposed()
        {
            return isDisposed_;
        }

        __declspec(property(get = get_StateMachine)) KSharedPtr<TransactionStateMachine> StateMachine;
        KSharedPtr<TransactionStateMachine> get_StateMachine();

        __declspec(property(get = get_State)) TransactionState::Enum State;
        TransactionState::Enum get_State();

        ktl::StatusCode GetTransactionManager(/* [out] */ KSharedPtr<ITransactionManager> & result);

        void set_State(TransactionState::Enum value)
        {
            state_ = value;
        }

    private:
        static std::int64_t lastTransactionId_;
        static std::mutex transactionIdLock_;

        std::int64_t const transactionId_;
        bool const isPrimaryTransaction_;

        KArray<LockContext::SPtr> lockContexts_;
        KWeakRef<ITransactionManager>::SPtr transactionManager_;
        std::mutex transactionManagerLock_;

        Data::Utilities::ThreadSafeSPtrCache<TransactionStateMachine> stateMachine_;

        TransactionState::Enum state_;
        std::int64_t commitLsn_;
        bool isWriteTransaction_;
        std::uint32_t retryDelay_;

        // Flag set to true upon Dispose.  Used to make Dispose idempotent.
        bool isDisposed_;
    };
}
