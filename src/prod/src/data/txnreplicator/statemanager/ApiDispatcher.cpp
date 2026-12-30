// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DispatchTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::Utilities;
using namespace TxnReplicator;
using namespace Data::StateManager;

#define INVALID_ERROR_CODE 0

Common::WStringLiteral const ApiDispatcher::OpenAsync_FunctionName(L"OpenAsync");
Common::WStringLiteral const ApiDispatcher::CloseAsync_FunctionName(L"CloseAsync");
Common::WStringLiteral const ApiDispatcher::RecoverCheckpointAsync_FunctionName(L"RecoverCheckpointAsync");
Common::WStringLiteral const ApiDispatcher::PerformCheckpointAsync_FunctionName(L"PerformCheckpointAsync");
Common::WStringLiteral const ApiDispatcher::CompleteCheckpointAsync_FunctionName(L"CompleteCheckpointAsync");
Common::WStringLiteral const ApiDispatcher::RestoreCheckpointAsync_FunctionName(L"RestoreCheckpointAsync");
Common::WStringLiteral const ApiDispatcher::BeginSettingCurrentState_FunctionName(L"BeginSettingCurrentState");
Common::WStringLiteral const ApiDispatcher::EndSettingCurrentStateAsync_FunctionName(L"EndSettingCurrentStateAsync");
Common::WStringLiteral const ApiDispatcher::PrepareForRemoveAsync_FunctionName(L"PrepareForRemoveAsync");
Common::WStringLiteral const ApiDispatcher::RemoveStateAsync_FunctionName(L"RemoveStateAsync");

ApiDispatcher::SPtr ApiDispatcher::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ IStateProvider2Factory & stateProviderFactory,
    /* [in] */ KAllocator& allocator)
{
    ApiDispatcher* pointer = _new(API_DISPATCHER_TAG, allocator) ApiDispatcher(
        traceId,
        stateProviderFactory);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return ApiDispatcher::SPtr(pointer);
}

ktl::StatusCode ApiDispatcher::CreateStateProvider(
    /* [in] */ KUri const & name,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ KString const & typeString,
    /* [in][optional] */ OperationData const * const initializationParameters,
    /* [out] */ TxnReplicator::IStateProvider2::SPtr & outStateProvider) noexcept
{
    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    IStateProvider2::SPtr stateProviderSPtr = nullptr;
    FactoryArguments factoryArguments(name, stateProviderId, typeString, PartitionId, ReplicaId, initializationParameters);

    status = stateProviderFactorySPtr_->Create(factoryArguments, stateProviderSPtr);

    if (ktl::status::succeeded(status) == false)
    {
        StateManagerEventSource::Events->ISP2_Factory_ApiError(
            TracePartitionId,
            ReplicaId,
            stateProviderId,
            ToStringLiteral(name),
            ToStringLiteral(typeString),
            status);
        
        outStateProvider = nullptr;
        return status;
    }

    outStateProvider = stateProviderSPtr;
    return status;
}

ktl::StatusCode ApiDispatcher::Initialize(
    /* [in] */ Metadata const & metadata,
    /* [in] */ KWeakRef<TxnReplicator::ITransactionalReplicator> & transactionalReplicatorWRef,
    /* [in] */ KStringView const & workFolder,
    /* [in][optional] */ KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_SUCCESS;

    try
    {
        metadata.StateProvider->Initialize(
            transactionalReplicatorWRef, 
            workFolder, 
            children);
    }
    catch (Exception const & exception)
    {
        std::uint32_t numberOfChildren = children == nullptr ? 0 : children->Count();

        StateManagerEventSource::Events->ISP2_Initialize_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            ToStringLiteral(workFolder),
            numberOfChildren,
            exception.GetStatus());
        
        status = exception.GetStatus();
    }

    return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::OpenAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_SUCCESS;

    try
    {
        co_await metadata.StateProvider->OpenAsync(cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            OpenAsync_FunctionName,
            exception.GetStatus());
        
        status = exception.GetStatus();
    }

    co_return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::ChangeRoleAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ FABRIC_REPLICA_ROLE role,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_SUCCESS;

    try
    {
        co_await metadata.StateProvider->ChangeRoleAsync(role, cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_ChangeRoleAsync_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            role,
            exception.GetStatus());

        status = exception.GetStatus();
    }

    co_return status;
}

