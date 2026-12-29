// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ProviderTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::Interop;
using namespace std;
using namespace ktl;
using namespace Data::Utilities;
using namespace TxnReplicator;
using namespace Data::StateManager;
using namespace Data::TStore;

Common::StringLiteral const TraceComponent = "CompatRDStateProvider";
const wstring CompatRDStateProvider::RelativePathForDataStore(L"dataStore");

ktl::StatusCode CompatRDStateProvider::Create(
    FactoryArguments const & factoryArguments,
    KAllocator & allocator,
    CompatRDStateProvider::SPtr& dummyStateProvider)
{
    CompatRDStateProvider *pointer = _new(RELIABLECOLLECTIONRUNTIME_TAG, allocator) CompatRDStateProvider(factoryArguments);
    if (pointer == nullptr)
        return STATUS_INSUFFICIENT_RESOURCES;

    dummyStateProvider = pointer;
    return STATUS_SUCCESS;
}

KUriView const CompatRDStateProvider::GetName() const
{
    return *name_;
}

KArray<TxnReplicator::StateProviderInfo> CompatRDStateProvider::GetChildren(
    KUriView const & rootName)
{
    ASSERT_IFNOT(
        rootName.Compare(*name_) == true,
        "{0}:{1}:{2} GetChildren: rootName and state provider name should be same, RootName: {3}, StateProviderName: {4}.",
        TracePartitionId,
        ReplicaId,
        StateProviderId,
        ToStringLiteral(rootName),
        ToStringLiteral(*name_));

    KArray<TxnReplicator::StateProviderInfo> children = KArray<TxnReplicator::StateProviderInfo>(GetThisAllocator());
    TraceAndThrowOnFailure(children.Status(), L"GetChildren: Create children array failed.");

    KUri::SPtr relativePathForDataStoreUri;
    KUri::SPtr dataStoreName;
    KUriView name(*name_);

    ktl::StatusCode status = KUri::Create(RelativePathForDataStore.c_str(), GetThisAllocator(), relativePathForDataStoreUri);
    TraceAndThrowOnFailure(status, L"GetChildren: Create data store relative name failed.");

    status = KUri::Create(name, *relativePathForDataStoreUri, GetThisAllocator(), dataStoreName);
    TraceAndThrowOnFailure(status, L"GetChildren: Create data store name failed.");

    TxnReplicator::StateProviderInfo dataStoreStateProviderInfo(
        *typename_,
        const_cast<KUri const &>(*dataStoreName),
        initializationParameters_.RawPtr());

    status = children.Append(dataStoreStateProviderInfo);
    TraceAndThrowOnFailure(status, L"GetChildren: Append children array failed.");

    RCREventSource::Events->CompatRDStateProviderGetChildren(
        TracePartitionId,
        ReplicaId,
        StateProviderId,
        ToStringLiteral(name.Get(KUriView::eRaw)),
        ToStringLiteral(dataStoreName->Get(KUriView::eRaw)));

    return children;
}

void CompatRDStateProvider::Initialize(
    KWeakRef<ITransactionalReplicator> & transactionalReplicatorWRef,
    KStringView const& workFolder,
    KSharedArray<IStateProvider2::SPtr> const * const children)
{
    static_cast<void>(workFolder);
    static_cast<void>(transactionalReplicatorWRef.IsAlive());
    KUriView name(*name_);
    KUri::SPtr dataStoreName;
    KUri::SPtr relativePathForDataStoreUri;

    if (children == nullptr)
        TraceAndThrowOnFailure(STATUS_INVALID_PARAMETER, L"Initialize: Children array is null");

    if (children->Count() != 1)
        TraceAndThrowOnFailure(STATUS_INVALID_PARAMETER, L"Initialize: Children array count is not 1");

    ktl::StatusCode status = KUri::Create(RelativePathForDataStore.c_str(), GetThisAllocator(), relativePathForDataStoreUri);
    TraceAndThrowOnFailure(status, L"GetChildren: Create data store relative name failed.");

    status = KUri::Create(name, *relativePathForDataStoreUri, GetThisAllocator(), dataStoreName);
    TraceAndThrowOnFailure(status, L"Initialize: Create data store name failed.");

    IStateProvider2::SPtr childStateProvider = (*children)[0];
    KUriView childStateProviderName = childStateProvider->GetName();
    if (!childStateProviderName.Compare(*dataStoreName))
        TraceAndThrowOnFailure(STATUS_INVALID_PARAMETER, L"Initialize: child state provider name does not match");

    dataStore_ = dynamic_cast<IStore<KString::SPtr, KBuffer::SPtr>*>(childStateProvider.RawPtr());
    if (dataStore_ == nullptr)
        TraceAndThrowOnFailure(STATUS_INVALID_PARAMETER, L"Initialize: dynamic_cast to IStore failed.");

    RCREventSource::Events->CompatRDStateProviderInitialize(
        TracePartitionId,
        ReplicaId,
        stateProviderId_,
        ToStringLiteral(name_->Get(KUriView::eRaw)));
}

Awaitable<void> CompatRDStateProvider::OpenAsync(CancellationToken const& cancellationToken)
{
    static_cast<void>(cancellationToken);

    co_return;
}

Awaitable<void> CompatRDStateProvider::ChangeRoleAsync(
    FABRIC_REPLICA_ROLE newRole,
    CancellationToken const& cancellationToken)
{
    static_cast<void>(newRole);
    static_cast<void>(cancellationToken);
    co_return;
}

