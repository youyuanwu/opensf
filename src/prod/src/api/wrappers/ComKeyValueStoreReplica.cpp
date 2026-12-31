// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/ComBaseImports.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/AsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/StringUtility.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "ServiceModel/store/RestoreSettings.h"

module opensf.api.store;

import std;
import opensf.fabrictypes;
import opensf.api.transactions;

namespace Api
{
    // {2335b1e4-7253-48d9-8b9a-bbdc86697a93}
    static const GUID CLSID_ComKeyValueStoreReplica =
    {0x2335b1e4,0x7253,0x48d9,{0x8b,0x9a,0xbb,0xdc,0x86,0x69,0x7a,0x93}};

    class ComKeyValueStoreReplica :
        public IFabricKeyValueStoreReplica6,
        private ComStatefulServiceReplica
    {
        DENY_COPY(ComKeyValueStoreReplica)

        BEGIN_COM_INTERFACE_LIST(ComKeyValueStoreReplica)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreReplica, IFabricKeyValueStoreReplica)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreReplica2, IFabricKeyValueStoreReplica2)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreReplica3, IFabricKeyValueStoreReplica3)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreReplica4, IFabricKeyValueStoreReplica4)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreReplica5, IFabricKeyValueStoreReplica5)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreReplica6, IFabricKeyValueStoreReplica6)
            COM_INTERFACE_ITEM(CLSID_ComKeyValueStoreReplica, ComKeyValueStoreReplica)
            COM_DELEGATE_TO_BASE_ITEM(ComStatefulServiceReplica)
        END_COM_INTERFACE_LIST()

    public:
        ComKeyValueStoreReplica(IKeyValueStoreReplicaPtr const & impl);
        virtual ~ComKeyValueStoreReplica();

        IKeyValueStoreReplicaPtr const & get_Impl() const { return impl_; }

        //
        // IFabricStatefulServiceReplica methods
        //
        HRESULT STDMETHODCALLTYPE BeginOpen(
            /* [in] */ FABRIC_REPLICA_OPEN_MODE openMode,
            /* [in] */ IFabricStatefulServicePartition *partition,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

        HRESULT STDMETHODCALLTYPE EndOpen(
            /* [in] */ IFabricAsyncOperationContext *context,
            /* [retval][out] */ IFabricReplicator **replicator);

        HRESULT STDMETHODCALLTYPE BeginChangeRole(
            /* [in] */ FABRIC_REPLICA_ROLE newRole,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

        HRESULT STDMETHODCALLTYPE EndChangeRole(
            /* [in] */ IFabricAsyncOperationContext *context,
            /* [retval][out] */ IFabricStringResult **serviceAddress);

        HRESULT STDMETHODCALLTYPE BeginClose(
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

        HRESULT STDMETHODCALLTYPE EndClose(
            /* [in] */ IFabricAsyncOperationContext *context);

        void STDMETHODCALLTYPE Abort(void);

        //
        // IFabricKeyValueStoreReplica methods
        //
        HRESULT STDMETHODCALLTYPE GetCurrentEpoch(
            /* [out] */ FABRIC_EPOCH *currentEpoch);

        HRESULT STDMETHODCALLTYPE UpdateReplicatorSettings(
            /* [in] */ const FABRIC_REPLICATOR_SETTINGS *replicatorSettings);

        HRESULT STDMETHODCALLTYPE CreateTransaction(
            /* [retval][out] */ IFabricTransaction **transaction);

        HRESULT STDMETHODCALLTYPE Add(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [in] */ LONG valueSizeInBytes,
            /* [size_is][in] */ const BYTE *value);

        HRESULT STDMETHODCALLTYPE Remove(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber);

        HRESULT STDMETHODCALLTYPE Update(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [in] */ LONG valueSizeInBytes,
            /* [size_is][in] */ const BYTE *value,
            /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber);

        HRESULT STDMETHODCALLTYPE Get(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [retval][out] */ IFabricKeyValueStoreItemResult **result);

        HRESULT STDMETHODCALLTYPE GetMetadata(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [retval][out] */ IFabricKeyValueStoreItemMetadataResult **result);

        HRESULT STDMETHODCALLTYPE Contains(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [retval][out] */ BOOLEAN *result);

        HRESULT STDMETHODCALLTYPE Enumerate(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result);

        HRESULT STDMETHODCALLTYPE EnumerateByKey(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR keyPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result);

        HRESULT STDMETHODCALLTYPE EnumerateMetadata(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result);

        HRESULT STDMETHODCALLTYPE EnumerateMetadataByKey(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR keyPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result);

        //
        // IFabricKeyValueStoreReplica2 methods
        //
        HRESULT STDMETHODCALLTYPE Backup(
            /* [in] */ LPCWSTR backupDirectory);

        HRESULT STDMETHODCALLTYPE Restore(
            /* [in] */ LPCWSTR backupDirectory);

        HRESULT STDMETHODCALLTYPE CreateTransaction2(
            /* [in] */ const FABRIC_KEY_VALUE_STORE_TRANSACTION_SETTINGS * settings,
            /* [retval][out] */ IFabricTransaction **transaction);

        //
        // IFabricKeyValueStoreReplica3 methods
        //

        HRESULT STDMETHODCALLTYPE BeginBackup(
            /* [in] */ LPCWSTR backupDirectory,
            /* [in] */ FABRIC_STORE_BACKUP_OPTION backupOption,
            /* [in] */ IFabricStorePostBackupHandler *postBackupHandler,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

        HRESULT STDMETHODCALLTYPE EndBackup(
            /* [in] */ IFabricAsyncOperationContext *context);

        //
        // IFabricKeyValueStoreReplica4 methods
        //

        HRESULT STDMETHODCALLTYPE BeginRestore(
            /* [in] */ LPCWSTR backupDirectory,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

        HRESULT STDMETHODCALLTYPE EndRestore(
            /* [in] */ IFabricAsyncOperationContext *context);

        //
        // IFabricKeyValueStoreReplica5 methods
        //

        HRESULT STDMETHODCALLTYPE TryAdd(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [in] */ LONG valueSizeInBytes,
            /* [size_is][in] */ const BYTE *value,
            /* [retval][out] */ BOOLEAN *added);

        HRESULT STDMETHODCALLTYPE TryRemove(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
            /* [retval][out] */ BOOLEAN *exists);

        HRESULT STDMETHODCALLTYPE TryUpdate(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [in] */ LONG valueSizeInBytes,
            /* [size_is][in] */ const BYTE *value,
            /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
            /* [retval][out] */ BOOLEAN *exists);

        HRESULT STDMETHODCALLTYPE TryGet(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [retval][out] */ IFabricKeyValueStoreItemResult **result);

        HRESULT STDMETHODCALLTYPE TryGetMetadata(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR key,
            /* [retval][out] */ IFabricKeyValueStoreItemMetadataResult **result);

        HRESULT STDMETHODCALLTYPE EnumerateByKey2(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR keyPrefix,
            /* [in] */ BOOLEAN strictPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result);

        HRESULT STDMETHODCALLTYPE EnumerateMetadataByKey2(
            /* [in] */ IFabricTransactionBase *transaction,
            /* [in] */ LPCWSTR keyPrefix,
            /* [in] */ BOOLEAN strictPrefix,
            /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result);

        //
        // IFabricKeyValueStoreReplica6 methods
        //

        HRESULT STDMETHODCALLTYPE BeginRestore2(
            /* [in] */ LPCWSTR backupDirectory,
            /* [in] */ FABRIC_KEY_VALUE_STORE_RESTORE_SETTINGS * settings,
            /* [in] */ IFabricAsyncOperationCallback *callback,
            /* [retval][out] */ IFabricAsyncOperationContext **context);

    private:

        class BackupOperationContext;
        class RestoreOperationContext;

        IKeyValueStoreReplicaPtr impl_;
    };
}

using namespace Common;
using namespace Api;
using namespace Store;

StringLiteral const TraceComponent("ComKeyValueStoreReplica");

// ********************************************************************************************************************
// ComKeyValueStoreReplica::RestoreOperationContext Implementation
//

// {566BE0DD-D55B-4E9C-B058-0A467E7F40CB}
static const GUID CLSID_ComKeyValueStoreReplica_RestoreOperationContext =
{ 0x566be0dd, 0xd55b, 0x4e9c, { 0xb0, 0x58, 0xa, 0x46, 0x7e, 0x7f, 0x40, 0xcb } };

class ComKeyValueStoreReplica::RestoreOperationContext : public ComAsyncOperationContext
{
    DENY_COPY(RestoreOperationContext);

    COM_INTERFACE_AND_DELEGATE_LIST(
        RestoreOperationContext,
        CLSID_ComKeyValueStoreReplica_RestoreOperationContext,
        RestoreOperationContext,
        ComAsyncOperationContext)

public:
    RestoreOperationContext(/* [in] */ ComKeyValueStoreReplica & owner)
        : ComAsyncOperationContext()
        , owner_(owner)
        , settings_()
    {
    }

    virtual ~RestoreOperationContext()
    {
    }

    HRESULT Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in] */ std::wstring const & backupDir,
        /* [in] */ FABRIC_KEY_VALUE_STORE_RESTORE_SETTINGS * settings,
        /* [in] */ IFabricAsyncOperationCallback * callback)
    {
        backupDir_ = backupDir;

        if (settings != NULL)
        {
            auto error = settings_.FromPublicApi(*settings);
            if (!error.IsSuccess()) { return error.ToHResult(); }
        }

        HRESULT hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        return hr;
    }

    static HRESULT End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (!context) { return E_POINTER; }

        ComPointer<RestoreOperationContext> thisOperation(context, CLSID_ComKeyValueStoreReplica_RestoreOperationContext);
        auto hr = thisOperation->get_Result();

        return hr;
    }

protected:
    virtual void OnStart(AsyncOperationSPtr const & proxySPtr)
    {
        auto operation = owner_.impl_->BeginRestore(
            backupDir_,
            settings_,
            [this](AsyncOperationSPtr const & operation){ this->FinishRestore(operation); },
            proxySPtr);
    }

private:
    void FinishRestore(AsyncOperationSPtr const & operation)
    {
        auto error = owner_.impl_->EndRestore(operation);
        TryComplete(operation->get_State(), error.ToHResult());
    }

private:
    ComKeyValueStoreReplica & owner_;
    std::wstring backupDir_;
    Store::RestoreSettings settings_;
};

