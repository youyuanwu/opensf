// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "../tstore/TestStateSerializer.h"

#define RCQ_TAG 'rtCQ'

namespace Data
{
    using namespace TStore;

    namespace Collections
    {
        //
        // Start with 512 slots and we'll double in every new segment
        // In debug we start with 4 to exercise the path more often
        //
#ifdef _DEBUG
        #define QUEUE_SEGMENT_START_SIZE      0x4
#else
        #define QUEUE_SEGMENT_START_SIZE      0x200
#endif
        //
        // Maximum is 64K slots (=65536)
        // If it is too large in rare race conditions the duplicate segment initialization may take too long
        // Of course, this needs to be measured
        // In debug we use a small-ish number to force creating more segments (and smaller) and flush out 
        // issues
        //
#ifdef _DEBUG
        #define QUEUE_SEGMENT_MAX_SIZE        0x10
#else
        #define QUEUE_SEGMENT_MAX_SIZE        0x10000
#endif

        template <typename TValue>
        class ReliableConcurrentQueue
            : public TStore::Store<std::int64_t, TValue>
            , public IReliableConcurrentQueue<TValue>
        {
            K_FORCE_SHARED(ReliableConcurrentQueue)
            K_SHARED_INTERFACE_IMP(IReliableConcurrentQueue)

        public:
            using typename TStore::Store<std::int64_t, TValue>::HashFunctionType;

            static ktl::StatusCode Create(
                /* [in] */ KAllocator& allocator,
                /* [in] */ PartitionedReplicaId const & traceId,
                /* [in] */ KUriView & name,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueStateSerializer,
                /* [out] */ SPtr & result);

            ktl::Awaitable<void> EnqueueAsync(
                /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
                /* [in] */ TValue value,
                /* [in] */ Common::TimeSpan timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<bool> TryDequeueAsync(
                /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
                /* [out] */ TValue& value,
                /* [in] */ Common::TimeSpan timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            std::int64_t GetQueueCount() const override
            {
                return this->Count;
            }

            ConcurrentQueue<std::int64_t> &GetInternalQueue()
            {
                return *queue_;
            }

        private:
            //
            // Forwards Store Add/Remove events to the queue
            //
            class DictionaryChangeForwarder
                : public KObject<DictionaryChangeForwarder>
                , public KShared<DictionaryChangeForwarder>
                , public IDictionaryChangeHandler<std::int64_t, TValue>
            {
                K_FORCE_SHARED(DictionaryChangeForwarder);
                K_SHARED_INTERFACE_IMP(IDictionaryChangeHandler);

            public:
                static Common::SfResult Create(
                    /* [in] */ KAllocator& allocator,
                    /* [in] */ ReliableConcurrentQueue<TValue> *queue,
                    /* [out] */ typename DictionaryChangeForwarder::SPtr& result)
                {
                    DictionaryChangeForwarder* pointer = _new(RCQ_TAG, allocator) DictionaryChangeForwarder(queue);
                    if (!pointer)
                    {
                        return Common::HResultValues::OutOfMemory;
                    }

                    result = pointer;
                    return Common::HResultValues::Success;
                }

            public :
                //
                // IDictionaryChangeHandler methods
                //
                ktl::Awaitable<void> OnAddedAsync(
                    /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
                    /* [in] */ std::int64_t key,
                    /* [in] */ TValue value,
                    /* [in] */ std::int64_t sequenceNumber,
                    /* [in] */ bool isPrimary) noexcept
                {
                    static_cast<void>(replicatorTransaction);
                    static_cast<void>(sequenceNumber);
                    static_cast<void>(value);

                    queue_->OnAddedAsyncCallback(key, isPrimary);

                    co_return;
                }

                ktl::Awaitable<void> OnUpdatedAsync(
                    /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
                    /* [in] */ std::int64_t key,
                    /* [in] */ TValue value,
                    /* [in] */ std::int64_t sequenceNumber,
                    /* [in] */ bool isPrimary) noexcept
                {
                    static_cast<void>(replicatorTransaction);
                    static_cast<void>(sequenceNumber);
                    static_cast<void>(key);
                    static_cast<void>(value);
                    static_cast<void>(isPrimary);

                    CODING_ASSERT("Should never receive OnUpdatedAsync events in queue");
                }

                ktl::Awaitable<void> OnRemovedAsync(
                    /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
                    /* [in] */ std::int64_t key,
                    /* [in] */ std::int64_t sequenceNumber,
                    /* [in] */ bool isPrimary) noexcept
                {
                    static_cast<void>(replicatorTransaction);
                    static_cast<void>(sequenceNumber);

                    queue_->OnRemovedAsyncCallback(key, isPrimary);

                    co_return;
                }

                ktl::Awaitable<void> OnRebuiltAsync(/* [in] */ Utilities::IAsyncEnumerator<KeyValuePair<std::int64_t, KeyValuePair<std::int64_t, TValue>>> & enumerableState) noexcept
                {
                    static_cast<void>(enumerableState);

                    CODING_ASSERT("Should never receive OnRebuildAsync event in queue as it is masked");
                }

            private:
                DictionaryChangeForwarder(/* [in] */ ReliableConcurrentQueue<TValue> *queue)
                {
                    queue_ = queue;
                }

            private:
                // Use raw pointer to avoid cycles - queue derives from store which sends the notifications
                // so they have the same lifetime
                ReliableConcurrentQueue<TValue> *queue_;
            };   

            //
            // Forwards Unlock events from StoreTransaction to queue
            //
            class QueueTransaction :
                public StoreTransaction<std::int64_t, TValue>
            {
                K_FORCE_SHARED(QueueTransaction)

            public:
                static ktl::StatusCode
                    Create(
                        /* [in] */ TxnReplicator::IStateProvider2 *stateProvider,
                        /* [in] */ std::int64_t id,
                        /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
                        /* [in] */ std::int64_t owner,
                        /* [in] */ ConcurrentDictionary2<std::int64_t,  KSharedPtr<StoreTransaction<std::int64_t, TValue>>>& container,
                        /* [in] */ IComparer<std::int64_t>& keyComparer,
                        /* [in] */ StoreTraceComponent & traceComponent,
                        /* [in] */ KAllocator& allocator,
                        /* [out] */ SPtr& result)
                {
                    ktl::StatusCode status;
                    SPtr output = _new(STORETRANSACTION_TAG, allocator) QueueTransaction(stateProvider, id, replicatorTransaction, owner, container, keyComparer, traceComponent);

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

                QueueTransaction(
                    /* [in] */ TxnReplicator::IStateProvider2 *stateProvider,
                    /* [in] */ std::int64_t id,
                    /* [in] */ TxnReplicator::TransactionBase& transaction,
                    /* [in] */ std::int64_t owner,
                    /* [in] */ ConcurrentDictionary2<std::int64_t, KSharedPtr<StoreTransaction<std::int64_t, TValue>>>& container,
                    /* [in] */ IComparer<std::int64_t> & keyComparer,
                    /* [in] */ StoreTraceComponent & traceComponent)
                    :StoreTransaction<std::int64_t, TValue>(id, transaction, owner, container, keyComparer, traceComponent),
                    stateProviderSPtr_(stateProvider)
                {
                }

            protected:
                void OnClearLocks() override
                {
                    typename ReliableConcurrentQueue<TValue>::SPtr rcqSPtr = static_cast<ReliableConcurrentQueue<TValue> *>(stateProviderSPtr_.RawPtr());
                    rcqSPtr->OnUnlockedCallback(*this);
                }

            private :
                typename TxnReplicator::IStateProvider2::SPtr stateProviderSPtr_;
            };

        private:
            void OnAddedAsyncCallback(std::int64_t key, bool isPrimary)
            {
                // For both primary & secondary
                static_cast<void>(isPrimary);

                if (!isPrimary)
                {
                    // Make sure ID is up-to-date
                    UpdateId(key);
                }

                ktl::StatusCode status = queue_->Enqueue(key);
                if (!ktl::status::succeeded(status))
                {
                    throw ktl::Exception(status);
                }
            }

            void OnRemovedAsyncCallback(std::int64_t key, bool isPrimary)
            {
                static_cast<void>(key);

                if (isPrimary)
                {
                    // do nothing in primary - dequeue happens immediately in transaction so in commit
                    // we have nothing to do
                }
                else
                {
                    // in secondary / recovery, we need to mutate the in-memory data structure
                    // note that apply for different transactions may be coming in in parallel which means
                    // we need to remove that specific key instead of dequeue
                    // This unfortunately introduces "gaps" which we'll need to handle as well
                    ktl::StatusCode status = queue_->Remove(key);
                    if (!ktl::status::succeeded(status))
                    {
                        throw ktl::Exception(status);
                    }
                }
            }

            void OnRecoverKeyCallback(/* [in] */ std::int64_t key, /* [in] */ VersionedItem<TValue>& value) override
            {
                // STORE_ASSERT(value->GetRecordKind() == RecordKind::InsertedVersion, "Should only see InsertedValue in recovery", value->GetRecordKind());
                if (value.GetRecordKind() == RecordKind::InsertedVersion)
                {
                    // Make sure ID is up-to-date
                    UpdateId(key);

                    ktl::StatusCode status = queue_->Enqueue(key);
                    if (!ktl::status::succeeded(status))
                    {
                        throw ktl::Exception(status);
                    }
                }
            }
            
            void UpdateId(std::int64_t newId)
            {
                auto curId = id_.load();
                while (curId < newId && !id_.compare_exchange_strong(curId, newId)) {}
            }

            void OnUnlockedCallback(/* [in] */ StoreTransaction<std::int64_t, TValue> &storeTransaction)
            {
                KSharedPtr<WriteSetStoreComponent<std::int64_t, TValue>> component = storeTransaction.GetComponent(this->GetFunc());

                for (auto const& [key, versionedItem] : *component)
                {
                    if (versionedItem->GetRecordKind() == RecordKind::DeletedVersion && 
                        versionedItem->GetVersionSequenceNumber() == 0)
                    {
                        // Dequeue that haven't yet been applied (otherwise it would have a valid version sequence number)
                        // Abort the dequeue by enqueuing the ID
                        ktl::StatusCode status = queue_->Enqueue(key);
                        if (!ktl::status::succeeded(status))
                        {
                            throw ktl::Exception(status);
                        }
                    }
                }
            }

        protected:
            ktl::StatusCode OnCreateStoreTransaction(
                /* [in] */ std::int64_t id,
                /* [in] */ TxnReplicator::TransactionBase& transaction,
                /* [in] */ std::int64_t owner,
                /* [in] */ ConcurrentDictionary2<std::int64_t, KSharedPtr<StoreTransaction<std::int64_t, TValue>>>& container,
                /* [in] */ IComparer<std::int64_t> & keyComparer,
                /* [out] */ typename StoreTransaction<std::int64_t, TValue>::SPtr& result) override
            {
                typename QueueTransaction::SPtr ptr;
                ktl::StatusCode status = QueueTransaction::Create(this, id, transaction, owner, container, keyComparer, *this->TraceComponent, this->GetThisAllocator(), ptr);
                if (!ktl::status::succeeded(status))
                {
                    return status;
                }

                result = ptr.RawPtr();

                return status;
            }

        private:
            FAILABLE ReliableConcurrentQueue(
                /* [in] */ PartitionedReplicaId const & traceId,
                /* [in] */ IComparer<std::int64_t>& keyComparer,
                /* [in] */ HashFunctionType func,
                /* [in] */ KUriView& name,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ Data::StateManager::IStateSerializer<std::int64_t>& keyStateSerializer,
                /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueStateSerializer);

        private:

#pragma region IStateProviderInfo implementation

            StateProviderKind GetKind() const override
            {
                return StateProviderKind::ConcurrentQueue;
            }

#pragma endregion

        private:
            std::atomic<std::int64_t> id_;
            typename ConcurrentQueue<std::int64_t>::SPtr queue_;
            typename DictionaryChangeForwarder::SPtr dictionaryChangeForwarder_;

        private:
            std::int64_t GetNextId();
        };

        template <typename TValue>
        ReliableConcurrentQueue<TValue>::QueueTransaction::~QueueTransaction() {}

        template <typename TValue>
        ReliableConcurrentQueue<TValue>::DictionaryChangeForwarder::~DictionaryChangeForwarder() {}

        template <typename TValue>
        ktl::StatusCode ReliableConcurrentQueue<TValue>::Create(
            /* [in] */ KAllocator &allocator,
            /* [in] */ PartitionedReplicaId const & traceId,
            /* [in] */ KUriView & name,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueStateSerializer,
            /* [out] */ SPtr & result)
        {
            ktl::StatusCode status;

            KSharedPtr<LongComparer> keyComparerSPtr = nullptr;
            LongComparer::Create(allocator, keyComparerSPtr);

            KSharedPtr<TStoreTests::TestStateSerializer<std::int64_t>> keySerializerSPtr = nullptr;
            status = TStoreTests::TestStateSerializer<std::int64_t>::Create(allocator, keySerializerSPtr);
            
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            SPtr output = _new(RCQ_TAG, allocator) ReliableConcurrentQueue(traceId, *keyComparerSPtr, K_DefaultHashFunction, name, stateProviderId, *keySerializerSPtr, valueStateSerializer);

            if (!output)
            {
                return STATUS_INSUFFICIENT_RESOURCES;
            }

            status = output->Status();
            if (!ktl::status::succeeded(status))
            {
                return status;
            }

            result = std::move(output);
            return STATUS_SUCCESS;
        }

#pragma region IReliableConcurrentQueue implementation

        template <typename TValue>
        ktl::Awaitable<void> ReliableConcurrentQueue<TValue>::EnqueueAsync(
            /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
            /* [in] */ TValue value,
            /* [in] */ Common::TimeSpan timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken)
        {
            ApiEntry();

            KSharedPtr<IStoreTransaction<std::int64_t, TValue>> storeTransaction = nullptr;

            this->CreateOrFindTransaction(replicatorTransaction, storeTransaction);

            std::int64_t id = GetNextId();

            // Add into store - only when apply comes we'll put the items into queue
            co_await this->AddAsync(*storeTransaction, id, value, timeout, cancellationToken);
        }

        template <typename TValue>
        ktl::Awaitable<bool> ReliableConcurrentQueue<TValue>::TryDequeueAsync(
            /* [in] */ TxnReplicator::TransactionBase& replicatorTransaction,
            /* [out] */ TValue& value,
            /* [in] */ Common::TimeSpan timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken)
        {
            ApiEntry();

            KSharedPtr<IStoreTransaction<std::int64_t, TValue>> storeTransaction = nullptr;

            this->CreateOrFindTransaction(replicatorTransaction, storeTransaction);

            std::int64_t current;
            bool succeeded;
            ktl::StatusCode status = queue_->TryDequeue(current, succeeded);
            if (!ktl::status::succeeded(status))
            {
                throw ktl::Exception(status);
            }

            if (!succeeded)
            {
                // @TODO - Implement "Read your own write" by inspecting WriteSet
                // However this means we'll also have a small in-memory queue here to properly keep track
                // of status of each item. We can do it in a future release
                co_return false;
            }

            KeyValuePair<std::int64_t, TValue> result;

            // @TODO - Merge these two calls into one call
            // Retrieve the value
            bool gotValue = co_await this->ConditionalGetAsync(*storeTransaction, current, timeout, result, cancellationToken);
            ASSERT_IFNOT(gotValue, "nRCQ: ConditionalGetAsync should always succeed");

            // Remove the item
            bool removed = co_await this->ConditionalRemoveAsync(*storeTransaction, current, timeout, cancellationToken);
            ASSERT_IFNOT(removed, "nRCQ: ConditionalRemoveAsync should always succeed");

            value = result.Value;
            co_return true;
        }

#pragma endregion IReliableConcurrentQueue implementation

        template <typename TValue>
        std::int64_t ReliableConcurrentQueue<TValue>::GetNextId()
        {
            return ++id_;
        }

        template <typename TValue>
        ReliableConcurrentQueue<TValue>::ReliableConcurrentQueue()
            : id_(0)
        {
        }

        template <typename TValue>
        ReliableConcurrentQueue<TValue>::ReliableConcurrentQueue(
            /* [in] */ PartitionedReplicaId const & traceId,
            /* [in] */ IComparer<std::int64_t>& keyComparer,
            /* [in] */ HashFunctionType func,
            /* [in] */ KUriView& name,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ Data::StateManager::IStateSerializer<std::int64_t>& keyStateSerializer,
            /* [in] */ Data::StateManager::IStateSerializer<TValue>& valueStateSerializer)
            : TStore::Store<std::int64_t, TValue>(traceId, keyComparer, func, name, stateProviderId, keyStateSerializer, valueStateSerializer)
            , id_(0)
        {
            ktl::StatusCode status;
            status = ConcurrentQueue<std::int64_t>::Create(this->GetThisAllocator(), QUEUE_SEGMENT_START_SIZE, QUEUE_SEGMENT_MAX_SIZE, queue_);
            if (!ktl::status::succeeded(status))
            {
                this->SetConstructorStatus(status);
                return;
            }

            status = DictionaryChangeForwarder::Create(this->GetThisAllocator(), this, dictionaryChangeForwarder_);
            if (!ktl::status::succeeded(status))
            {
                this->SetConstructorStatus(status);
                return;
            }

            this->set_DictionaryChangeHandler(dictionaryChangeForwarder_.RawPtr());

            // Only need Add/Remove. Not going to receive Update ever. Don't want Rebuilt events as we have
            // a special override that doesn't aggressively load values
            this->set_DictionaryChangeHandlerMask(static_cast<DictionaryChangeEventMask::Enum>(DictionaryChangeEventMask::Add | DictionaryChangeEventMask::Remove));
        }

        template <typename TValue>
        ReliableConcurrentQueue<TValue>::~ReliableConcurrentQueue()
        {
        }
    }
}
