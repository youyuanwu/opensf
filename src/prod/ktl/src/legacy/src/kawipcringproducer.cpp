/*++

Module Name:

    KAWIpcRingProducer.cpp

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

KAWIpcRingProducer::KAWIpcRingProducer()
{
}

KAWIpcRingProducer::~KAWIpcRingProducer()
{
}

ktl::StatusCode KAWIpcRingProducer::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocatorTag,
    /* [out] */ KAWIpcRingProducer::SPtr& Context
    )
{
    KAWIpcRingProducer::SPtr context;
    
    context = _new(AllocatorTag, Allocator) KAWIpcRingProducer();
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


ktl::Awaitable<ktl::StatusCode> KAWIpcRingProducer::OpenAsync(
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

void KAWIpcRingProducer::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcRingProducer::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcRingProducer::SPtr thisPtr = this;

    _IsCancelled = false;
    
    status = KAWIpcEventKicker::Create(GetThisAllocator(),
                                       GetThisAllocationTag(),
                                       _EventHandleFd,
                                       _EventKicker);

    if (ktl::status::succeeded(status))
    {
        status = KTimer::Create(_ThrottleTimer, GetThisAllocator(), GetThisAllocationTag());
    }

    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcRingProducer::OpenTask", status,
                        (std::uint64_t)this,
                        (std::uint64_t)_Ring.RawPtr(),
                        (std::uint64_t)_EventKicker.RawPtr(),
                        (std::uint64_t)_EventHandleFd.Get());

    CompleteOpen(status);   
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcRingProducer::CloseAsync()
{
    ktl::StatusCode status;
    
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

void KAWIpcRingProducer::OnDeferredClosing()
{
    _IsCancelled = true;
}

void KAWIpcRingProducer::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcRingProducer::CloseTask()
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcRingProducer::SPtr thisPtr = this;
    
    KDbgCheckpointWDataInformational(0,
                        "KAWIpcRingProducer::CloseTask", ktl::status::success,
                        (std::uint64_t)this,
                        (std::uint64_t)_Ring.RawPtr(),
                        (std::uint64_t)_EventKicker.RawPtr(),
                        (std::uint64_t)_EventHandleFd.Get());
    
    CompleteClose(ktl::status::success);
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcRingProducer::ProduceAsync(
    /* [in] */ KAWIpcMessage* Message
)
{
    KCoService$ApiEntry(true);

    KAWIpcRingProducer::SPtr thisPtr = this;
    
    static const std::uint32_t startThrottleDelayInMs = 1;
    static const std::uint32_t maxThrottleDelayInMs = 256;
    std::uint32_t throttleDelayInMs = startThrottleDelayInMs;
    ktl::StatusCode status = ktl::status::success;
    ktl::StatusCode statusDontCare;
    bool wasEmpty;

    do
    {
        status = _Ring->Enqueue(Message, wasEmpty);
        if (status == ktl::status::array_bounds_exceeded) {
            //
            // Ring is full so we need to first check if the producer is shutting down and
            // then wait for space to free up. We
            // do not have a notification for this; Consider adding
            // one. For now, just wait a ms and try again. Note that
            // this is a natural throttle point
            //
            if (_IsCancelled)
            {
                status = ktl::status::cancelled;
                break;
            }

            _ThrottleTimer->Reuse();
            statusDontCare = co_await _ThrottleTimer->StartTimerAsync(throttleDelayInMs, nullptr, nullptr);
            if (throttleDelayInMs > maxThrottleDelayInMs)
            {
                throttleDelayInMs = maxThrottleDelayInMs;
            }
        } else if (! ktl::status::succeeded(status)) {
            //
            // Most likely the ring is shutdown by the consumer and so
            // we fail back
            //
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)_EventHandleFd.Get());
            break;
        }
    } while (! ktl::status::succeeded(status));

    //
    // See if we need to awaken the consumer
    //
    if ((ktl::status::succeeded(status) && (wasEmpty)))
    {
        KDbgCheckpointWDataInformational(0,
                            "Kick", ktl::status::success,
                            (std::uint64_t)this,
                            (std::uint64_t)_Ring.RawPtr(),
                            (std::uint64_t)_EventKicker.RawPtr(),
                            (std::uint64_t)_EventHandleFd.Get());
        status = _EventKicker->Kick();
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)this, (std::uint64_t)_EventHandleFd.Get());
            //
            // TODO: Not sure what to do here
            //
        }
    }

    co_return status;
}
        
