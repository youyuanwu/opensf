// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Data
{
    namespace StateManager
    {
        //
        // Manages the in-memory state of State Manager
        //
        // Keeps track of
        // - Current State Providers: Transient (Write-Set), Active (D&C State), SoftDeleted (Marked for delete)
        // - Locks: Locks per state provider.
        // - In-flight Locks: Locks kept by in-flight transactions (StoreTransaction)
        //
        // Terminology:
        // - Transient:     A state provider whose "Add" transaction is in-flight.
        // - Active:        A state provider whose "Add" transaction is committed.
        // - SoftDeleted:   A state provider whose "Remove" transaction is committed, but txn.Committed < SafeLSN
        // - Stale:         False Progressed.
        //
        class MetadataManager final : 
            public KObject<MetadataManager>,
            public KShared<MetadataManager>,
            public KWeakRefType<MetadataManager>,
            public Utilities::IDisposable,
            public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::SM>
        {
            K_FORCE_SHARED(MetadataManager)

            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            //
            // Creates a StateProviderMetadataManager::SPtr.
            //
            // Port Note: Does not take ILoggingReplicator because it is not used.
            static ktl::StatusCode Create(
                Utilities::PartitionedReplicaId const & traceType,
                KAllocator & allocator,
                SPtr & result) noexcept;

        public: // In-flight transaction related APIs
            bool TryRemoveInflightTransaction(std::int64_t transactionId) noexcept;

            std::uint32_t GetInflightTransactionCount() const noexcept;
             
        public:
            ktl::Awaitable<void> AcquireLockAndAddAsync(
                KUri const & key,
                Metadata & metadata,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken);

            // Adds a new state provider metadata.
            // Note that the add can be Transient or Committed.
            bool TryAdd(
                KUri const & key,
                Metadata & metadata);

            // Add a soft deleted state provider.
            bool AddDeleted(
                std::int64_t stateProviderId,
                Metadata & metadata);

            // Add a soft deleted state provider.
            bool TryRemoveDeleted(
                std::int64_t stateProviderId,
                Metadata::SPtr & metadata);

            // Checks if any State Provider exists (Transient + Committed)
            bool IsEmpty() const;

            // Check if State Provider exists (Committed only)
            bool ContainsKey(
                KUri const & key,
                bool allowTransientState = false) const;

            // Change: In managed code the GetMetadata logic is unnecessarily duplicated.
            bool TryGetMetadata(
                KUri const & key,
                bool allowTransientState,
                Metadata::SPtr & result) const;
            bool TryGetMetadata(
                std::int64_t stateProviderId,
                Metadata::SPtr & result) const;

            bool TryGetDeletedMetadata(
                std::int64_t stateProviderId,
                Metadata::SPtr & metadata) const;

            // Get the Enumerator of active state providers collection.
            // The returned enumerator includes every metadata in InMemoryState, call with GetMetadataMoveNext() and Current()
            // to get the active state providers.
            IEnumerator<KeyValuePair<KUri::CSPtr, Metadata::SPtr>>::SPtr GetMetadataCollection() const;

            ktl::StatusCode GetInMemoryMetadataArray(
                StateProviderFilterMode::FilterMode filterMode,
                std::vector<Metadata::CSPtr> & outputArray) const noexcept;

            ktl::StatusCode GetDeletedMetadataArray(
                std::vector<Metadata::SPtr> & outputArray) const noexcept;
            ktl::StatusCode GetDeletedConstMetadataArray(
                std::vector<Metadata::CSPtr> & outputArray) const noexcept;

            ktl::StatusCode MarkAllDeletedStateProviders(
                MetadataMode::Enum metadataMode) noexcept;

            //
            // Checks whether the input state provider id is deleted or stale
            //
            bool IsStateProviderDeletedOrStale(
                std::int64_t stateProviderId,
                MetadataMode::Enum filterMode) const;

            //
            // Acquire read lock.
            //
            [[nodiscard]] ktl::Awaitable<ktl::StatusCode> LockForReadAsync(
                KUri const & key,
                std::int64_t stateProviderId,
                TxnReplicator::TransactionBase const & transaction,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken,
                StateManagerLockContext::SPtr & lockContextSPtr) noexcept;

            //
            // Acquire write lock.
            //
            [[nodiscard]] ktl::Awaitable<ktl::StatusCode> LockForWriteAsync(
                KUri const & key,
                std::int64_t stateProviderId,
                TxnReplicator::TransactionBase const & transaction,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken,
                StateManagerLockContext::SPtr & lockContextSPtr) noexcept;

            void MoveStateProvidersToDeletedList();

            ktl::Awaitable<Metadata::SPtr> ResurrectStateProviderAsync(
                std::int64_t stateProviderId,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken);

            /// <summary>
            /// Deletes state provider key from the dictionary. 
            /// This is called as a part of a transaction only. 
            /// Hence lock has already been acquired and no lock is needed.
            /// </summary>
            void SoftDelete(
                KUri const & key,
                MetadataMode::Enum metadataMode);

            //
            // Release all the resources associated with the transaction.
            //
            // Transaction::Unlock can be called as part of Abort or Commit code path.
            // If called during Abort code path, Apply could not have been called.
            //
            ktl::StatusCode Unlock(
                StateManagerTransactionContext const & transactionContext) noexcept;

            bool GetChildrenMetadata(
                std::int64_t parentId,
                std::vector<Metadata::SPtr> & childrenMetadata) const;

            bool GetChildren(
                std::int64_t parentId,
                KSharedArray<TxnReplicator::IStateProvider2::SPtr>::SPtr & children) const;

            void AddChild(
                std::int64_t parentStateProviderId,
                Metadata & childMetadata);

            bool TryRemoveParent(
                std::int64_t parentStateProviderId,
                std::vector<Metadata::SPtr> & childrenMetadata);

            void ResetTransientState(KUri const & stateProviderName);

            void Dispose() override;

            std::uint32_t GetInMemoryStateProvidersCount() const;

            std::uint32_t GetDeletedStateProvidersCount() const;

        public: // Test only methods
            // 
            // Query the Lock Manager.
            //
            bool TryGetLockContext(
                KUri const & stateProviderName,
                StateManagerLockContext::SPtr & lockContextSPtr) const;

        private: // Constructor
            NOFAIL MetadataManager(
                Utilities::PartitionedReplicaId const & partitionedReplicId,
                Utilities::ConcurrentSkipList<std::int64_t, Metadata::SPtr> & stateProviderIdMap,
                Utilities::ConcurrentSkipList<std::int64_t, Metadata::SPtr> & deletedStateProviderIdMap,
                Data::Utilities::ConcurrentDictionary<KUri::CSPtr, Metadata::SPtr> & inMemoryStateMap,
                Data::Utilities::ConcurrentDictionary<KUri::CSPtr, StateManagerLockContext::SPtr> & keyLockMap) noexcept;

        private: // Private methods
            ktl::StatusCode TrackKeyLock(std::int64_t transactionId, KUri const& key) noexcept;

            bool DoesTransactionContainKeyLock(
                std::int64_t transactionId,
                KUri const & key) const;

            // 
            // Remove all resources held for a given state provider.
            // This includes removing the state provider and its lock.
            // 
            ktl::StatusCode Remove(
                KUri const & stateProviderName,
                std::int64_t stateProviderId,
                std::int64_t transactionId) noexcept;

            ktl::StatusCode RemoveLock(
                StateManagerLockContext & lockContext,
                std::int64_t transactionId) noexcept;

        private:
            // Maps state provider id to Metadata. Active only.
            // Note: The dictionary value changed to the Metadata::SPtr from IStateProvider2::SPtr to solve the AddOperation takes in
            // Name bug.
            Utilities::ConcurrentSkipList<std::int64_t, Metadata::SPtr>::SPtr const stateProviderIdMapSPtr_;

            // Soft delete table: All state providers that have been soft deleted.
            Utilities::ConcurrentSkipList<std::int64_t, Metadata::SPtr>::SPtr const deletedStateProvidersSPtr_;

            // Contains metadata about all in-memory state providers.
            // Contains Active as well as Transient.
            Utilities::ConcurrentDictionary<KUri::CSPtr, Metadata::SPtr>::SPtr const inMemoryStateSPtr_;

            // Lock Manager. Keeps a lock for a given state provider.
            // Note: Change the key lock dictionary using StateProvider Name as key from StateProviderID, because the StateProviderID will
            // be generated in the Add part. Using StateProviderID will incorrectly add lock to the dictionary with different ID even through
            // they are the same state provider
            Utilities::ConcurrentDictionary<KUri::CSPtr, StateManagerLockContext::SPtr>::SPtr const keyLocksSPtr_;

            struct UriHash
            {
                size_t operator()(KUri::CSPtr const& key) const { return K_DefaultHashFunction(key); }
            };
            struct UriEqual
            {
                bool operator()(KUri::CSPtr const& a, KUri::CSPtr const& b) const { return *a == *b; }
            };
            using LockedKeys = std::unordered_set<KUri::CSPtr, UriHash, UriEqual>;
            mutable std::mutex inflightLock_;
            std::unordered_map<std::int64_t, LockedKeys> inflightTransactions_;
           
            mutable std::mutex childrenLock_;
            std::unordered_map<std::int64_t, std::vector<Metadata::SPtr>> childrenByParent_;
        };
    }
}