Awaitable<void> CompatRDStateProvider::CloseAsync(CancellationToken const& cancellationToken)
{
    static_cast<void>(cancellationToken);

    co_return;
}

void CompatRDStateProvider::Abort() noexcept
{
}

void CompatRDStateProvider::PrepareCheckpoint(FABRIC_SEQUENCE_NUMBER checkpointLSN)
{
    static_cast<void>(checkpointLSN);
}

Awaitable<void> CompatRDStateProvider::PerformCheckpointAsync(CancellationToken const& cancellationToken)
{
    static_cast<void>(cancellationToken);

    co_return;
}

Awaitable<void> CompatRDStateProvider::CompleteCheckpointAsync(CancellationToken const& cancellationToken)
{
    static_cast<void>(cancellationToken);

    co_return;
}


void CompatRDStateProvider::TraceAndThrowOnFailure(
    ktl::StatusCode status,
    wstring const & traceInfo) const
{
    if (!ktl::status::succeeded(status))
    {
        RCREventSource::Events->CompatRDStateProviderError(
            TracePartitionId,
            ReplicaId,
            StateProviderId,
            traceInfo,
            status);
        throw ktl::Exception(status);
    }
}


Awaitable<void> CompatRDStateProvider::RecoverCheckpointAsync(CancellationToken const & cancellationToken)
{
    static_cast<void>(cancellationToken);

    co_return;
}

Awaitable<void> CompatRDStateProvider::BackupCheckpointAsync(
    KString const & backupDirectory,
    CancellationToken const & cancellationToken)
{
    static_cast<void>(backupDirectory);
    static_cast<void>(cancellationToken);

    co_return;
}

Awaitable<void> CompatRDStateProvider::RestoreCheckpointAsync(
    KString const & backupDirectory,
    CancellationToken const & cancellationToken)
{
    static_cast<void>(backupDirectory);
    static_cast<void>(cancellationToken);

    co_return;
}

Awaitable<void> CompatRDStateProvider::RemoveStateAsync(
    CancellationToken const& cancellationToken)
{
    static_cast<void>(cancellationToken);

    co_return;
}

OperationDataStream::SPtr CompatRDStateProvider::GetCurrentState()
{
    return nullptr;
}

ktl::Awaitable<void> CompatRDStateProvider::BeginSettingCurrentStateAsync()
{
    co_return;
}

ktl::Awaitable<void> CompatRDStateProvider::EndSettingCurrentStateAsync(
    ktl::CancellationToken const& cancellationToken)
{
    co_return;
}

Awaitable<void> CompatRDStateProvider::SetCurrentStateAsync(
    std::int64_t stateRecordNumber,
    OperationData const & copyOperationData,
    CancellationToken const & cancellationToken)
{
    static_cast<void>(stateRecordNumber);
    static_cast<void>(copyOperationData);
    static_cast<void>(cancellationToken);

    co_return;
}

Awaitable<void> CompatRDStateProvider::PrepareForRemoveAsync(
    TransactionBase const& transactionBase,
    CancellationToken const& cancellationToken)
{
    static_cast<void>(transactionBase);
    static_cast<void>(cancellationToken);

    co_return;
}

Awaitable<OperationContext::CSPtr> CompatRDStateProvider::ApplyAsync(
    std::int64_t logicalSequenceNumber,
    TransactionBase const & transactionBase,
    ApplyContext::Enum applyContext,
    OperationData const * const metadataPtr,
    OperationData const * const dataPtr)
{
    static_cast<void>(logicalSequenceNumber);
    static_cast<void>(transactionBase);
    static_cast<void>(applyContext);
    static_cast<void>(metadataPtr);
    static_cast<void>(dataPtr);
    // TODO ASSERT
    co_return nullptr;
}

void CompatRDStateProvider::Unlock(OperationContext const & operationContext)
{
    static_cast<void>(operationContext);
    // TODO ASSERT
}

#pragma region IStateProviderInfo
KString* CompatRDStateProvider::GetLangTypeInfo(KStringView const & lang) const
{
    static_cast<void>(lang);
    return const_cast<KString*>(typename_.RawPtr());
}

ktl::StatusCode CompatRDStateProvider::SetLangTypeInfo(KStringView const & lang, KStringView const & typeInfo)
{
    static_cast<void>(lang);
    static_cast<void>(typeInfo);
    return STATUS_SUCCESS;
}

Data::StateProviderKind CompatRDStateProvider::GetKind() const
{
    return Data::StateProviderKind::ReliableDictionary_Compat;
}
#pragma endregion IStateProviderInfo

CompatRDStateProvider::CompatRDStateProvider(
    FactoryArguments const & factoryArguments)
     : KObject()
    , KShared()
    , name_(factoryArguments.Name)
    , dataStore_()
    , typename_(factoryArguments.TypeName)
    , stateProviderId_(factoryArguments.StateProviderId)
    , initializationParameters_(factoryArguments.InitializationParameters)
    , partitionId_(factoryArguments.PartitionId)
    , replicaId_(factoryArguments.ReplicaId)
    , PartitionedReplicaTraceComponent(*PartitionedReplicaId::Create(factoryArguments.PartitionId, factoryArguments.ReplicaId, GetThisAllocator()))
{
    RCREventSource::Events->CompatRDStateProviderCtor(
        TracePartitionId,
        ReplicaId,
        stateProviderId_,
        ToStringLiteral(name_->Get(KUriView::eRaw)));
}

CompatRDStateProvider::~CompatRDStateProvider()
{
}
