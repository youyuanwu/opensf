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
        /* [in] */ KAllocator& allocator,
        /* [in] */ TxnReplicator::IStateProvider2 *stateProvider,
        /* [in] */ fnNotifyStoreChangeCallback callback,
        /* [in] */ fnCleanupContextCallback cleanupCallback,
        /* [in] */ void* ctx,
        /* [out] */ DictionaryChangeHandler::SPtr& result);

public :
    //
    // IDictionaryChangeHandler methods
    //
    ktl::Awaitable<void> OnAddedAsync(
        /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
        /* [in] */ KeyType key,
        /* [in] */ ValueType value,
        /* [in] */ LONG64 sequenceNumber,
        /* [in] */ bool isPrimary) noexcept;

    ktl::Awaitable<void> OnUpdatedAsync(
        /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
        /* [in] */ KeyType key,
        /* [in] */ ValueType value,
        /* [in] */ LONG64 sequenceNumber,
        /* [in] */ bool isPrimary) noexcept;

    ktl::Awaitable<void> OnRemovedAsync(
        /* [in] */ TxnReplicator::TransactionBase const& replicatorTransaction,
        /* [in] */ KeyType key,
        /* [in] */ LONG64 sequenceNumber,
        /* [in] */ bool isPrimary) noexcept;

    ktl::Awaitable<void> OnRebuiltAsync(/* [in] */ Data::Utilities::IAsyncEnumerator<Data::KeyValuePair<KeyType, Data::KeyValuePair<LONG64, ValueType>>> & enumerableState) noexcept;

private:
    DictionaryChangeHandler(
        /* [in] */ TxnReplicator::IStateProvider2 *stateProvider,
        /* [in] */ fnNotifyStoreChangeCallback callback,
        /* [in] */ fnCleanupContextCallback cleanupCallback,
        /* [in] */ void* ctx);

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
    static NTSTATUS StaticInit(/* [in] */ KAllocator &allocator);

private:
    static Common::atomic_bool s_initialized;
    static Data::TStore::ConcurrentDictionary2<Transaction *, KSharedArray<StoreChangeDataItem>::SPtr>::SPtr s_txnChangeDict;
    static std::mutex s_txnChangeDictLock;
#endif
};

