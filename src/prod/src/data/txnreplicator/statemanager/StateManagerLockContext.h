// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <atomic>

namespace Data
{
    namespace StateManager
    {
        //
        // Represents the operations of a transaction or a single atomic/atomic-redo operation
        //
        class StateManagerLockContext 
            : public Utilities::IDisposable
            , public KObject<StateManagerLockContext>
            , public KShared<StateManagerLockContext>
        {
            K_FORCE_SHARED(StateManagerLockContext)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            //
            // Creates the StateManagerTransactionContext::SPtr.
            // 
            // Parameters:
            // key                      Id of the parent transaction.
            // stateProviderId          Information on the lock that was taken for the operation.
            // metadataManager          Type of the operation for which the lock was taken.
            //
            static ktl::StatusCode Create(
                /* [in] */ KUri const & key,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ MetadataManager & metadataManager,
                /* [in] */ KAllocator & allocator,
                /* [out] */ StateManagerLockContext::SPtr & result) noexcept;

            __declspec(property(get = get_Key)) KUri::CSPtr Key;
            KUri::CSPtr StateManagerLockContext::get_Key() const
            {
                return key_;
            }

            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t StateManagerLockContext::get_StateProviderId()
            {
                return stateProviderId_;
            }

            __declspec(property(get = get_GrantorCount, put = put_GrantorCount)) std::int32_t GrantorCount;
            std::int32_t StateManagerLockContext::get_GrantorCount()
            {
                return grantorCount_;
            }

            void StateManagerLockContext::put_GrantorCount(/* [in] */ std::int32_t value)
            {
                grantorCount_ = value;
            }

            __declspec(property(get = get_LockMode)) StateManagerLockMode::Enum LockMode;
            StateManagerLockMode::Enum StateManagerLockContext::get_LockMode()
            {
                return lockMode_;
            }

            //
            // Acquire read lock.
            //
            // Use: Read lock for the initial part of GetOrAdd.
            // Note that TryGetStateProvider is lock free.
            //
            ktl::Awaitable<ktl::StatusCode> AcquireReadLockAsync(
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            //
            // Acquire write lock.
            //
            // Use: All write operations
            //
            ktl::Awaitable<ktl::StatusCode> AcquireWriteLockAsync(
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            //
            // Release the lock outside of the Txn:LockContext.
            // Port Note: Release name is taken by KSharedBase, hence using ReleaseLock.
            //
            // Use: 
            // - Upgrading a read lock to write lock.
            // - Releasing not registered locks. E.g. 
            //      - Failure before Txn::AddLockContext accepts the lock context
            //      - Local-only operations (copy & recovery)
            //      - Upgrading a lock (Read to Write)
            //      - Unlocking during transaction unlock.
            //
            ktl::StatusCode ReleaseLock(/* [in] */ std::int64_t transactionId) noexcept;

            //
            // Simply forwards the Unlock call.
            //
            // Called when transaction unlocks (commit or abort).
            // 11908685: Remove LockContext from between TransactionContext and SPMM. Let TransactionContext call unlock directly.
            // 
            ktl::StatusCode Unlock(/* [in] */ StateManagerTransactionContext & transactionContext) noexcept;

            //
            // Closes the lock. This is called when SM Metadata Manager needs to be destructed.
            //
            void Close();

            //
            // Used for deleting a lock.
            //
            void Dispose() override;

        private:

            // Key lock
            Utilities::ReaderWriterAsyncLock::SPtr keyLockSPtr_;

            std::atomic<std::int32_t> lockWaiterCount_{0};

            // Number of times the lock was granted.
            std::int32_t grantorCount_;

            // Resource name which is locked.
            const KUri::CSPtr key_;

            // Type of the lock.
            StateManagerLockMode::Enum lockMode_;

            // State provider id that is locked.
            const std::int64_t stateProviderId_;
            
            // Port Note: lockWaiterCount never used.
            KWeakRef<MetadataManager>::SPtr metadataManagerSPtr_;

            // Indicates deletion of a lock.
            bool isDisposed_;

            //
            // NOFAIL Constructor for StateManagerLockContext class.
            //
            // Parameters:
            // key                  Resource name being locked.
            // stateProviderId      StateProviderID that is locked..
            // metadataManager      Handle to the metadata manager.
            //
            NOFAIL StateManagerLockContext(
                /* [in] */ KUri const & key,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ MetadataManager & metadataManager);
        };
    }
}
