// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include "RuntimeApiTypes.h"

class DictionaryChangeHandler 
    : public KObject<DictionaryChangeHandler>
    , public KShared<DictionaryChangeHandler>
    , public Data::TStore::IDictionaryChangeHandler<KString::SPtr, KBuffer::SPtr>
{
    K_FORCE_SHARED(DictionaryChangeHandler);
    K_SHARED_INTERFACE_IMP(IDictionaryChangeHandler);

public:
    using KeyType = KString::SPtr;
    using ValueType = KBuffer::SPtr;

    static HRESULT Create(
        KAllocator& allocator,
        TxnReplicator::IStateProvider2 *stateProvider,
        fnNotifyStoreChangeCallback callback,
        fnCleanupContextCallback cleanupCallback,
        void* ctx,
        DictionaryChangeHandler::SPtr& result);

public :
    //
    // IDictionaryChangeHandler methods
    //
    ktl::Awaitable<void> OnAddedAsync(
        TxnReplicator::TransactionBase const& replicatorTransaction,
        KeyType key,
        ValueType value,
        LONG64 sequenceNumber,
        bool isPrimary) noexcept;

    ktl::Awaitable<void> OnUpdatedAsync(
        TxnReplicator::TransactionBase const& replicatorTransaction,
        KeyType key,
        ValueType value,
        LONG64 sequenceNumber,
        bool isPrimary) noexcept;

    ktl::Awaitable<void> OnRemovedAsync(
        TxnReplicator::TransactionBase const& replicatorTransaction,
        KeyType key,
        LONG64 sequenceNumber,
        bool isPrimary) noexcept;

    ktl::Awaitable<void> OnRebuiltAsync(Data::Utilities::IAsyncEnumerator<Data::KeyValuePair<KeyType, Data::KeyValuePair<LONG64, ValueType>>> & enumerableState) noexcept;

private:
    DictionaryChangeHandler(
        TxnReplicator::IStateProvider2 *stateProvider,
        fnNotifyStoreChangeCallback callback,
        fnCleanupContextCallback cleanupCallback,
        void* ctx);

#ifdef FEATURE_DICTIONARY_NOTIFICATION_BATCHING
    struct StoreChangeDataItem
    {
        DictionaryChangeHandler::SPtr Handler;
        StoreChangeKind Kind;
        void *Data;
    };

    static NTSTATUS AppendData(TxnReplicator::Transaction *txn, StoreChangeDataItem item);
    static NTSTATUS FlushData(TxnReplicator::Transaction *txn);
#endif

private:
    fnNotifyStoreChangeCallback notifyStoreChangeCallback_;
    fnCleanupContextCallback cleanupContextCallback_;
	TxnReplicator::IStateProvider2 *stateProvider_;        // weak reference to avoid cycles - the notification always come from store
    void* ctx_;
    StoreChangeData_Rebuild rebuildData_;

#ifdef FEATURE_DICTIONARY_NOTIFICATION_BATCHING
private:
    static NTSTATUS StaticInit(KAllocator &allocator);

private:
    static Common::atomic_bool s_initialized;
    static Data::TStore::ConcurrentDictionary2<Transaction *, KSharedArray<StoreChangeDataItem>::SPtr>::SPtr s_txnChangeDict;
    static std::mutex s_txnChangeDictLock;
#endif
};

