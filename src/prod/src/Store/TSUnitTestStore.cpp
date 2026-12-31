// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TSReplicaTypes.h"
#include "TSLocalStoreTypes.h"
#include "Common/Path.h"
#include "TSUnitTestStore.h"

import std;
import opensf.common.tracing;

using namespace Api;
using namespace Common;
using namespace Store;

StringLiteral const TraceComponent("TSUnitTestStore");

class TSUnitTestStore::CloseAsyncOperation : public AsyncOperation
{
public:
    CloseAsyncOperation(
        /* [in] */ TSUnitTestStore & owner,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & parent)
        : AsyncOperation(callback, parent)
        , owner_(owner)
    {
    }

    static ErrorCode End(AsyncOperationSPtr const & operation)
    {
        return AsyncOperation::End<CloseAsyncOperation>(operation)->Error;
    }

    void OnStart(AsyncOperationSPtr const & thisSPtr) override
    {
        auto operation = owner_.ktlLogger_->BeginClose(
            TimeSpan::MaxValue,
            [this](AsyncOperationSPtr const & operation) { this->OnKtlCloseComplete(operation, false); },
            thisSPtr);
        this->OnKtlCloseComplete(operation, true);
    }

private:

    void OnKtlCloseComplete(AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously)
    {
        if (operation->CompletedSynchronously != expectedCompletedSynchronously) { return; }

        auto const & thisSPtr = operation->Parent;

        auto error = owner_.ktlLogger_->EndClose(operation);

        if (!error.IsSuccess())
        {
            Trace.WriteWarning(TraceComponent, "KtlLogger close failed: {0}", error);
        }

        error = ErrorCode::FirstError(error, owner_.localStore_->Terminate());

        owner_.localStore_->Drain();

        this->TryComplete(thisSPtr, error);
    }

private:
    TSUnitTestStore & owner_;
};

TSUnitTestStore::TSUnitTestStore(std::wstring const & workingDirectory)
    : workingDirectory_(workingDirectory)
    , mockComponentRoot_(std::make_shared<ComponentRoot>())
    , ktlLogger_()
    , localStore_()
{
}

TSUnitTestStore::~TSUnitTestStore()
{
}
        
IReplicatedStoreUPtr TSUnitTestStore::Create(std::wstring const & workingDirectory)
{
    return std::unique_ptr<TSUnitTestStore>(new TSUnitTestStore(workingDirectory));
}

ErrorCode TSUnitTestStore::InitializeLocalStoreForUnittests(bool databaseShouldExist)
{
    (void)databaseShouldExist;

    auto workingDirectory = Path::Combine(workingDirectory_, L"TSUnitTestStore");
    auto nodeConfig = std::make_shared<FabricNodeConfig>();
    ktlLogger_ = std::make_shared<KtlLogger::KtlLoggerNode>(*mockComponentRoot_, workingDirectory, nodeConfig);

    ManualResetEvent openEvent(false);
    auto operation = ktlLogger_->BeginOpen(TimeSpan::MaxValue, [&openEvent](AsyncOperationSPtr const &) { openEvent.Set(); }, AsyncOperationSPtr());

    openEvent.WaitOne();

    auto error = ktlLogger_->EndOpen(operation);

    if (!error.IsSuccess())
    {
        Trace.WriteWarning(TraceComponent, "KtlLogger open failed: {0}", error);

        return error;
    }

    auto replicatedStoreSettings = std::make_unique<TSReplicatedStoreSettings>(workingDirectory);
    localStore_ = std::make_shared<TSLocalStore>(std::move(replicatedStoreSettings), ktlLogger_);

    error = localStore_->Initialize(L"TSUnitTestStore", Federation::NodeId(LargeInteger(0, 42)));

    if (error.IsSuccess())
    {
        error = FabricComponent::Open();
    }

    return error;
}

::FABRIC_TRANSACTION_ISOLATION_LEVEL TSUnitTestStore::GetDefaultIsolationLevel()
{
    return localStore_->Test_GetReplicatedStore()->GetDefaultIsolationLevel();
}

ErrorCode TSUnitTestStore::CreateTransaction(/* [out] */ TransactionSPtr & txSPtr)
{
    return localStore_->Test_GetReplicatedStore()->CreateTransaction(txSPtr);
}

FILETIME TSUnitTestStore::GetStoreUtcFILETIME()
{
    return localStore_->Test_GetReplicatedStore()->GetStoreUtcFILETIME();
}

ErrorCode TSUnitTestStore::CreateEnumerationByTypeAndKey(
    /* [in] */ TransactionSPtr const & txSPtr,
    /* [in] */ std::wstring const & type,
    /* [in] */ std::wstring const & keyStart,
    /* [out] */ EnumerationSPtr & enumerationSPtr)
{
    return localStore_->Test_GetReplicatedStore()->CreateEnumerationByTypeAndKey(
        txSPtr,
        type,
        keyStart,
        enumerationSPtr);
}

ErrorCode TSUnitTestStore::ReadExact(
    /* [in] */ TransactionSPtr const & txSPtr,
    /* [in] */ std::wstring const & type,
    /* [in] */ std::wstring const & keyStart,
    /* [out] */ std::vector<std::byte> & value,
    /* [out] */ std::int64_t & operationLsn)
{
    return localStore_->Test_GetReplicatedStore()->ReadExact(
        txSPtr,
        type,
        keyStart,
        value,
        operationLsn);
}

