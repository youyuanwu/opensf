//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "RuntimeTypes.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Data::TStore;
using namespace TxnReplicator;
using namespace Data::Interop;
using namespace Data::Utilities;
using namespace Data::Collections;

using Data::Utilities::IAsyncEnumerator;

ktl::Task ConcurrentQueueEnqueueAsyncInternal(
    IReliableConcurrentQueue<KBuffer::SPtr>* rcq, 
    Transaction* txn, 
    size_t objectHandle, 
    void* bytes, 
    std::uint32_t bytesLength,
    std::int64_t timeout,
    ktl::CancellationTokenSource** cts,
    fnNotifyAsyncCompletion callback,
    void* ctx, 
    NTSTATUS& status,
    BOOL& synchronousComplete)
{
    ULONG kBufferLength;
    KString::SPtr kstringkey;
    KBuffer::SPtr bufferSptr;
    ktl::CancellationToken cancellationToken = ktl::CancellationToken::None;
    ktl::CancellationTokenSource::SPtr cancellationTokenSource;

    status = STATUS_SUCCESS;
    synchronousComplete = false;
    kBufferLength = bytesLength;

#ifdef FEATURE_CACHE_OBJHANDLE
    kBufferLength += sizeof(size_t);
#endif

    status = KBuffer::Create(kBufferLength, bufferSptr, txn->GetThisAllocator());
    CO_RETURN_VOID_ON_FAILURE(status);

    auto buffer = bufferSptr->GetBuffer();
#ifdef FEATURE_CACHE_OBJHANDLE
    *(size_t*)buffer = objectHandle;
    buffer = (std::byte*)buffer + sizeof(size_t);
#endif
    memcpy(buffer, bytes, bytesLength);

    if (cts != nullptr)
    {
        status = ktl::CancellationTokenSource::Create(txn->GetThisAllocator(), RELIABLECOLLECTIONRUNTIME_TAG, cancellationTokenSource);
        CO_RETURN_VOID_ON_FAILURE(status);
        cancellationToken = cancellationTokenSource->Token;
    }

    auto awaitable = rcq->EnqueueAsync(*txn, bufferSptr, Common::TimeSpan::FromTicks(timeout), cancellationToken);

    if (IsComplete(awaitable))
    {
        synchronousComplete = true;
        EXCEPTION_TO_STATUS(co_await awaitable, status);
        co_return;
    }

    if (cts != nullptr)
        *cts = cancellationTokenSource.Detach();
    NTSTATUS ntstatus = STATUS_SUCCESS;

    EXCEPTION_TO_STATUS(co_await awaitable, ntstatus);

    callback(ctx, StatusConverter::ToHResult(ntstatus));
}

extern "C" HRESULT ConcurrentQueue_EnqueueAsync(
    /* [in] */ StateProviderHandle stateProviderHandle,
    /* [in] */ TransactionHandle txn,
    /* [in] */ size_t objectHandle,
    /* [in] */ void* bytes,
    /* [in] */ std::uint32_t bytesLength,
    /* [in] */ std::int64_t timeout,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [in] */ fnNotifyAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    NTSTATUS status;

    auto stateProvider = reinterpret_cast<IStateProvider2*>(stateProviderHandle);
    auto rcq = dynamic_cast<IReliableConcurrentQueue<KBuffer::SPtr>*>(stateProvider);

    if (rcq == nullptr)
        return Common::HResultValues::InvalidArgument;

    ConcurrentQueueEnqueueAsyncInternal(
        rcq,
        (Transaction*)txn,
        objectHandle, bytes, bytesLength, timeout,
        (ktl::CancellationTokenSource**)cts, 
        callback, ctx, status, *synchronousComplete);

    return StatusConverter::ToHResult(status);
}

