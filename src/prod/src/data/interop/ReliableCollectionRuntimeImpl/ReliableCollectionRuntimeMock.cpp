// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "RuntimeApiTypes.h"

import std;
#pragma warning(disable : 4100)  

/*
void MOCK_CLUSTER_Initialize(LPCWSTR serviceTypeName, uint32_t port)
{
}

void AddContextThreadWorker(AddPartitionContextCallback add, KEY_TYPE key, TxnReplicatorHandle hReplicator, PARTITION_HANDLE hPartition)
{
    add(key, hReplicator, hPartition);
}

void MOCK_CLUSTER_ReliableServices_Initialize(AddPartitionContextCallback add, RemovePartitionContextCallback remove)
{
    auto pfnInitTestFunc = ReliableCollections::This()->GetInitializeTestFunc();

    TxnReplicatorHandle hReplicator;
    PARTITION_HANDLE hPartition;
    pfnInitTestFunc(u"NodeReliableCollectionTest", &hReplicator, &hPartition);

    thread addContextWorkerThread(AddContextThreadWorker, add, (KEY_TYPE)0, hReplicator, hPartition);
    addContextWorkerThread.join();
}

void MOCK_Initialize(LPCWSTR serviceTypeName, uint32_t port)
{

}

void MOCK_ReliableServices_Initialize(AddPartitionContextCallback add, RemovePartitionContextCallback remove)
{
    thread addContextWorkerThread(AddContextThreadWorker, add, (KEY_TYPE)0, (TxnReplicatorHandle) 0x100, (PARTITION_HANDLE) 0x100);
    addContextWorkerThread.join();
}
*/
void MOCK_Store_Release(/* [in] */ StateProviderHandle stateProviderHandle) { }

void MOCK_Transaction_Release(/* [in] */ TransactionHandle txn) {}

HRESULT MOCK_TxnReplicator_GetOrAddStateProviderAsync(
    /* [in] */ TxnReplicatorHandle txnReplicator,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR name,
    /* [in] */ LPCWSTR lang,
    /* [in] */ StateProvider_Info* stateProviderInfo,
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [out] */ StateProviderHandle* stateProvider,
    /* [out] */ BOOL* alreadyExist,
    /* [in] */ fnNotifyGetOrAddStateProviderAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    *alreadyExist = true;
    *stateProvider = (StateProviderHandle)0x100;
    *synchronousComplete = false;
    callback(ctx, S_OK, *stateProvider, true);
    return S_OK;
}

HRESULT MOCK_TxnReplicator_CreateTransaction(
    /* [in] */ TxnReplicatorHandle txnReplicator,
    /* [out] */ TransactionHandle* txn)
{
    *txn = (TransactionHandle) 0x200;
    return S_OK;
}

void MOCK_TxnReplicator_Release(
    /* [in] */ TxnReplicatorHandle txnReplicator)
{
}

HRESULT MOCK_TxnReplicator_BackupAsync(
    /* [in] */ TxnReplicatorHandle txnReplicator,
    /* [in] */ fnUploadAsync uploadAsyncCallback,
    /* [in] */ Backup_Option backupOption,
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [in] */ fnNotifyAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    Backup_Info backup_info = {};
    uploadAsyncCallback(ctx, backup_info,
        [](void* context, BOOL result) {

        },
        nullptr);
    callback(ctx, S_OK);
    return S_OK;
}

HRESULT MOCK_TxnReplicator_BackupAsync2(
    /* [in] */ TxnReplicatorHandle txnReplicator,
    /* [in] */ fnUploadAsync2 uploadAsyncCallback,
    /* [in] */ Backup_Option backupOption,
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [in] */ fnNotifyAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    Backup_Info2 backup_info = {};
    uploadAsyncCallback(ctx, &backup_info, sizeof(backup_info),
        [](void* context, BOOL result) {

    },
        nullptr);
    callback(ctx, S_OK);
    return S_OK;
}

HRESULT MOCK_TxnReplicator_RestoreAsync(
    /* [in] */ TxnReplicatorHandle txnReplicator,
    /* [in] */ LPCWSTR backupFolder,
    /* [in] */ Restore_Policy restorePolicy,
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle*  cts,
    /* [in] */ fnNotifyAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronouscomplete)
{
    if (cts != nullptr)
        *cts = (CancellationTokenSourceHandle)0x900;
    callback(ctx, S_OK);
    return S_OK;
}

HRESULT MOCK_Transaction_CommitAsync(
    /* [in] */ TransactionHandle txn,
    /* [in] */ fnNotifyAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    *synchronousComplete = false;
    callback(ctx, S_OK);
    return S_OK;
}

