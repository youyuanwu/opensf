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

ComProxyStateReplicator::ComProxyStateReplicator(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ ComPointer<IFabricStateReplicator> & v1StateReplicator)
    : KObject()
    , KShared()
    , PartitionedReplicaTraceComponent(traceId)
    , comStateReplicator_(v1StateReplicator)
{
    TREventSource::Events->Ctor(
        TracePartitionId,
        ReplicaId,
        L"ComProxyStateReplicator",
        reinterpret_cast<std::uintptr_t>(this));
}

ComProxyStateReplicator::~ComProxyStateReplicator()
{ 
    TREventSource::Events->Dtor(
        TracePartitionId,
        ReplicaId,
        L"ComProxyStateReplicator",
        reinterpret_cast<std::uintptr_t>(this));
}

NTSTATUS ComProxyStateReplicator::Create(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
    /* [in] */ ComPointer<IFabricStateReplicator> & v1StateReplicator,
    /* [in] */ KAllocator & allocator,
    /* [out] */ ComProxyStateReplicator::SPtr & comProxyStateReplicator)
{
    ComProxyStateReplicator * pointer = _new(TRANSACTIONALREPLICATOR_TAG, allocator) ComProxyStateReplicator(traceId, v1StateReplicator);

    if (pointer == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    comProxyStateReplicator = pointer;

    return STATUS_SUCCESS;
}
 
CompletionTask::SPtr ComProxyStateReplicator::ReplicateAsync(
    /* [in] */ OperationData const & replicationData,
    /* [out] */ LONG64 & logicalSequenceNumber)
{
    logicalSequenceNumber = opensf::invalid_sequence_number;
    AsyncReplicateContext::SPtr context = _new(TRANSACTIONALREPLICATOR_TAG, GetThisAllocator()) AsyncReplicateContext();
    
    if (!context)
    {
        return nullptr;
    }

    context->parent_ = this;

    ComPointer<IFabricOperationData> comOperationData;
    NTSTATUS status = ComOperationData::Create(
        replicationData,
        GetThisAllocator(),
        comOperationData);
  
    if (!ktl::status::succeeded(status))
    {
        return nullptr;
    }

    return context->ReplicateAsync(
        comOperationData,
        logicalSequenceNumber);
}

NTSTATUS ComProxyStateReplicator::GetCopyStream(/* [out] */ IOperationStream::SPtr & result)
{
    return GetOperationStream(true, result);
}

NTSTATUS ComProxyStateReplicator::GetReplicationStream(/* [out] */ IOperationStream::SPtr & result)
{
    return GetOperationStream(false, result);
}

std::int64_t ComProxyStateReplicator::GetMaxReplicationMessageSize()
{
    ComPointer <IFabricStateReplicator2> comStateReplicator2;
    HRESULT hr = comStateReplicator_->QueryInterface(IID_IFabricStateReplicator2, comStateReplicator2.VoidInitializationAddress());
    ASSERT_IFNOT(
        SUCCEEDED(hr),
        "ComProxyStateReplicator:: V1 replicator com object must implement IFabricStateReplicator2");

    ComPointer<IFabricReplicatorSettingsResult> settingsResult;
    ReferencePointer<FABRIC_REPLICATOR_SETTINGS_EX1> ex1Settings;

    comStateReplicator2->GetReplicatorSettings(settingsResult.InitializationAddress());
    FABRIC_REPLICATOR_SETTINGS const * outputResult = settingsResult->get_ReplicatorSettings();

    bool ex1FlagsUsed = Reliability::ReplicationComponent::ReplicatorSettings::IsReplicatorEx1FlagsUsed(outputResult->Flags);
    ASSERT_IFNOT(
        ex1FlagsUsed,
        "ComProxyStateReplicator:: V1 replicator com object must include FABRIC_REPLICATOR_SETTINGS_EX1");
    ex1Settings = static_cast<FABRIC_REPLICATOR_SETTINGS_EX1*>(outputResult->Reserved);

    return ex1Settings->MaxReplicationMessageSize;
}

void ComProxyStateReplicator::Test_SetTestHookContext(TestHooks::TestHookContext const & testHookContext)
{
    testHookContext_ = testHookContext;
}
 
NTSTATUS ComProxyStateReplicator::GetOperationStream(
    /* [in] */ bool isCopyStream,
    /* [out] */ Data::LoggingReplicator::IOperationStream::SPtr & result)
{
    ComPointer<IFabricOperationStream> operationStream;
    HRESULT hr = S_OK;
    
    if (isCopyStream)
    {
        hr = comStateReplicator_->GetCopyStream(operationStream.InitializationAddress());
    }
    else
    {
        hr = comStateReplicator_->GetReplicationStream(operationStream.InitializationAddress());
    }

    if (!SUCCEEDED(hr))
    {
        NTSTATUS status = StatusConverter::Convert(hr);
        return status;
    }
    
    ComProxyOperationStream::SPtr comProxyOperationStream;

    NTSTATUS status = ComProxyOperationStream::Create(
        *PartitionedReplicaIdentifier,
        operationStream,
        GetThisAllocator(),
        comProxyOperationStream);
    
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    comProxyOperationStream->Test_SetTestHookContext(testHookContext_);

    result = comProxyOperationStream.RawPtr();
    return status;
}

//
// Callout adapter to invoke replicate API on v1 replicator
//
ComProxyStateReplicator::AsyncReplicateContext::AsyncReplicateContext()
    : resultSequenceNumber_(opensf::invalid_sequence_number)
    , parent_()
    , task_(CompletionTask::Create(GetThisAllocator()))
{
}

ComProxyStateReplicator::AsyncReplicateContext::~AsyncReplicateContext()
{
}

CompletionTask::SPtr ComProxyStateReplicator::AsyncReplicateContext::ReplicateAsync(
    /* [in] */ Common::ComPointer<IFabricOperationData> comOperationData,
    /* [out] */ LONG64 & logicalSequenceNumber)
{
    logicalSequenceNumber = opensf::invalid_sequence_number;
    NTSTATUS status = STATUS_SUCCESS;

    //
    // The following implementation ensures that when the replication operations fails synchronously with
    // an error, this error is returned immediatly, instead of starting the underlying callout adapter.
    //
    // - begin fails: returns error, async context is not started
    // - begin succeeds:
    //    - completed synchronously:
    //       - end fails: returns error, async context is not started
    //       - end succeeds: returns success, async context not started
    //    - not completed synchronously:
    //       - when the Invoke is seen and the OnStart is seen, call end and complete the async context
    //
    ComPointer<IFabricAsyncOperationContext> context;

    HRESULT hr = parent_->comStateReplicator_->BeginReplicate(
        comOperationData.GetRawPointer(),
        this,
        &logicalSequenceNumber,
        context.InitializationAddress());

    if (!SUCCEEDED(hr))
    {
        status = StatusConverter::Convert(hr);
        task_->CompleteAwaiters(status);
    }
    else if (context->CompletedSynchronously())
    {
        hr = parent_->comStateReplicator_->EndReplicate(
            context.GetRawPointer(),
            &resultSequenceNumber_); // Use the reference input variable only on beginreplicate

        status = StatusConverter::Convert(hr);
        task_->CompleteAwaiters(status);
    }
    else
    {
        OnComOperationStarted(
            *context.GetRawPointer(),
            nullptr,
            nullptr);
    }

    return task_;
}
            
HRESULT ComProxyStateReplicator::AsyncReplicateContext::OnEnd(/* [in] */ IFabricAsyncOperationContext & context)
{
    ASSERT_IFNOT(
        context.CompletedSynchronously() == false,
        "Replicate Operation callback must only be invoked when not completed synchronously");

    HRESULT hr = parent_->comStateReplicator_->EndReplicate(
        &context,
        &resultSequenceNumber_);

    NTSTATUS status = StatusConverter::Convert(hr);
    task_->CompleteAwaiters(status);
    return hr;
}

FABRIC_SEQUENCE_NUMBER ComProxyStateReplicator::AsyncReplicateContext::GetResultLsn() const
{
    return resultSequenceNumber_;
}