// Closes a given state
Awaitable<ktl::StatusCode> ApiDispatcher::CloseAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ FailureAction failureAction,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_SUCCESS;
    try
    {
        co_await metadata.StateProvider->CloseAsync(cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            CloseAsync_FunctionName,
            exception.GetStatus());
        status = exception.GetStatus();
    }
    catch (...)
    {
        ASSERT_IFNOT(
            false, 
            "{0}: SPid: {1} threw non-ktl::Exception in CloseAsync.", 
            TraceId, 
            metadata.StateProviderId);
    }

    if (ktl::status::succeeded(status) == false)
    {
        if (failureAction == FailureAction::AbortStateProvider)
        {
            Abort(metadata);
        }
        else
        {
            co_return status;
        }
    }

    co_return STATUS_SUCCESS;
}

void ApiDispatcher::Abort(
    /* [in] */ Metadata const & metadata) noexcept
{
    try
    {
        metadata.StateProvider->Abort();
    }
    catch (Exception const & e)
    {
        ASSERT_IFNOT(
            false, 
            "{0}: ISP2_Abort threw ktl::Exception. SPid: {1}. Error Code: {2}", 
            TraceId, 
            metadata.StateProviderId,
            e.GetStatus());
    }

    return;
}

Awaitable<ktl::StatusCode> ApiDispatcher::RecoverCheckpointAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    try
    {
        co_await metadata.StateProvider->RecoverCheckpointAsync(cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            RecoverCheckpointAsync_FunctionName,
            exception.GetStatus());
        co_return exception.GetStatus();
    }

    co_return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> ApiDispatcher::BeginSettingCurrentStateAsync(
    /* [in] */ Metadata const & metadata) noexcept
{
    try
    {
        co_await metadata.StateProvider->BeginSettingCurrentStateAsync();
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            BeginSettingCurrentState_FunctionName,
            exception.GetStatus());
        co_return exception.GetStatus();
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> ApiDispatcher::SetCurrentStateAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ std::int64_t stateRecordNumber,
    /* [in] */ OperationData const & data,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    try
    {
        co_await metadata.StateProvider->SetCurrentStateAsync(stateRecordNumber, data, cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_SetCurrentStateAsync_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            stateRecordNumber,
            data.BufferCount,
            exception.GetStatus());
        co_return exception.GetStatus();
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> ApiDispatcher::EndSettingCurrentStateAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    try
    {
        co_await metadata.StateProvider->EndSettingCurrentStateAsync(cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            EndSettingCurrentStateAsync_FunctionName,
            exception.GetStatus());
        co_return exception.GetStatus();
    }

    co_return STATUS_SUCCESS;
}

Awaitable<ktl::StatusCode> ApiDispatcher::OpenAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        // Assumption: Below code assumes that if the exception is not a ktl::exception, the process will go down.
        awaitableArray.push_back(OpenAsync(*metadata, cancellationToken));
    }

    // Even if one of the sync paths of OpenAsync failed, we need to ensure that all existing Awaitables are co_awaited.
    // We expect the KThreadPool and scheduler to ensure the optimal number of Awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    if (ktl::status::succeeded(status) == false)
    {
        ASSERT_IFNOT(
            awaitableArray.size() <= metadataArray.size(),
            "{0}: AwaitableArray count {1} <= metadataArray count {2}",
            TraceId,
            awaitableArray.size(),
            metadataArray.size());

        // Clean opened state providers.
        // #11908301: As an additional feature we can close the opened state providers.
        for (std::uint32_t index = 0; index < awaitableArray.size(); index++)
        {
            ktl::StatusCode awaitableStatus = co_await awaitableArray[index];
            if (ktl::status::succeeded(awaitableStatus))
            {
                Abort(*metadataArray[index]);
            }
        }
    }

    co_return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::ChangeRoleAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ FABRIC_REPLICA_ROLE role,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        // Assumption: Below code assumes that if the exception is not a ktl::exception, the process will go down.
        awaitableArray.push_back(ChangeRoleAsync(*metadata, role, cancellationToken));
    }

    // Even if one of the sync paths of OpenAsync failed, we need to ensure that all existing Awaitables are co_awaited.
    // We expect the KThreadPool and scheduler to ensure the optimal number of Awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    co_return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::CloseAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ FailureAction failureAction,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    // Note: Since we only support one action, we could have chosen not to pass in a failure action.
    // I have it there to make it explicit and easily readable.
    ASSERT_IFNOT(
        failureAction == FailureAction::AbortStateProvider,
        "{0}: ApiDispatcher::CloseAsync only supports AbortStateProvider. FailureAction: {1}",
        TraceId,
        static_cast<int>(failureAction));

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        awaitableArray.push_back(CloseAsync(*metadata, failureAction, cancellationToken));
    }

    // Even if one of the sync paths of CloseAsync failed, we need to ensure that all existing awaitables are co_awaited.
    // We expect the KThreadPool and scheduler to ensure the optimal number of awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    ASSERT_IFNOT(
        ktl::status::succeeded(status),
        "{0} ApiDispatcher::CloseAsync failed even though FailureAction is AbortStateProvider. Status: {1}",
        TraceId,
        status);

    co_return status;
}