// ********************************************************************************************************************
// ComKeyValueStoreReplica::BackupOperationContext Implementation
//

// {AEE97E9F-052B-4F1B-9F34-8BD274AA8AC0}
static const GUID CLSID_ComKeyValueStoreReplica_BackupOperationContext =
{ 0xaee97e9f, 0x52b, 0x4f1b, { 0x9f, 0x34, 0x8b, 0xd2, 0x74, 0xaa, 0x8a, 0xc0 } };

class ComKeyValueStoreReplica::BackupOperationContext :
public ComAsyncOperationContext
{
    DENY_COPY(BackupOperationContext);

    COM_INTERFACE_AND_DELEGATE_LIST(
        BackupOperationContext,
        CLSID_ComKeyValueStoreReplica_BackupOperationContext,
        BackupOperationContext,
        ComAsyncOperationContext)

public:
    BackupOperationContext(/* [in] */ ComKeyValueStoreReplica & owner)
        : ComAsyncOperationContext()
        , owner_(owner)
    {
    }

    virtual ~BackupOperationContext()
    {
    }

    HRESULT Initialize(
        /* [in] */ ComponentRootSPtr const & rootSPtr,
        /* [in] */ std::wstring const & backupDir,
        /* [in] */ FABRIC_STORE_BACKUP_OPTION backupOption,
        /* [in] */ IFabricStorePostBackupHandler * postBackupHandler,
        /* [in] */ IFabricAsyncOperationCallback * callback)
    {
        backupDir_ = backupDir;
        backupOption_ = backupOption;

        postBackupHandler_ = Api::CreatePostBackupHandler(postBackupHandler);
                
        HRESULT hr = this->ComAsyncOperationContext::Initialize(rootSPtr, callback);
        return hr;
    }

    static HRESULT End(/* [in] */ IFabricAsyncOperationContext * context)
    {
        if (!context) { return E_POINTER; }

        ComPointer<BackupOperationContext> thisOperation(context, CLSID_ComKeyValueStoreReplica_BackupOperationContext);
        auto hr = thisOperation->get_Result();

        return hr;
    }

protected:
    virtual void OnStart(AsyncOperationSPtr const & proxySPtr)
    {
        auto operation = owner_.impl_->BeginBackup(
            backupDir_,
            backupOption_,
            postBackupHandler_,
            [this](AsyncOperationSPtr const & operation){ this->FinishBackup(operation); },
            proxySPtr);
    }

private:
    void FinishBackup(AsyncOperationSPtr const & operation)
    {
        auto error = owner_.impl_->EndBackup(operation);
        TryComplete(operation->get_State(), error.ToHResult());
    }

private:
    ComKeyValueStoreReplica & owner_;
    std::wstring backupDir_;
    FABRIC_STORE_BACKUP_OPTION backupOption_;
    Api::IStorePostBackupHandlerPtr postBackupHandler_;
};

