// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ComReplicatorTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Common;
using namespace Data::Utilities;
using namespace Data::LoggingReplicator;
using namespace TxnReplicator;

ComProxyOperationStream::ComProxyOperationStream(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ ComPointer<IFabricOperationStream> comOperationStream)
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(traceId)
    , comOperationStream_(comOperationStream)
{
    TREventSource::Events->Ctor(
        TracePartitionId,
        ReplicaId,
        L"ComProxyOperationStream",
        reinterpret_cast<std::uintptr_t>(this));
}

ComProxyOperationStream::~ComProxyOperationStream()
{
    TREventSource::Events->Dtor(
        TracePartitionId,
        ReplicaId,
        L"ComProxyOperationStream",
        reinterpret_cast<std::uintptr_t>(this));
}

NTSTATUS ComProxyOperationStream::Create(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ ComPointer<IFabricOperationStream> comOperationStream,
    /* [in] */ KAllocator & allocator,
    /* [out] */ ComProxyOperationStream::SPtr & comProxyOperationStream)
{
    ComProxyOperationStream * pointer = _new(TRANSACTIONALREPLICATOR_TAG, allocator) ComProxyOperationStream(traceId, comOperationStream);

    if (pointer == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    comProxyOperationStream = pointer;

    return STATUS_SUCCESS;
}

Awaitable<NTSTATUS> ComProxyOperationStream::GetOperationAsync(/* [out] */ IOperation::SPtr & result)
{
    TestHooks::ApiSignalHelper::WaitForSignalIfSet(testHookContext_, StateProviderSecondaryPumpBlock);

    result = nullptr;

    AsyncGetOperationContext::SPtr context = _new(TRANSACTIONALREPLICATOR_TAG, GetThisAllocator()) AsyncGetOperationContext();
    if (!context)
    {
        co_return STATUS_INSUFFICIENT_RESOURCES;
    }

    context->parent_ = this;
    
    ComProxyOperation::SPtr proxyOperation;
    NTSTATUS status = co_await context->GetNextOperationAsync(proxyOperation);

    if (ktl::status::succeeded(status))
    {
        result = proxyOperation.RawPtr();
    }

    co_return status;
}

void ComProxyOperationStream::Test_SetTestHookContext(TestHooks::TestHookContext const & testHookContext)
{
    testHookContext_ = testHookContext;
}

//
// Callout adapter to invoke getnext API on v1 replicator
//
ComProxyOperationStream::AsyncGetOperationContext::AsyncGetOperationContext()
    : parent_()
    , result_()
    , tcs_()
{
}

ComProxyOperationStream::AsyncGetOperationContext::~AsyncGetOperationContext()
{
}

Awaitable<NTSTATUS> ComProxyOperationStream::AsyncGetOperationContext::GetNextOperationAsync(/* [out] */ ComProxyOperation::SPtr & operation)
{
    operation = nullptr;
    NTSTATUS status = AwaitableCompletionSource<NTSTATUS>::Create(GetThisAllocator(), TRANSACTIONALREPLICATOR_TAG, tcs_);
    
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    ComPointer<IFabricAsyncOperationContext> context;

    HRESULT hr = parent_->comOperationStream_->BeginGetOperation(
        this,
        context.InitializationAddress());

    if (!SUCCEEDED(hr))
    {
        status = StatusConverter::Convert(hr);
        co_return status;
    }

    OnComOperationStarted(
        *context.GetRawPointer(),
        nullptr,
        nullptr);

    status = co_await tcs_->GetAwaitable();

    if (ktl::status::succeeded(status))
    {
        operation = GetResult();
    }

    co_return status;
}
            
HRESULT ComProxyOperationStream::AsyncGetOperationContext::OnEnd(/* [in] */ IFabricAsyncOperationContext & context)
{
    ComPointer<IFabricOperation> comOperation;

    HRESULT hr = parent_->comOperationStream_->EndGetOperation(
        &context,
        comOperation.InitializationAddress());

    if (SUCCEEDED(hr))
    {
        if (comOperation.GetRawPointer() == nullptr)
        {
            result_ = nullptr;
        }
        else
        {
            NTSTATUS status = ComProxyOperation::Create(
                comOperation,
                GetThisAllocator(),
                result_);

            if (!ktl::status::succeeded(status))
            {
                hr = StatusConverter::ToHResult(status);
            }
        }
    }

    NTSTATUS status = StatusConverter::Convert(hr);
    tcs_->SetResult(status);
    return hr;
}

ComProxyOperation::SPtr ComProxyOperationStream::AsyncGetOperationContext::GetResult()
{
    return result_;
}