void ApiDispatcher::Abort(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ std::uint32_t startingIndex,
    /* [in] */ std::uint32_t count) noexcept
{
    KShared$ApiEntry();

    for (std::uint32_t index = startingIndex; index < startingIndex + count; index++)
    {
        Metadata::CSPtr current = metadataArray[index];

        try
        {
            // Rule: Abort cannot throw.
            Abort(*current);
        }
        catch (Exception & e)
        {
            ASSERT_IFNOT(false, 
                "{0}: State Provider {1} threw ktl::Exception from Abort. Error Code: {2}.", 
                TraceId,
                current->StateProviderId,
                e.GetStatus());
        }
        catch (...)
        {
            ASSERT_IFNOT(false, 
                "{0}: State Provider {1} threw non-ktl::Exception from Abort.", 
                TraceId,
                current->StateProviderId);
        }
    }

    return;
}

Awaitable<ktl::StatusCode> ApiDispatcher::EndSettingCurrentStateAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        // Assumption: Below code assumes that if the exception is not a ktl::exception, the process will go down.
        awaitableArray.push_back(EndSettingCurrentStateAsync(*metadata, cancellationToken));
    }

    // We expect the KThreadPool and scheduler to ensure the optimal number of Awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<void>::WhenAll_NoException(awaitableArray);
    co_return status;
}

ktl::StatusCode ApiDispatcher::PrepareCheckpoint(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_SUCCESS;

    for (Metadata::CSPtr current : metadataArray)
    {
        // Rule: Abort cannot throw.
        status = PrepareCheckpoint(*current, checkpointLSN);
        if (ktl::status::succeeded(status) == false)
        {
            return status;
        }
    }

    return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::PerformCheckpointAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        awaitableArray.push_back(PerformCheckpointAsync(*metadata, cancellationToken));
    }

    // We expect the KThreadPool and scheduler to ensure the optimal number of awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    co_return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::CompleteCheckpointAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        awaitableArray.push_back(CompleteCheckpointAsync(*metadata, cancellationToken));
    }

    // We expect the KThreadPool and scheduler to ensure the optimal number of awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    co_return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::RecoverCheckpointAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        awaitableArray.push_back(RecoverCheckpointAsync(*metadata, cancellationToken));
    }

    // We expect the KThreadPool and scheduler to ensure the optimal number of awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    co_return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::RestoreCheckpointAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ std::span<KString::CSPtr const> backupDirectoryArray,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    ASSERT_IFNOT(
        metadataArray.size() == backupDirectoryArray.size(),
        "{0}: Input array counts do not match. Metadata Count: {1} Directory Count: {2}", 
        TraceId, 
        metadataArray.size(),
        backupDirectoryArray.size());

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (std::uint32_t i = 0; i < metadataArray.size(); i++)
    {
        awaitableArray.push_back(RestoreCheckpointAsync(*metadataArray[i], *backupDirectoryArray[i], cancellationToken));
    }

    // We expect the KThreadPool and scheduler to ensure the optimal number of Awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    co_return status;
}