// ********************************************************************************************************************
// ComKeyValueStoreReplica::ComKeyValueStoreReplica Implementation
//

ComKeyValueStoreReplica::ComKeyValueStoreReplica(IKeyValueStoreReplicaPtr const & impl)
    : IFabricKeyValueStoreReplica6(),
    ComStatefulServiceReplica(IStatefulServiceReplicaPtr((IStatefulServiceReplica *)impl.get(), impl.get_Root())),
    impl_(impl)
{
}

ComKeyValueStoreReplica::~ComKeyValueStoreReplica()
{
}

HRESULT ComKeyValueStoreReplica::BeginOpen( 
    /* [in] */ FABRIC_REPLICA_OPEN_MODE openMode,
    /* [in] */ IFabricStatefulServicePartition *partition,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    return ComStatefulServiceReplica::BeginOpen(
            openMode,
            partition,
            callback,
            context);
}

HRESULT ComKeyValueStoreReplica::EndOpen( 
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ IFabricReplicator **replicator)
{
    return ComStatefulServiceReplica::EndOpen(
            context,
            replicator);

}

HRESULT ComKeyValueStoreReplica::BeginChangeRole( 
    /* [in] */ FABRIC_REPLICA_ROLE newRole,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    return ComStatefulServiceReplica::BeginChangeRole(
            newRole,
            callback,
            context);
}

