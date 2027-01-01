/*++

Module Name:

    KAWIpcRingConsumer.cpp

Abstract:

    This file contains the implementation for the KAWIpc mechanism.
    This is a cross process IPC mechanism.

Author:

    Alan Warwick 05/2/2017

Environment:

    User mode

Notes:

Revision History:

--*/

#include <ktl.h>
#include <ktrace.h>
#include <kawipc.h>

import std;

KAWIpcRingConsumer::KAWIpcRingConsumer()
{
}

KAWIpcRingConsumer::~KAWIpcRingConsumer()
{
}

ktl::StatusCode KAWIpcRingConsumer::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocatorTag,
    /* [out] */ KAWIpcRingConsumer::SPtr& Context
    )
{
    KAWIpcRingConsumer::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcRingConsumer();
    if (! context)
    {
        KTraceOutOfMemory(0, ktl::status::insufficient_resources, nullptr, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    if (! ktl::status::succeeded(context->Status()))
    {
        return(context->Status());
    }

    Context = std::move(context);
    return(ktl::status::success);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcRingConsumer::OpenAsync(
    /* [in] */ KAWIpcRing& Ring,
    /* [in] */ EVENTHANDLEFD EventHandleFd,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    ktl::StatusCode status;
    
    OpenAwaiter::SPtr awaiter;
    status = OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        ParentAsync,
        GlobalContextOverride);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "OpenAwaiter::Create", status);
        co_return status;
    }

    _Ring = &Ring;
    _EventHandleFd = EventHandleFd;

    co_return co_await *awaiter;
}

void KAWIpcRingConsumer::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcRingConsumer::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcRingConsumer::SPtr thisPtr = this;

    status = KAWIpcEventWaiter::Create(GetThisAllocator(),
                                       GetThisAllocationTag(),
                                       _EventWaiter);
    
    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcRingConsumer::OpenTask", status,
                        (std::uint64_t)this,
                        (std::uint64_t)_Ring.RawPtr(),
                        (std::uint64_t)_EventWaiter.RawPtr(),
                        (std::uint64_t)_EventHandleFd.Get());

    CompleteOpen(status);   
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcRingConsumer::CloseAsync()
{
    ktl::StatusCode status;

    //
    // Ring must be locked for close and drained before closing
    //
    KInvariant(_Ring->IsLockedForClose());
    KInvariant(_Ring->IsEmpty());
    
    CloseAwaiter::SPtr awaiter;
    status = CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        nullptr,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(PtrToActivityId(this), "CloseAwaiter::Create", status);
        co_return status;
    }
    
    co_return co_await *awaiter;
}

void KAWIpcRingConsumer::OnDeferredClosing()
{
    _EventWaiter->Cancel();
}

void KAWIpcRingConsumer::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcRingConsumer::CloseTask()
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcRingConsumer::SPtr thisPtr = this;
    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcRingConsumer::CloseTask", ktl::status::success,
                        (std::uint64_t)this,
                        (std::uint64_t)_Ring.RawPtr(),
                        (std::uint64_t)_EventWaiter.RawPtr(),
                        (std::uint64_t)_EventHandleFd.Get());
    
    CompleteClose(ktl::status::success);
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcRingConsumer::ConsumeAsync(
    /* [out] */ KAWIpcMessage*& Message
    )
{
    KCoService$ApiEntry(true);
    KAWIpcRingConsumer::SPtr thisPtr = this;
    
    ktl::StatusCode status = ktl::status::success;
        
    Message = nullptr;
    do
    {
        status = _Ring->Dequeue(Message);
        if (status == ktl::status::not_found)
        {
            KDbgCheckpointWDataInformational(0,
                                "RingConsumerWait", ktl::status::success,
                                (std::uint64_t)this,
                                (std::uint64_t)_Ring.RawPtr(),
                                (std::uint64_t)0,
                                (std::uint64_t)_EventHandleFd.Get());
            if (! IsLockedForClose())
            {
                status = co_await _EventWaiter->WaitAsync(_EventHandleFd, nullptr);
                if (! ktl::status::succeeded(status))
                {
                    KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)_EventHandleFd.Get());
                    break;
                }
            } else {
                //
                // If the consumer ring is shutting down then go ahead
                // and return without waiting
                //
                status = K_STATUS_API_CLOSED;
                KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)_EventHandleFd.Get());
                break;
            }
        } else if (! ktl::status::succeeded(status)) {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)_EventHandleFd.Get());
            co_return status;
        }
    } while (Message == nullptr);
    
    co_return status;
}