ktl::Task ConcurrentQueueTryDequeueAsyncInternal(
    IReliableConcurrentQueue<KBuffer::SPtr>* rcq,
    Transaction* txn,
    std::int64_t timeout,
    size_t* objectHandle,
    Buffer* value,
    ktl::CancellationTokenSource** cts,
    BOOL* succeeded,
    fnNotifyTryDequeueAsyncCompletion callback,
    void* ctx,
    NTSTATUS& status,
    BOOL& synchronousComplete)
{
    ktl::CancellationToken cancellationToken = ktl::CancellationToken::None;
    ktl::CancellationTokenSource::SPtr cancellationTokenSource = nullptr;

    status = STATUS_SUCCESS;
    synchronousComplete = false;

    if (cts != nullptr)
    {
        status = ktl::CancellationTokenSource::Create(txn->GetThisAllocator(), RELIABLECOLLECTIONRUNTIME_TAG, cancellationTokenSource);
        CO_RETURN_VOID_ON_FAILURE(status);
        cancellationToken = cancellationTokenSource->Token;
    }

    KBuffer::SPtr bufferSPtr;
    auto awaitable = rcq->TryDequeueAsync(*txn, bufferSPtr, Common::TimeSpan::FromTicks(timeout), cancellationToken);
    if (IsComplete(awaitable))
    {
        synchronousComplete = true;
        EXCEPTION_TO_STATUS(*succeeded = co_await awaitable, status);
        CO_RETURN_VOID_ON_FAILURE(status);

        if (*succeeded)
        {
            char* buffer = (char*)bufferSPtr->GetBuffer();
            std::uint32_t bufferLength = bufferSPtr->QuerySize();
#ifdef FEATURE_CACHE_OBJHANDLE
            *objectHandle = *(size_t*)buffer;
            buffer += sizeof(size_t);
            bufferLength -= sizeof(size_t);
#else 
            *objectHandle = 0;
#endif
            value->Bytes = buffer;
            value->Length = bufferLength;
            value->Handle = bufferSPtr.Detach();
        }

        co_return;
    }

    if (cts != nullptr)
        *cts = cancellationTokenSource.Detach();

    BOOL result = false;
    NTSTATUS ntstatus = STATUS_SUCCESS;

    EXCEPTION_TO_STATUS(result = co_await awaitable, ntstatus);
    if (result)
    {
        size_t objHandle = 0;
        std::byte* buffer = (std::byte*)bufferSPtr->GetBuffer();
        ULONG bufferLength = bufferSPtr->QuerySize();
#ifdef FEATURE_CACHE_OBJHANDLE
        objHandle = *(size_t*)buffer;
        buffer += sizeof(size_t);
        bufferLength -= sizeof(size_t);
#endif
        callback(ctx, StatusConverter::ToHResult(ntstatus), result, objHandle, buffer, bufferLength);
    }
    else
    {
        callback(ctx, StatusConverter::ToHResult(ntstatus), result, 0, nullptr, 0);
    }
}

extern "C" HRESULT ConcurrentQueue_TryDequeueAsync(
    /* [in] */ StateProviderHandle stateProviderHandle,
    /* [in] */ TransactionHandle txn,
    /* [in] */ std::int64_t timeout,
    /* [out] */ size_t* objectHandle,
    /* [out] */ Buffer* value,
    /* [out] */ CancellationTokenSourceHandle* cts,
    /* [out] */ BOOL* succeeded,
    /* [in] */ fnNotifyTryDequeueAsyncCompletion callback,
    /* [in] */ void* ctx,
    /* [out] */ BOOL* synchronousComplete)
{
    NTSTATUS status;

    auto stateProvider = reinterpret_cast<IStateProvider2*>(stateProviderHandle);
    auto rcq = dynamic_cast<IReliableConcurrentQueue<KBuffer::SPtr>*>(stateProvider);
    if (rcq == nullptr)
        return Common::HResultValues::InvalidArgument;

    ConcurrentQueueTryDequeueAsyncInternal(
        rcq,
        (Transaction*)txn, 
        timeout,
        objectHandle,
        value,
        (ktl::CancellationTokenSource**)cts, 
        succeeded,
        callback,
        ctx, 
        status,
        *synchronousComplete);

    return StatusConverter::ToHResult(status);
}

extern "C" HRESULT ConcurrentQueue_GetCount(
    /* [in] */ StateProviderHandle stateProviderHandle,
    /* [out] */ std::int64_t* count)
{
    NTSTATUS status = STATUS_SUCCESS;

    auto stateProvider = reinterpret_cast<IStateProvider2*>(stateProviderHandle);
    auto rcq = dynamic_cast<IReliableConcurrentQueue<KBuffer::SPtr>*>(stateProvider);
    if (rcq == nullptr)
        return Common::HResultValues::InvalidArgument;

    EXCEPTION_TO_STATUS(*count = rcq->GetQueueCount(), status);

    return StatusConverter::ToHResult(status);
}