HRESULT ComKeyValueStoreReplica::EndChangeRole( 
    /* [in] */ IFabricAsyncOperationContext *context,
    /* [retval][out] */ IFabricStringResult **serviceAddress)
{
    return ComStatefulServiceReplica::EndChangeRole(
            context,
            serviceAddress);
}

HRESULT ComKeyValueStoreReplica::BeginClose( 
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    return ComStatefulServiceReplica::BeginClose(
            callback,
            context);
}

HRESULT ComKeyValueStoreReplica::EndClose( 
    /* [in] */ IFabricAsyncOperationContext *context)
{
    return ComStatefulServiceReplica::EndClose(
            context);
}

void ComKeyValueStoreReplica::Abort(void)
{
    ComStatefulServiceReplica::Abort();
}

HRESULT ComKeyValueStoreReplica::GetCurrentEpoch( 
    /* [out] */ FABRIC_EPOCH *currentEpoch)
{
    if (currentEpoch == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    auto error = impl_->GetCurrentEpoch(*currentEpoch);

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::UpdateReplicatorSettings( 
    /* [in] */ const FABRIC_REPLICATOR_SETTINGS *replicatorSettings)
{
    if (replicatorSettings == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }
    FABRIC_REPLICATOR_SETTINGS_EX1 * replicatorSettingsEx1 = (FABRIC_REPLICATOR_SETTINGS_EX1 *) replicatorSettings->Reserved;

    if (replicatorSettingsEx1 != NULL)
    {
        FABRIC_REPLICATOR_SETTINGS_EX2 * replicatorSettingsEx2 = (FABRIC_REPLICATOR_SETTINGS_EX2 *)replicatorSettingsEx1->Reserved;

        if (replicatorSettingsEx2 != NULL)
        {
            FABRIC_REPLICATOR_SETTINGS_EX3 * replicatorSettingsEx3 = (FABRIC_REPLICATOR_SETTINGS_EX3 *)replicatorSettingsEx2->Reserved;

            if (replicatorSettingsEx3 != NULL)
            {
                FABRIC_REPLICATOR_SETTINGS_EX4 * replicatorSettingsEx4 = (FABRIC_REPLICATOR_SETTINGS_EX4 *)replicatorSettingsEx3->Reserved;
                FAIL_IF_OPTIONAL_PARAM_RESERVED_FIELD_NOT_NULL(replicatorSettingsEx4);
            }
        }
    }

    auto error = impl_->UpdateReplicatorSettings(*replicatorSettings);

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::CreateTransaction( 
    /* [retval][out] */ IFabricTransaction **transaction)
{
    if (transaction == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    ITransactionPtr transactionImpl;
    auto error = impl_->CreateTransaction(FABRIC_TRANSACTION_ISOLATION_LEVEL_DEFAULT, transactionImpl);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    auto transactionCPtr = Api::CreateTransaction(transactionImpl);
    *transaction = transactionCPtr.DetachNoRelease();
    
    return S_OK;
}

HRESULT ComKeyValueStoreReplica::CreateTransaction2( 
    const FABRIC_KEY_VALUE_STORE_TRANSACTION_SETTINGS * settings,
    /* [retval][out] */ IFabricTransaction **transaction)
{
    if (transaction == NULL || settings == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    ITransactionPtr transactionImpl;
    auto error = impl_->CreateTransaction(FABRIC_TRANSACTION_ISOLATION_LEVEL_DEFAULT, *settings, transactionImpl);
    if (!error.IsSuccess()) { return ComUtility::OnPublicApiReturn(error.ToHResult()); }

    auto transactionCPtr = Api::CreateTransaction(transactionImpl);
    *transaction = transactionCPtr.DetachNoRelease();
    
    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::Add( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [in] */ LONG valueSizeInBytes,
    /* [size_is][in] */ const BYTE *value)
{
    if (transaction == NULL || value == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if ((keyStr.length() == 0) || (valueSizeInBytes == 0))
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    auto error = impl_->Add(
        GetTransactionBase(transaction),
        keyStr,
        valueSizeInBytes,
        reinterpret_cast<std::byte const *>(value));

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::Remove( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber)
{
    if (transaction == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    auto error = impl_->Remove(
        GetTransactionBase(transaction),
        keyStr,
        checkSequenceNumber);

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::Update( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [in] */ LONG valueSizeInBytes,
    /* [size_is][in] */ const BYTE *value,
    /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber)
{
    if (transaction == NULL || value == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if ((keyStr.length() == 0) || (valueSizeInBytes == 0))
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    auto error = impl_->Update(
        GetTransactionBase(transaction),
        keyStr,
        valueSizeInBytes,
        reinterpret_cast<std::byte const *>(value),
        checkSequenceNumber);

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::Get( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [retval][out] */ IFabricKeyValueStoreItemResult **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemResultPtr resultImpl;
    auto error = impl_->Get(
        GetTransactionBase(transaction),
        keyStr,
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemResult(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::GetMetadata( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [retval][out] */ IFabricKeyValueStoreItemMetadataResult **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemMetadataResultPtr resultImpl;
    auto error = impl_->GetMetadata(
        GetTransactionBase(transaction),
        keyStr,
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemResult(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::Contains( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [retval][out] */ BOOLEAN *result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    bool contains = false;
    auto error = impl_->Contains(
        GetTransactionBase(transaction),
        keyStr,
        contains);

    if (error.IsSuccess())
    {
        *result = contains;
    }

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::Enumerate( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result)
{
    if (transaction == NULL || result == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    IKeyValueStoreItemEnumeratorPtr resultImpl;
    auto error = impl_->Enumerate(
        GetTransactionBase(transaction),
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::EnumerateByKey( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR keyPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, false /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyPrefixStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateByKey(
        GetTransactionBase(transaction),
        keyPrefixStr,
        true, // strictPrefix
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::EnumerateMetadata( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result)
{
    if (transaction == NULL || result == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    IKeyValueStoreItemMetadataEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateMetadata(
        GetTransactionBase(transaction),
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::EnumerateMetadataByKey( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR keyPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, false /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyPrefixStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemMetadataEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateMetadataByKey(
        GetTransactionBase(transaction),
        keyPrefixStr,
        true, // strictPrefix
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}

HRESULT ComKeyValueStoreReplica::Backup( 
    /* [in] */ LPCWSTR backupDirectory)
{
    std::wstring dir;
    HRESULT hr = StringUtility::LpcwstrToWstring(backupDirectory, false /* acceptsNull */, dir);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (dir.empty())
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    auto error = impl_->Backup(dir);

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}


HRESULT ComKeyValueStoreReplica::Restore( 
    /* [in] */ LPCWSTR backupDirectory)
{
    std::wstring dir;
    HRESULT hr = StringUtility::LpcwstrToWstring(backupDirectory, false /* acceptsNull */, dir);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (dir.empty())
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    auto error = impl_->Restore(dir);

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}

HRESULT ComKeyValueStoreReplica::BeginBackup(
    /* [in] */ LPCWSTR backupDir,
    /* [in] */ FABRIC_STORE_BACKUP_OPTION backupOption,
    /* [in] */ IFabricStorePostBackupHandler *postBackupHandler,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    bool allowNull = (backupOption == FABRIC_STORE_BACKUP_OPTION_TRUNCATE_LOGS_ONLY) ? true : false;
    
    std::wstring dir;
    HRESULT hr = StringUtility::LpcwstrToWstring(backupDir, allowNull, dir);
    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    ComPointer<IUnknown> rootCPtr;
    hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    auto root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    ComPointer<BackupOperationContext> operation
        = make_com<BackupOperationContext>(*this);
        
    hr = operation->Initialize(
        root,
        dir,
        backupOption,
        postBackupHandler,
        callback);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    hr = ComAsyncOperationContext::StartAndDetach(std::move(operation), context);

    return ComUtility::OnPublicApiReturn(hr);
}

HRESULT ComKeyValueStoreReplica::EndBackup(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    HRESULT hr = BackupOperationContext::End(context);

    return ComUtility::OnPublicApiReturn(hr);
}

HRESULT ComKeyValueStoreReplica::BeginRestore(
    /* [in] */ LPCWSTR backupDir,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    std::wstring dir;
    HRESULT hr = StringUtility::LpcwstrToWstring(backupDir, false, dir);
    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    ComPointer<IUnknown> rootCPtr;
    hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    auto root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    ComPointer<RestoreOperationContext> operation
        = make_com<RestoreOperationContext>(*this);

    hr = operation->Initialize(
        root,
        dir,
        NULL,
        callback);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    hr = ComAsyncOperationContext::StartAndDetach(std::move(operation), context);

    return ComUtility::OnPublicApiReturn(hr);
}

HRESULT ComKeyValueStoreReplica::BeginRestore2(
    /* [in] */ LPCWSTR backupDir,
    /* [in] */ FABRIC_KEY_VALUE_STORE_RESTORE_SETTINGS * settings,
    /* [in] */ IFabricAsyncOperationCallback *callback,
    /* [retval][out] */ IFabricAsyncOperationContext **context)
{
    std::wstring dir;
    HRESULT hr = StringUtility::LpcwstrToWstring(backupDir, false, dir);
    if (FAILED(hr))
    {
        return ComUtility::OnPublicApiReturn(hr);
    }

    ComPointer<IUnknown> rootCPtr;
    hr = this->QueryInterface(IID_IUnknown, (void**)rootCPtr.InitializationAddress());
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    auto root = std::make_shared<ComComponentRoot<IUnknown>>(std::move(rootCPtr));

    ComPointer<RestoreOperationContext> operation
        = make_com<RestoreOperationContext>(*this);

    hr = operation->Initialize(
        root,
        dir,
        settings,
        callback);
    if (FAILED(hr)) { return ComUtility::OnPublicApiReturn(hr); }

    hr = ComAsyncOperationContext::StartAndDetach(std::move(operation), context);

    return ComUtility::OnPublicApiReturn(hr);
}

HRESULT ComKeyValueStoreReplica::EndRestore(
    /* [in] */ IFabricAsyncOperationContext *context)
{
    HRESULT hr = RestoreOperationContext::End(context);

    return ComUtility::OnPublicApiReturn(hr);
}

// 
// IFabricKeyValueStoreReplica5 methods
// 

HRESULT ComKeyValueStoreReplica::TryAdd( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [in] */ LONG valueSizeInBytes,
    /* [size_is][in] */ const BYTE *value,
    /* [retval][out] */ BOOLEAN *added)
{
    if (transaction == NULL || value == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if ((keyStr.length() == 0) || (valueSizeInBytes == 0))
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    bool internalAdded = false;
    auto error = impl_->TryAdd(
        GetTransactionBase(transaction),
        keyStr,
        valueSizeInBytes,
        reinterpret_cast<std::byte const *>(value),
        internalAdded);

    *added = internalAdded;

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::TryRemove( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
    /* [retval][out] */ BOOLEAN *exists)
{
    if (transaction == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    bool internalExists = false;
    auto error = impl_->TryRemove(
        GetTransactionBase(transaction),
        keyStr,
        checkSequenceNumber,
        internalExists);

    *exists = internalExists;

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::TryUpdate( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [in] */ LONG valueSizeInBytes,
    /* [size_is][in] */ const BYTE *value,
    /* [in] */ FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
    /* [retval][out] */ BOOLEAN *exists)
{
    if (transaction == NULL || value == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if ((keyStr.length() == 0) || (valueSizeInBytes == 0))
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    bool internalExists = false;
    auto error = impl_->TryUpdate(
        GetTransactionBase(transaction),
        keyStr,
        valueSizeInBytes,
        reinterpret_cast<std::byte const *>(value),
        checkSequenceNumber,
        internalExists);

    *exists = internalExists;

    return ComUtility::OnPublicApiReturn(error.ToHResult());
}
        
HRESULT ComKeyValueStoreReplica::TryGet( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [retval][out] */ IFabricKeyValueStoreItemResult **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemResultPtr resultImpl;
    auto error = impl_->TryGet(
        GetTransactionBase(transaction),
        keyStr,
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    if (resultImpl.get() != nullptr)
    {
        auto resultCPtr = CreateItemResult(resultImpl);
        *result = resultCPtr.DetachNoRelease();
    }
    else
    {
        *result = NULL;
    }

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::TryGetMetadata( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR key,
    /* [retval][out] */ IFabricKeyValueStoreItemMetadataResult **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(key, false /* acceptsNull */, keyStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemMetadataResultPtr resultImpl;
    auto error = impl_->TryGetMetadata(
        GetTransactionBase(transaction),
        keyStr,
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    if (resultImpl.get() != nullptr)
    {
        auto resultCPtr = CreateItemResult(resultImpl);
        *result = resultCPtr.DetachNoRelease();
    }
    else
    {
        *result = NULL;
    }

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::EnumerateByKey2( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR keyPrefix,
    /* [in] */ BOOLEAN strictPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemEnumerator **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, false /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyPrefixStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateByKey(
        GetTransactionBase(transaction),
        keyPrefixStr,
        (strictPrefix != 0),
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}
        
HRESULT ComKeyValueStoreReplica::EnumerateMetadataByKey2( 
    /* [in] */ IFabricTransactionBase *transaction,
    /* [in] */ LPCWSTR keyPrefix,
    /* [in] */ BOOLEAN strictPrefix,
    /* [retval][out] */ IFabricKeyValueStoreItemMetadataEnumerator **result)
{
    if (transaction == NULL || result == NULL) 
    { 
        return ComUtility::OnPublicApiReturn(E_POINTER); 
    }

    std::wstring keyPrefixStr;
    HRESULT hr = StringUtility::LpcwstrToWstring(keyPrefix, false /* acceptsNull */, keyPrefixStr);
    if (FAILED(hr)) 
    { 
        return ComUtility::OnPublicApiReturn(hr);
    }

    if (keyPrefixStr.length() == 0)
    {
        return ComUtility::OnPublicApiReturn(E_INVALIDARG); 
    }

    IKeyValueStoreItemMetadataEnumeratorPtr resultImpl;
    auto error = impl_->EnumerateMetadataByKey(
        GetTransactionBase(transaction),
        keyPrefixStr,
        (strictPrefix != 0),
        resultImpl);
    if (!error.IsSuccess())
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    auto resultCPtr = CreateItemEnumerator(resultImpl);
    *result = resultCPtr.DetachNoRelease();

    return S_OK;
}

ComPointer<IFabricKeyValueStoreReplica> Api::CreateStoreReplica(IKeyValueStoreReplicaPtr const & impl)
{
    return make_com<ComKeyValueStoreReplica, IFabricKeyValueStoreReplica>(impl);
}