HRESULT MOCK_Transaction_Abort(
    /* [in] */ TransactionHandle txn)
{
    return S_OK;
}

using std::map;
using std::u16string;
using std::vector;

map<u16string, vector<char>> g_dict;

HRESULT MOCK_Store_GetCount(
    /* [in] */ StateProviderHandle stateProvider,
    /* [out] */ std::int64_t* count)
{
    *count = g_dict.size();
    return S_OK;
}

HRESULT MOCK_Store_AddAsync(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR key,
    /* [in] */ size_t objectHandle,
    /* [in] */ void* bytes,                    // serailized byte array of object
    /* [in] */ std::uint32_t bytesLength,             // byte array length
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [in] */ fnNotifyAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    *synchronousComplete = false;
    char* pchBytes = reinterpret_cast<char *>(bytes);
    g_dict.insert(
        std::pair<u16string, vector<char>>(
            (char16_t*)key, 
            vector<char>(pchBytes, pchBytes + bytesLength)));

    callback(ctx, S_OK);
    return S_OK;
}

HRESULT MOCK_Store_ConditionalUpdateAsync(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR key,
    /* [in] */ size_t objectHandle,
    /* [in] */ void* bytes,
    /* [in] */ std::uint32_t bytesLength,
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [in] */ std::int64_t conditionalVersion,
    /* [out] */ BOOL* updated,
    /* [in] */ fnNotifyUpdateAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{    
    u16string u16key((char16_t*)key);

    if (g_dict.find(u16key) != g_dict.end())
    {
        *updated = true;
        char *pchBytes = reinterpret_cast<char *>(bytes);
        g_dict[u16key].assign(pchBytes, pchBytes + bytesLength);
    }
    else
    {
        *updated = false;
    }

    *synchronousComplete = false;
    callback(ctx, S_OK, *updated);

    return S_OK;
}

HRESULT MOCK_Store_ConditionalRemoveAsync(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR key,
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [in] */ std::int64_t conditionalVersion,
    /* [out] */ BOOL* removed,
    /* [in] */ fnNotifyRemoveAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    u16string u16key((char16_t*)key);
    
    if (g_dict.find(u16key) != g_dict.end())
    {
        *removed = true;
        g_dict.erase(u16key);
    }
    else
    {
        *removed = false;
    }

    *synchronousComplete = false;
    callback(ctx, S_OK, *removed);

    return S_OK;
}

HRESULT MOCK_Store_ConditionalGetAsync(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR key,
    /* [in] */ std::int64_t timeout,
    /* [in] */ Store_LockMode lockMode,
    /* [out] */ size_t* objectHandle,
    /* [out] */ Buffer* value,
    /* [out] */ std::int64_t* versionSequenceNumber,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [out] */ BOOL* found,
    /* [in] */ fnNotifyGetAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    u16string u16key((char16_t*)key);

    if (g_dict.find(u16key) != g_dict.end())
    {
        vector<char> &allBytes = g_dict[u16key];
        
        *found = true;
        value->Bytes = allBytes.data();
        value->Length = (std::uint32_t)allBytes.size();
    }
    else
    {
        *found = false;
        value->Bytes = NULL;
        value->Length = 0;
    }

    *versionSequenceNumber = 1;
    *objectHandle = NULL;
    if (cts != nullptr)
        *cts = NULL;
    *synchronousComplete = false;
    
    callback(ctx, S_OK, *found, *objectHandle, value->Bytes, value->Length, *versionSequenceNumber);

    return S_OK;
}

HRESULT MOCK_Store_ContainsKeyAsync(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR key,
    /* [in] */ std::int64_t timeout,
    /* [in] */ Store_LockMode lockMode,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [out] */ BOOL* found,
    /* [in] */ fnNotifyContainsKeyAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    u16string u16key((char16_t*)key);
    
    if (g_dict.find(u16key) != g_dict.end())
    {
        *found = true;
    }
    else
    {
        *found = false;
    }

    *synchronousComplete = false;
    callback(ctx, S_OK, *found);

    return S_OK;
}

class KeyEnumerator
{
public :
    KeyEnumerator()
    {
        _it = g_dict.begin();
        _end = g_dict.end();
        _first = true;
    }

    KeyEnumerator(u16string firstKey, u16string lastKey)
    {
        if (firstKey.empty()) {
            _it = g_dict.begin();
        }
        else {
            _it = g_dict.lower_bound(firstKey);
        }

        if (lastKey.empty()) {
            _end = g_dict.end();
        }
        else {
            _end = g_dict.upper_bound(lastKey);
        }
        _first = true;
    }

    bool MoveNext()
    {
        if (_it == _end)
            return false;

        if (_first)
            _first = false;
        else {

            ++_it;
        }

        if (_it == _end)
            return false;

        return true;
    }

    const u16string &Current()
    {
        return _it->first;
    }

private :
    map<u16string, vector<char>>::iterator _it;
    map<u16string, vector<char>>::iterator _end;
    bool _first;
};

HRESULT MOCK_Store_CreateKeyEnumeratorAsync(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR firstKey,
    /* [in] */ LPCWSTR lastKey,
    /* [out] */ StoreKeyEnumeratorHandle* enumerator,
    /* [in] */ fnNotifyCreateKeyEnumeratorAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    *enumerator = NULL;
    *synchronousComplete = false;
    u16string firstKey_str = (firstKey) ? u16string((char16_t*)firstKey) : u16string();
    u16string lastKey_str = (lastKey) ? u16string((char16_t*)lastKey) : u16string();
    callback(ctx, S_OK, (StoreKeyEnumeratorHandle) new KeyEnumerator(firstKey_str, lastKey_str));
    return S_OK;
}

HRESULT MOCK_StoreKeyEnumerator_MoveNext(
     StoreKeyEnumeratorHandle enumerator,
    BOOL* advanced,
    LPCWSTR * key)
{
    KeyEnumerator *pEnumerator = (KeyEnumerator *) enumerator;
    *advanced = pEnumerator->MoveNext();
    if (*advanced) 
        *key = (LPCWSTR)pEnumerator->Current().c_str();
    return S_OK;
}

void MOCK_StoreKeyEnumerator_Release(StoreKeyEnumeratorHandle enumerator)
{
    KeyEnumerator *pEnumerator = (KeyEnumerator *) enumerator;

    delete pEnumerator;
}

HRESULT MOCK_Store_CreateEnumeratorAsync(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ TransactionHandle txn,
    /* [out] */ StoreKeyValueAsyncEnumeratorHandle* enumerator,
    /* [in] */ fnNotifyCreateEnumeratorAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    *enumerator = NULL;
    *synchronousComplete = false;
    callback(ctx, S_OK, (StoreKeyEnumeratorHandle) new KeyEnumerator());
    return S_OK;
}

HRESULT MOCK_Store_CreateRangedEnumeratorAsync(
    /* [in] */ StoreHandle store,
    /* [in] */ TransactionHandle txn,
    /* [in] */ LPCWSTR firstKey,
    /* [in] */ LPCWSTR lastKey,
    /* [out] */ StoreKeyValueAsyncEnumeratorHandle* enumerator,
    /* [in] */ fnNotifyCreateEnumeratorAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    *enumerator = NULL;
    *synchronousComplete = false;
    u16string firstKey_str = (firstKey) ? u16string((char16_t*)firstKey) : u16string();
    u16string lastKey_str = (lastKey) ? u16string((char16_t*)lastKey) : u16string();
    callback(ctx, S_OK, (StoreKeyEnumeratorHandle) new KeyEnumerator(firstKey_str, lastKey_str));
    return S_OK;
}

void MOCK_StoreKeyValueEnumerator_Release(
    /* [in] */ StoreKeyValueAsyncEnumeratorHandle enumerator)
{
    KeyEnumerator *pEnumerator = (KeyEnumerator *)enumerator;

    delete pEnumerator;
}

HRESULT MOCK_StoreKeyValueEnumerator_MoveNextAsync(
    /* [in] */ StoreKeyValueAsyncEnumeratorHandle enumerator,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [out] */ BOOL* advanced,
    /* [out] */ LPCWSTR* key,
    /* [out] */ size_t* objectHandle,
    /* [out] */ Buffer* value,
    /* [out] */ std::int64_t* versionSequenceNumber,
    /* [in] */ fnNotifyStoreKeyValueEnumeratorMoveNextAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    KeyEnumerator *pEnumerator = (KeyEnumerator *)enumerator;
    *advanced = pEnumerator->MoveNext();
    if (*advanced)
    {
        *key = (LPCWSTR)pEnumerator->Current().c_str();
        vector<char> &allBytes = g_dict[pEnumerator->Current()];

        value->Bytes = allBytes.data();
        value->Length = (std::uint32_t)allBytes.size();
        *versionSequenceNumber = 1;
        *objectHandle = 0;
    }
    return S_OK;
}

void MOCK_CancellationTokenSource_Cancel(CancellationTokenSourceHandle cts) {}
void MOCK_CancellationTokenSource_Release(CancellationTokenSourceHandle cts) {}

void MOCK_Buffer_Release(BufferHandle handle) {}

HRESULT MOCK_Store_SetNotifyStoreChangeCallback(
    /* [in] */ StateProviderHandle stateProvider,
    /* [in] */ fnNotifyStoreChangeCallback callback,
    /* [in] */ fnCleanupContextCallback cleanupCallback,
    /* [in] */ void *ctx)
{
    return S_OK;
}

HRESULT MOCK_TxnReplicator_SetNotifyStateManagerChangeCallback(
    /* [in] */ TxnReplicatorHandle txnReplicator,
    /* [in] */ fnNotifyStateManagerChangeCallback callback,
    /* [in] */ fnCleanupContextCallback cleanupCallback,
    /* [in] */ void *ctx)
{
    return S_OK;
}

HRESULT MOCK_StateProvider_GetInfo(
    /* [in] */ StateProviderHandle stateProviderHandle,
    /* [in] */ LPCWSTR lang,
    /* [out] */ StateProvider_Info* stateProvider_Info)
{
    return S_OK;
}

void MOCK_AddRef(/* [in] */ void* handle)
{

}

HRESULT MOCK_TxnReplicator_GetInfo(
    /* [in] */ TxnReplicatorHandle txnReplicator,
    /* [in][out] */ TxnReplicator_Info* info)
{
    info->LastStableSequenceNumber = 1000;
    info->LastCommittedSequenceNumber = 1000;
    info->CurrentEpoch.DataLossNumber = 1;
    info->CurrentEpoch.ConfigurationNumber = 1;
    info->CurrentEpoch.Reserved = nullptr;
    return S_OK;
}

void GetReliableCollectionMockApiTable(ReliableCollectionApis* reliableCollectionApis)
{
    if (reliableCollectionApis == nullptr)
        return;

    *reliableCollectionApis = ReliableCollectionApis{
        MOCK_Store_Release,
        MOCK_Store_ConditionalGetAsync,
        MOCK_Store_AddAsync,
        MOCK_Store_ConditionalUpdateAsync,
        MOCK_Store_ConditionalRemoveAsync,
        MOCK_Store_GetCount,
        MOCK_Store_CreateKeyEnumeratorAsync,
        MOCK_Store_CreateEnumeratorAsync,
        MOCK_Transaction_Release,
        MOCK_Transaction_CommitAsync,
        MOCK_Transaction_Abort,
        MOCK_TxnReplicator_CreateTransaction,
        nullptr, //GetTxnReplicator,
        MOCK_TxnReplicator_Release,
        MOCK_TxnReplicator_GetOrAddStateProviderAsync,
        nullptr, //TxnReplicator_AddStateProviderAsync,
        nullptr, //TxnReplicator_RemoveStateProviderAsync,
        nullptr, //TxnReplicator_CreateEnumerator,
        nullptr, //TxnReplicator_GetStateProvider,
        MOCK_TxnReplicator_BackupAsync,
        MOCK_TxnReplicator_RestoreAsync,
        MOCK_CancellationTokenSource_Cancel,
        MOCK_CancellationTokenSource_Release,
        nullptr, //StateProviderEnumerator_Release,
        nullptr, //StateProviderEnumerator_MoveNext,
        MOCK_StoreKeyEnumerator_Release,
        MOCK_StoreKeyEnumerator_MoveNext,
        MOCK_StoreKeyValueEnumerator_Release,
        MOCK_StoreKeyValueEnumerator_MoveNextAsync,
        nullptr, //Test_UseEnv,
        MOCK_Buffer_Release,
        MOCK_Store_SetNotifyStoreChangeCallback,
        MOCK_TxnReplicator_SetNotifyStateManagerChangeCallback,
        nullptr, // TxnReplicator_SetNotifyTransactionChangeCallback
        MOCK_AddRef,
        MOCK_AddRef,
        MOCK_AddRef,
        MOCK_AddRef,
        nullptr, // SetNotifyStoreChangeCallbackMask
        MOCK_StateProvider_GetInfo,
        MOCK_AddRef,
        MOCK_Store_Release,
        nullptr, // Transaction_GetInfo
        nullptr, // Transaction_GetVisibilitySequenceNumberAsync
        nullptr, // Transaction_Dispose
        MOCK_Store_CreateRangedEnumeratorAsync,
        MOCK_Store_ContainsKeyAsync,
        MOCK_TxnReplicator_GetInfo,
        nullptr, // PrimaryReplicator_UpdateReplicatorSettings
        nullptr,
        nullptr,
        nullptr,
        MOCK_TxnReplicator_BackupAsync2
    };
}