ErrorCode TSUnitTestStore::ReadExact(
    /* [in] */ TransactionSPtr const & txSPtr,
    /* [in] */ std::wstring const & type,
    /* [in] */ std::wstring const & keyStart,
    /* [out] */ std::vector<std::byte> & value,
    /* [out] */ std::int64_t & operationLsn,
    /* [out] */ FILETIME & lastModified)
{
    return localStore_->Test_GetReplicatedStore()->ReadExact(
        txSPtr,
        type,
        keyStart,
        value,
        operationLsn,
        lastModified);
}

bool TSUnitTestStore::GetIsActivePrimary() const
{
    return localStore_->Test_GetReplicatedStore()->GetIsActivePrimary();
}

ErrorCode TSUnitTestStore::GetLastCommittedSequenceNumber(/* [out] */ FABRIC_SEQUENCE_NUMBER & lsn)
{
    return localStore_->Test_GetReplicatedStore()->GetLastCommittedSequenceNumber(lsn);
}

ErrorCode TSUnitTestStore::CreateSimpleTransaction(
    /* [out] */ TransactionSPtr & txSPtr)
{
    return localStore_->Test_GetReplicatedStore()->CreateSimpleTransaction(txSPtr);
}

ErrorCode TSUnitTestStore::Insert(
    /* [in] */ TransactionSPtr const & txSPtr,
    /* [in] */ std::wstring const & type,
    /* [in] */ std::wstring const & key,
    /* [in] */ void const * value,
    /* [in] */ std::size_t valueSizeInBytes)
{
    return localStore_->Test_GetReplicatedStore()->Insert(
        txSPtr,
        type,
        key,
        value,
        valueSizeInBytes);
}

ErrorCode TSUnitTestStore::Update(
    /* [in] */ TransactionSPtr const & txSPtr,
    /* [in] */ std::wstring const & type,
    /* [in] */ std::wstring const & key,
    /* [in] */ std::int64_t checkOperationNumber,
    /* [in] */ std::wstring const & newKey,
    /* [in][optional] */ void const * newValue,
    /* [in] */ std::size_t valueSizeInBytes)
{
    return localStore_->Test_GetReplicatedStore()->Update(
        txSPtr,
        type,
        key,
        checkOperationNumber,
        newKey,
        newValue,
        valueSizeInBytes);
}

ErrorCode TSUnitTestStore::Delete(
    /* [in] */ TransactionSPtr const & txSPtr,
    /* [in] */ std::wstring const & type,
    /* [in] */ std::wstring const & key,
    /* [in] */ std::int64_t checkOperationNumber)
{
    return localStore_->Test_GetReplicatedStore()->Delete(
        txSPtr,
        type,
        key,
        checkOperationNumber);
}

ErrorCode TSUnitTestStore::SetThrottleCallback(ThrottleCallback const & callback)
{
    return localStore_->Test_GetReplicatedStore()->SetThrottleCallback(callback);
}

ErrorCode TSUnitTestStore::GetCurrentEpoch(/* [out] */ FABRIC_EPOCH & epoch) const
{
    return localStore_->Test_GetReplicatedStore()->GetCurrentEpoch(epoch);
}
    
ErrorCode TSUnitTestStore::UpdateReplicatorSettings(FABRIC_REPLICATOR_SETTINGS const & settings)
{
    return localStore_->Test_GetReplicatedStore()->UpdateReplicatorSettings(settings);
}

ErrorCode TSUnitTestStore::UpdateReplicatorSettings(Reliability::ReplicationComponent::ReplicatorSettingsUPtr const & settings)
{
    return localStore_->Test_GetReplicatedStore()->UpdateReplicatorSettings(settings);
}

AsyncOperationSPtr TSUnitTestStore::BeginOpen(
    ::FABRIC_REPLICA_OPEN_MODE, 
    ComPointer<::IFabricStatefulServicePartition> const &,
    AsyncCallback const & callback, 
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
        ErrorCodeValue::NotImplemented,
        callback,
        parent);
}

ErrorCode TSUnitTestStore::EndOpen(
    AsyncOperationSPtr const & asyncOperation, 
    /* [out] */ ComPointer<::IFabricReplicator> &)
{
    return CompletedAsyncOperation::End(asyncOperation);
}

AsyncOperationSPtr TSUnitTestStore::BeginChangeRole(
    ::FABRIC_REPLICA_ROLE,
    AsyncCallback const & callback, 
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
        ErrorCodeValue::NotImplemented,
        callback,
        parent);
}

ErrorCode TSUnitTestStore::EndChangeRole(
    AsyncOperationSPtr const & asyncOperation, 
    /* [out] */ std::wstring &)
{
    return CompletedAsyncOperation::End(asyncOperation);
}

AsyncOperationSPtr TSUnitTestStore::BeginClose(
    AsyncCallback const & callback, 
    AsyncOperationSPtr const & parent)
{
    return AsyncOperation::CreateAndStart<CloseAsyncOperation>(
        *this,
        callback,
        parent);
}

ErrorCode TSUnitTestStore::EndClose(
    AsyncOperationSPtr const & asyncOperation)
{
    return CloseAsyncOperation::End(asyncOperation);
}

void TSUnitTestStore::Abort()
{
    this->Close();
}

ErrorCode TSUnitTestStore::OnClose()
{
    ManualResetEvent closeEvent(false);
    auto operation = this->BeginClose([&closeEvent](AsyncOperationSPtr const &) { closeEvent.Set(); }, AsyncOperationSPtr());

    closeEvent.WaitOne();

    return this->EndClose(operation);
}
