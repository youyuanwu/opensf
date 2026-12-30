// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ComReplicatorTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Common;
using namespace Data::LoggingReplicator;
using namespace TxnReplicator;
using namespace Data::Utilities;

ComStateProvider::ComStateProvider(Data::Utilities::PartitionedReplicaId const & traceId)
    : KObject()
    , KShared()
    , innerStateProvider_()
    , PartitionedReplicaTraceComponent(traceId)
{
    TREventSource::Events->Ctor(
        TracePartitionId,
        ReplicaId,
        L"ComStateProvider",
        reinterpret_cast<uintptr_t>(this));
}

ComStateProvider::~ComStateProvider()
{ 
    TREventSource::Events->Dtor(
        TracePartitionId,
        ReplicaId,
        L"ComStateProvider",
        reinterpret_cast<uintptr_t>(this));
}

NTSTATUS ComStateProvider::Create(
    KAllocator & allocator,
    Data::Utilities::PartitionedReplicaId const & prId,
    ComStateProvider::SPtr & object)
{
    ComStateProvider * pointer = _new(TRANSACTIONALREPLICATOR_TAG, allocator) ComStateProvider(prId);

    if (pointer == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    object = pointer;
    return STATUS_SUCCESS;
}

void ComStateProvider::Initialize(IStateProvider & innerStateProvider)
{
    innerStateProvider_ = &innerStateProvider;
}

HRESULT ComStateProvider::BeginUpdateEpoch(
    FABRIC_EPOCH const * epoch,
    FABRIC_SEQUENCE_NUMBER previousEpochLastSequenceNumber,
    IFabricAsyncOperationCallback * callback,
    IFabricAsyncOperationContext ** context)
{
    if (!epoch)
    {
        return E_POINTER;
    }

    if (!callback)
    {
        return E_POINTER;
    }

    if (!context)
    {
        return E_POINTER;
    }

    IStateProvider::AsyncUpdateEpochContext::SPtr asyncOperation;

    HRESULT hr = innerStateProvider_->CreateAsyncUpdateEpochContext(asyncOperation);
    if (!SUCCEEDED(hr))
    {
        return hr;
    }

    return Ktl::Com::AsyncCallInAdapter::CreateAndStart(
        GetThisAllocator(),
        std::move(asyncOperation),
        callback,
        context,
        [&](Ktl::Com::AsyncCallInAdapter&,
            IStateProvider::AsyncUpdateEpochContext& operation, 
            KAsyncContextBase::CompletionCallback completionCallback) -> HRESULT
        {
            return operation.StartUpdateEpoch(
                *epoch,
                previousEpochLastSequenceNumber,
                nullptr,
                completionCallback);
        });
}

HRESULT ComStateProvider::EndUpdateEpoch(IFabricAsyncOperationContext * context)
{
    if (!context)
    {
        return E_POINTER;
    }

    IStateProvider::AsyncUpdateEpochContext::SPtr asyncOperation;

    HRESULT hr = Ktl::Com::AsyncCallInAdapter::End(context, asyncOperation);

    return hr;
}

HRESULT ComStateProvider::BeginOnDataLoss(
    IFabricAsyncOperationCallback * callback,
    IFabricAsyncOperationContext ** context)
{
    if (!callback)
    {
        return E_POINTER;
    }

    if (!context)
    {
        return E_POINTER;
    }

    IStateProvider::AsyncOnDataLossContext::SPtr asyncOperation;

    HRESULT hr = innerStateProvider_->CreateAsyncOnDataLossContext(asyncOperation);
    if (!SUCCEEDED(hr))
    {
        return hr;
    }

    return Ktl::Com::AsyncCallInAdapter::CreateAndStart(
        GetThisAllocator(),
        std::move(asyncOperation),
        callback,
        context,
        [&](Ktl::Com::AsyncCallInAdapter&,
            IStateProvider::AsyncOnDataLossContext& operation, 
            KAsyncContextBase::CompletionCallback completionCallback) -> HRESULT
        {
            return operation.StartOnDataLoss(
                nullptr,
                completionCallback);
        });
}

HRESULT ComStateProvider::EndOnDataLoss(
    IFabricAsyncOperationContext * context,
    BOOLEAN * isStateChanged)
{
    if (!context)
    {
        return E_POINTER;
    }

    if (!isStateChanged)
    {
        return E_POINTER;
    }

    IStateProvider::AsyncOnDataLossContext::SPtr asyncOperation;

    HRESULT hr = Ktl::Com::AsyncCallInAdapter::End(context, asyncOperation);

    if (SUCCEEDED(hr))
    {
        hr = asyncOperation->GetResult(*isStateChanged);
    }

    return hr;
}

HRESULT ComStateProvider::GetLastCommittedSequenceNumber(FABRIC_SEQUENCE_NUMBER * sequenceNumber)
{
    if (!sequenceNumber)
    {
        return E_POINTER;
    }

    HRESULT error = innerStateProvider_->GetLastCommittedSequenceNumber(sequenceNumber);
    return error;
}

HRESULT ComStateProvider::GetCopyContext(IFabricOperationDataStream ** copyContextStream)
{
    if (!copyContextStream)
    {
        return E_POINTER;
    }

    ComPointer<IFabricOperationDataStream> comOperationDataStream;
    IOperationDataStream::SPtr copyContext;

    HRESULT hr = innerStateProvider_->GetCopyContext(copyContext);

    if (!SUCCEEDED(hr))
    {
        return hr;
    }

    NTSTATUS status = ComOperationDataStream::Create(
        *PartitionedReplicaIdentifier,
        *copyContext,
        GetThisAllocator(),
        comOperationDataStream);

    if (ktl::status::succeeded(status))
    {
        *copyContextStream = comOperationDataStream.DetachNoRelease();
    }

    return StatusConverter::ToHResult(status);
}

HRESULT ComStateProvider::GetCopyState(
    FABRIC_SEQUENCE_NUMBER uptoSequenceNumber,
    IFabricOperationDataStream * copyContextStream,
    IFabricOperationDataStream ** copyStateStream)
{
    if (!copyStateStream)
    {
        return E_POINTER;
    }

    ComPointer<IFabricOperationDataStream> comCopyState;
    ComPointer<IFabricOperationDataStream> comCopyContext;
    
    if (copyContextStream != nullptr)
    {
        comCopyContext.SetAndAddRef(copyContextStream);
    }

    IOperationDataStream::SPtr copyState;

    ComProxyOperationDataStream::SPtr copyContext;
    NTSTATUS status = ComProxyOperationDataStream::Create(
        *PartitionedReplicaIdentifier,
        comCopyContext,
        GetThisAllocator(),
        copyContext);

    if (!ktl::status::succeeded(status))
    {
        return StatusConverter::ToHResult(status);
    }
    
    HRESULT hr = innerStateProvider_->GetCopyState(
        uptoSequenceNumber,
        *copyContext,
        copyState);

    if (!SUCCEEDED(hr))
    {
        return hr;
    }

    status = ComOperationDataStream::Create(
        *PartitionedReplicaIdentifier,
        *copyState,
        GetThisAllocator(),
        comCopyState);

    if (ktl::status::succeeded(status))
    {
        *copyStateStream = comCopyState.DetachNoRelease();
    }

    return StatusConverter::ToHResult(status);
}