Awaitable<ktl::StatusCode> ApiDispatcher::RemoveStateAsync(
    /* [in] */ std::span<Metadata::CSPtr const> metadataArray,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    ktl::StatusCode status = STATUS_UNSUCCESSFUL;

    std::vector<Awaitable<ktl::StatusCode>> awaitableArray;
    try { awaitableArray.reserve(metadataArray.size()); }
    catch (std::bad_alloc const&) { co_return STATUS_INSUFFICIENT_RESOURCES; }

    for (auto const& metadata : metadataArray)
    {
        awaitableArray.push_back(RemoveStateAsync(*metadata, cancellationToken));
    }

    // We expect the KThreadPool and scheduler to ensure the optimal number of awaitables execute asynchronously.
    status = co_await Utilities::TaskUtilities<ktl::StatusCode>::WhenAll_NoException(awaitableArray);
    co_return status;
}

ktl::Awaitable<ktl::StatusCode> ApiDispatcher::PrepareForRemoveAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ TxnReplicator::Transaction const & transaction,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();
    ktl::StatusCode status = STATUS_SUCCESS;

    try
    {
        co_await metadata.StateProvider->PrepareForRemoveAsync(transaction, cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_PrepareForRemoveAsync_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            transaction.TransactionId,
            exception.GetStatus());
        status = exception.GetStatus();
    }
    catch (...)
    {
        ASSERT_IFNOT(
            false,
            "{0}: SPid: {1} threw non-ktl::Exception in PrepareForRemoveAsync.",
            TraceId,
            metadata.StateProviderId);
    }

    co_return status;
}

ktl::Awaitable<ktl::StatusCode> ApiDispatcher::RemoveStateAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();
    ktl::StatusCode status = STATUS_SUCCESS;

    try
    {
        co_await metadata.StateProvider->RemoveStateAsync(cancellationToken);
    }
    catch (Exception const & exception)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            RemoveStateAsync_FunctionName,
            exception.GetStatus());
        status = exception.GetStatus();
    }
    catch (...)
    {
        ASSERT_IFNOT(
            false,
            "{0}: SPid: {1} threw non-ktl::Exception in {2}.",
            TraceId,
            metadata.StateProviderId,
            RemoveStateAsync_FunctionName);
    }

    co_return status;
}

ktl::StatusCode ApiDispatcher::PrepareCheckpoint(
    /* [in] */ Metadata const & metadata,
    /* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN) noexcept
{
    try
    {
        metadata.StateProvider->PrepareCheckpoint(checkpointLSN);
    }
    catch (Exception const & e)
    {
        StateManagerEventSource::Events->ISP2_PrepareCheckpoint_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            checkpointLSN,
            e.GetStatus());
        return e.GetStatus();
    }

    return STATUS_SUCCESS;;
}

Awaitable<ktl::StatusCode> ApiDispatcher::PerformCheckpointAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    try
    {
        co_await metadata.StateProvider->PerformCheckpointAsync(cancellationToken);
    }
    catch (Exception const & e)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            PerformCheckpointAsync_FunctionName,
            e.GetStatus());
        co_return e.GetStatus();
    }

    co_return STATUS_SUCCESS;;
}

Awaitable<ktl::StatusCode> ApiDispatcher::CompleteCheckpointAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    try
    {
        co_await metadata.StateProvider->CompleteCheckpointAsync(cancellationToken);
    }
    catch (Exception & e)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            CompleteCheckpointAsync_FunctionName,
            e.GetStatus());
        co_return e.GetStatus();
    }

    co_return STATUS_SUCCESS;;
}

Awaitable<ktl::StatusCode> ApiDispatcher::RestoreCheckpointAsync(
    /* [in] */ Metadata const & metadata,
    /* [in] */ KString const & backupDirectory,
    /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept
{
    KShared$ApiEntry();

    try
    {
        co_await metadata.StateProvider->RestoreCheckpointAsync(backupDirectory, cancellationToken);
    }
    catch (Exception const & e)
    {
        StateManagerEventSource::Events->ISP2_ApiError(
            TracePartitionId,
            ReplicaId,
            metadata.StateProviderId,
            RestoreCheckpointAsync_FunctionName,
            e.GetStatus());
        co_return e.GetStatus();
    }

    co_return STATUS_SUCCESS;
}

NOFAIL ApiDispatcher::ApiDispatcher(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ IStateProvider2Factory & stateProviderFactory) noexcept
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(traceId)
    , stateProviderFactorySPtr_(&stateProviderFactory)
{
}

ApiDispatcher::~ApiDispatcher()
{
}
