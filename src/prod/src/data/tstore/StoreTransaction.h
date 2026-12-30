// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

#include <atomic>
#include <vector>

#define STORETRANSACTION_TAG 'nxTS'

namespace Data
{
    namespace TStore
    {
        template <typename TKey, typename TValue>
        class StoreTransaction
            : public TxnReplicator::LockContext
            , public IStoreTransaction<TKey, TValue>
        {
            K_FORCE_SHARED_WITH_INHERITANCE(StoreTransaction)
            K_SHARED_INTERFACE_IMP(IStoreTransaction)

        public:
            typedef KDelegate<std::uint32_t(const TKey & Key)> HashFunctionType;
            static ktl::StatusCode
                Create(
                    /* [in] */ std::int64_t id,
                    /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
                    /* [in] */ std::int64_t owner,
                    /* [in] */ ConcurrentDictionary2<std::int64_t, KSharedPtr<StoreTransaction<TKey, TValue>>>& container,
                    /* [in] */ IComparer<TKey> & keyComparer,
                    /* [in] */ StoreTraceComponent & traceComponent,
                    /* [in] */ KAllocator& allocator,
                    /* [out] */ SPtr& result)
            {
                ktl::StatusCode status;
                SPtr output = _new(STORETRANSACTION_TAG, allocator) StoreTransaction(id, replicatorTransaction, owner, container, keyComparer, traceComponent);

                if (!output)
                {
                    status = STATUS_INSUFFICIENT_RESOURCES;
                    return status;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return STATUS_SUCCESS;
            }

            static ktl::StatusCode
                Create(
                    /* [in] */ std::int64_t id,
                    /* [in] */ std::int64_t owner,
                    /* [in] */ IComparer<TKey> & keyComparer,
                    /* [in] */ StoreTraceComponent & traceComponent,
                    /* [in] */ KAllocator& allocator,
                    /* [out] */ SPtr& result)
            {
                ktl::StatusCode status;
                SPtr output = _new(STORETRANSACTION_TAG, allocator) StoreTransaction(id, owner, keyComparer, traceComponent);

                if (!output)
                {
                    status = STATUS_INSUFFICIENT_RESOURCES;
                    return status;
                }

                status = output->Status();
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = std::move(output);
                return STATUS_SUCCESS;
            }

            __declspec(property(get = get_ReplicatorTransaction)) TxnReplicator::TransactionBase::SPtr ReplicatorTransaction;
            TxnReplicator::TransactionBase::SPtr get_ReplicatorTransaction() const
            {
                return replicatorTransactionSPtr_;
            }

            __declspec(property(get = get_Id)) std::int64_t Id;
            std::int64_t get_Id() const
            {
                return id_;
            }

            __declspec(property(get = get_IsCompleted)) bool IsCompleted;
            bool get_IsCompleted() const
            {
                return isCompleted_;
            }

            __declspec(property(get = get_IsClosed)) bool IsClosed;
            bool get_IsClosed() const
            {
                return isClosed_;
            }

            __declspec(property(get = get_IsWriteSetEmpty)) bool IsWriteSetEmpty;
            bool get_IsWriteSetEmpty() const
            {
                if (writeSetStoreComponentSPtr_ == nullptr)
                {
                    return true;
                }

                return false;
            }

            __declspec(property(get = get_ReadIsolationLevel, put = set_ReadIsolationLevel)) StoreTransactionReadIsolationLevel::Enum ReadIsolationLevel;
            StoreTransactionReadIsolationLevel::Enum get_ReadIsolationLevel() const override
            {
                return readIsolationLevel_;
            }

            void set_ReadIsolationLevel(/* [in] */ StoreTransactionReadIsolationLevel::Enum value) override
            {
                readIsolationLevel_ = value;
            }

            __declspec(property(get = get_LockingHints, put = set_LockingHints)) LockingHints::Enum LockingHints;
            LockingHints::Enum get_LockingHints() const override
            {
                return lockingHints_;
            }

            void set_LockingHints(/* [in] */ LockingHints::Enum value) override
            {
                lockingHints_ = value;
            }

            //
            // Results of this functions should be used only as an intremediary as a part of a store transaction component only.
            //
            KSharedPtr<WriteSetStoreComponent<TKey, TValue>> GetComponent(/* [in] */ HashFunctionType func)
            {
                if (writeSetStoreComponentSPtr_ == nullptr)
                {
                    ktl::StatusCode status = WriteSetStoreComponent<TKey, TValue>::Create(func, *keyComparerSPtr_, this->GetThisAllocator(), writeSetStoreComponentSPtr_);

                    if (!ktl::status::succeeded(status))
                    {
                        throw ktl::Exception(status);
                    }

                }

                KInvariant(writeSetStoreComponentSPtr_ != nullptr);
                return writeSetStoreComponentSPtr_;
            }

            ktl::Awaitable<std::uint32_t> AcquirePrimeLockAsync(
                /* [in] */ LockManager & lockManager,
                /* [in] */ LockMode::Enum lockMode,
                /* [in] */ Common::TimeSpan lockTimeout,
                /* [in] */ bool reacquirePrimeLock)
            {
                ASSERT_IFNOT(lockMode == LockMode::Enum::Shared || lockMode == LockMode::Enum::Exclusive, "Invalid lock mode={0}", static_cast<int>(lockMode));
                ASSERT_IFNOT(lockTimeout >= Common::TimeSpan::Zero, "Invalid timeout {0}", lockTimeout.TotalMilliseconds());

                LockManager::SPtr lockManagerSPtr(&lockManager);

                if (reacquirePrimeLock)
                {
                    isPrimeLockAcquired_ = false;
                }

                if (isPrimeLockAcquired_)
                {
                    K_LOCK_BLOCK(lock_)
                    {
                        if (isClosed_ == true)
                        {
                            throw ktl::Exception(Data::Utilities::StatusConverter::TransactionAborted);
                        }
                    }
                    // Initialization was already performed.
                    co_return static_cast<std::uint32_t>(lockTimeout.TotalMilliseconds());
                }

                std::int64_t timeoutLeftOver = lockTimeout.TotalMilliseconds();
                KDateTime start = KDateTime::Now();

                co_await lockManagerSPtr->AcquirePrimeLockAsync(lockMode, lockTimeout);

                ktl::StatusCode status = STATUS_SUCCESS;
                K_LOCK_BLOCK(lock_)
                {
                    if (isClosed_ == true)
                    {
                        status = Data::Utilities::StatusConverter::TransactionAborted;
                    }
                    else
                    {
                        try { primeLockRequests_.push_back({lockManagerSPtr, lockMode}); }
                        catch (std::bad_alloc const&) { status = STATUS_INSUFFICIENT_RESOURCES; }
                    }
                }

                if (!ktl::status::succeeded(status))
                {
                    lockManagerSPtr->ReleasePrimeLock(lockMode);
                    throw ktl::Exception(status);
                }

                // Reset initializer.
                isPrimeLockAcquired_ = true;

                // Compute left-over timeout, if needed.
                if (lockTimeout != Common::TimeSpan::Zero && lockTimeout != Common::TimeSpan::MaxValue)
                {
                    KDateTime end = KDateTime::Now();
                    KDuration duration = end - start;

                    if (duration.Milliseconds() <= 0)
                    {
                        timeoutLeftOver = lockTimeout.TotalMilliseconds();
                    }
                    else if (lockTimeout.TotalMilliseconds() < duration.Milliseconds())
                    {
                        // Inform the caller that locks could not be acquired in the given timeout.
                        timeoutLeftOver = 0;
                    }
                    else
                    {
                        // Next use left-over timeout.
                        timeoutLeftOver = lockTimeout.TotalMilliseconds() - duration.Milliseconds();
                    }
                }

                // todo: calculate 
                co_return static_cast<std::uint32_t>(timeoutLeftOver);
            }

            ktl::Awaitable<void> AcquireKeyLockAsync(
                /* [in] */ LockManager& lockManager,
                /* [in] */ std::uint64_t lockResourceNameHash,
                /* [in] */ LockMode::Enum lockMode,
                /* [in] */ Common::TimeSpan timeout)
            {
               ASSERT_IFNOT(timeout >= Common::TimeSpan::Zero, "Invalid timeout {0}", timeout.TotalMilliseconds());
               ASSERT_IFNOT(lockMode == LockMode::Enum::Shared || lockMode == LockMode::Enum::Exclusive || lockMode == LockMode::Enum::Update, "Invalid lock mode={0}", static_cast<int>(lockMode));

               LockManager::SPtr lockManagerSPtr = &lockManager;
               if (lockMode == LockMode::Enum::Free)
               {
                  throw ktl::Exception(STATUS_INVALID_PARAMETER_3);
               }

               if (isReadOnly_)
               {
                  if (!lockManagerSPtr->IsShared(lockMode))
                  {
                     throw ktl::Exception(STATUS_INVALID_PARAMETER_3);
                  }
               }

               auto acquiredLock = co_await lockManagerSPtr->AcquireLockAsync(id_, lockResourceNameHash, lockMode, timeout);
               KInvariant(acquiredLock != nullptr);

               if (acquiredLock->GetStatus() == LockStatus::Enum::Invalid)
               {
                  acquiredLock->Close();
                  throw ktl::Exception(Data::Utilities::StatusConverter::TransactionAborted);
               }

               if (acquiredLock->GetStatus() == LockStatus::Enum::Timeout)
               {
                  acquiredLock->Close();
                  throw ktl::Exception(Data::Utilities::StatusConverter::Timeout);
               }

               KInvariant(LockStatus::Enum::Granted == acquiredLock->GetStatus());
               KInvariant(acquiredLock->GetLockMode() == lockMode);
               KInvariant(acquiredLock->GetOwner() == id_);
               KInvariant(acquiredLock->GetCount() > 0);
               KInvariant(acquiredLock->GetLockManager() != nullptr);

               ktl::StatusCode status = STATUS_SUCCESS;

               // todo: Not needed since we do not have concurrent operation support.
               K_LOCK_BLOCK(lock_)
               {
                  // Store transaction acquire can race with close.
                  if (isClosed_)
                  {
                     status = Data::Utilities::StatusConverter::TransactionAborted;
                  }
                  else if (acquiredLock->GetCount() == 1)
                  {
                     try { keyLockRequests_.push_back(acquiredLock); }
                     catch (std::bad_alloc const&) { status = STATUS_INSUFFICIENT_RESOURCES; }
                  }
               }

               if (!ktl::status::succeeded(status))
               {
                  lockManagerSPtr->ReleaseLock(*acquiredLock);
                  acquiredLock->Close();
                  throw ktl::Exception(status);
               }
            }

            void Unlock() override
            {
                // Release all locks.
                Close();
            }

            void Close() override
            {
                if (++clearLocks_ == 1)
                {
                    ClearLocks();
                    if (containerSPtr_ != nullptr)
                    {
                        bool success = containerSPtr_->Remove(id_);
                        KInvariant(success);
                    }

                    // Set replicator transaction since there is a circular dependency with replicator transaction 
                    // holding onto store transaction for lock context.
                    replicatorTransactionSPtr_ = nullptr;
                }
            }

        protected:
            virtual void OnClearLocks() {}

        private:
            void ClearLocks()
            {
                K_LOCK_BLOCK(lock_)
                {
                    if (isClosed_ == true)
                    {
                        return;
                    }

                    // Once locks have been cleared, no new locks should be acquired
                    isClosed_ = true;
                }

                auto keyLocks = std::move(keyLockRequests_);
                auto primeLocks = std::move(primeLockRequests_);

                // For subclasses such as Queue
                OnClearLocks();

                for (auto const& request : primeLocks)
                {
                    try
                    {
                        request.manager->ReleasePrimeLock(request.mode);
                    }
                    catch (ktl::Exception const & e)
                    {
                        // Swallow exception since throwing here will interfere with replicator txn cleanup
                        TraceException(L"StoreTransaction::ClearLocks.ReleasePrimeLock", e);
                    }
                }

                for (auto const& keyLockSPtr : keyLocks)
                {
                    while (keyLockSPtr->GetCount() > 0)
                    {
                        try
                        {
                            keyLockSPtr->GetLockManager()->ReleaseLock(*keyLockSPtr);
                        }
                        catch (ktl::Exception const & e)
                        {
                            // Swallow exception since throwing here will interfere with replicator txn cleanup
                            TraceException(L"StoreTransaction::ClearLocks.ReleaseKeyLock", e);
                            break;
                        }
                    }

                    keyLockSPtr->Close();
                }
            }

            void TraceException(/* [in] */ KStringView const & methodName, /* [in] */ ktl::Exception const & exception)
            {
                KDynStringA stackString(this->GetThisAllocator());
                Diagnostics::GetExceptionStackTrace(exception, stackString);
                StoreEventSource::Events->StoreException(
                    traceComponent_->PartitionId, traceComponent_->TraceTag,
                    Data::Utilities::ToStringLiteral(methodName),
                    id_, 0,
                    exception.GetStatus(),
                    Data::Utilities::ToStringLiteral(stackString));
            }

        protected:
            StoreTransaction(
                /* [in] */ std::int64_t id,
                /* [in] */ TxnReplicator::TransactionBase & transaction,
                /* [in] */ std::int64_t owner,
                /* [in] */ ConcurrentDictionary2<std::int64_t, KSharedPtr<StoreTransaction<TKey, TValue>>>& container,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ StoreTraceComponent & traceComponent);

            StoreTransaction(
                /* [in] */ std::int64_t id,
                /* [in] */ std::int64_t owner,
                /* [in] */ IComparer<TKey> & keyComparer,
                /* [in] */ StoreTraceComponent & traceComponent);

        private:
            KSharedPtr<WriteSetStoreComponent<TKey, TValue>> writeSetStoreComponentSPtr_;
            long primaryOperationCount_;
            bool isPrimeLockAcquired_;
            bool isCompleted_;
            bool isClosed_;
            bool isReadOnly_;
            std::int64_t id_;
            std::int64_t owner_;
            std::mutex lock_;
            struct PrimeLockRequest
            {
                LockManager::SPtr manager;
                LockMode::Enum mode;
            };
            std::vector<LockControlBlock::SPtr> keyLockRequests_;
            std::vector<PrimeLockRequest> primeLockRequests_;
            bool status_;
            std::atomic<std::int64_t> clearLocks_;
            StoreTransactionReadIsolationLevel::Enum readIsolationLevel_;
            LockingHints::Enum lockingHints_;
            KSharedPtr<ConcurrentDictionary2<std::int64_t, KSharedPtr<StoreTransaction<TKey, TValue>>>> containerSPtr_;
            TxnReplicator::TransactionBase::SPtr replicatorTransactionSPtr_;
            KSharedPtr<IComparer<TKey>> keyComparerSPtr_;

            StoreTraceComponent::SPtr traceComponent_;
        };

        template <typename TKey, typename TValue>
        StoreTransaction<TKey, TValue>::StoreTransaction(
            /* [in] */ std::int64_t id,
            /* [in] */ TxnReplicator::TransactionBase& transaction,
            /* [in] */ std::int64_t owner,
            /* [in] */ ConcurrentDictionary2<std::int64_t, KSharedPtr<StoreTransaction<TKey, TValue>>>& container,
            /* [in] */ IComparer<TKey> & keyComparer,
            /* [in] */ StoreTraceComponent & traceComponent)
            : primaryOperationCount_(0),
            isPrimeLockAcquired_(false),
            isCompleted_(false),
            isClosed_(false),
            isReadOnly_(false),
            id_(id),
            owner_(owner),
            status_(true),
            clearLocks_(0),
            containerSPtr_(&container),
            replicatorTransactionSPtr_(&transaction),
            keyComparerSPtr_(&keyComparer),
            traceComponent_(&traceComponent)
        {
            readIsolationLevel_ = StoreTransactionReadIsolationLevel::Enum::Snapshot;
            lockingHints_ = LockingHints::Enum::None;
        }

        template <typename TKey, typename TValue>
        StoreTransaction<TKey, TValue>::StoreTransaction(
            /* [in] */ std::int64_t id,
            /* [in] */ std::int64_t owner,
            /* [in] */ IComparer<TKey> & keyComparer,
            /* [in] */ StoreTraceComponent & traceComponent)
            : primaryOperationCount_(0),
            isPrimeLockAcquired_(false),
            isCompleted_(false),
            isReadOnly_(false),
            isClosed_(false),
            id_(id),
            owner_(owner),
            status_(true),
            clearLocks_(0),
            keyComparerSPtr_(&keyComparer),
            traceComponent_(&traceComponent)
        {
            readIsolationLevel_ = StoreTransactionReadIsolationLevel::Enum::Snapshot;
            lockingHints_ = LockingHints::Enum::None;
        }

        template <typename TKey, typename TValue>
        StoreTransaction<TKey, TValue>::~StoreTransaction()
        {
        }
    }
}
