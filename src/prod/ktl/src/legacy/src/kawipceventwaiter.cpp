/*++

Module Name:

    KAWIpc.cpp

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
#include <KtlFileStatus.h>
#include "Common/Global.h"

import std;
import opensf.os.ipc_event;

namespace
{
    ktl::StatusCode EventStatus(std::error_code error)
    {
        if (error == std::errc::operation_canceled) { return ktl::status::cancelled; }
        return ktl::file::to_status(error);
    }
}

ktl::StatusCode KAWIpcEventWaiter::CreateEventWaiter(
    /* [in][optional] */ wchar_t* Name,
    /* [out] */ EVENTHANDLEFD& EventHandleFd
    )
{
    auto event = opensf::os::ipc_event::create(Name);
    EventHandleFd = event.value_or(opensf::os::ipc_event::invalid_handle);
    return event ? ktl::status::success : EventStatus(event.error());
}

ktl::StatusCode KAWIpcEventWaiter::CleanupEventWaiter(
    /* [in] */ EVENTHANDLEFD EventHandleFd
    )
{
    return EventStatus(opensf::os::ipc_event::close(EventHandleFd.Get()));
}


KAWIpcEventWaiter::KAWIpcEventWaiter()
{
    OnReuse();
}

KAWIpcEventWaiter::~KAWIpcEventWaiter()
{
}

ktl::StatusCode KAWIpcEventWaiter::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ KAWIpcEventWaiter::SPtr& Context
)
{
    KAWIpcEventWaiter::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcEventWaiter();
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

ktl::Awaitable<ktl::StatusCode> KAWIpcEventWaiter::WaitAsync(
    /* [in] */ EVENTHANDLEFD EventHandleFd,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext

    )
{   
    ktl::StatusCode status = ktl::status::success;

    Reuse();
    
    _EventHandleFd = EventHandleFd;

    StartAwaiter::SPtr awaiter;

    status = StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        ParentAsyncContext,
        nullptr);               // GlobalContext
    
    if (! ktl::status::succeeded(status))
    {
        co_return status ;
    }

    status = co_await *awaiter;
    co_return status;   
}

void KAWIpcEventWaiter::OnStart()
{
    try
    {
        static auto service = Common::make_global<opensf::os::ipc_event::service>();
        _Stop = std::stop_source{};
        // KAsyncContextBase retains the waiter until the one terminal completion.
        auto error = service->async_wait(_EventHandleFd.Get(),
            [this](std::error_code result) { Complete(EventStatus(result)); }, _Stop.get_token());
        if (error) { Complete(EventStatus(error)); }
    }
    catch (std::bad_alloc const &) { Complete(ktl::status::insufficient_resources); }
    catch (std::system_error const & error) { Complete(EventStatus(error.code())); }
}

void KAWIpcEventWaiter::OnReuse(
    )
{
    _EventHandleFd = opensf::os::ipc_event::invalid_handle;
    _Stop = std::stop_source{std::nostopstate};
}

void KAWIpcEventWaiter::OnCancel(
    )
{
    _Stop.request_stop();
}


void KAWIpcEventWaiter::StartWait(
    /* [in] */ EVENTHANDLEFD EventHandleFd,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CompletionCallback CallbackPtr
)
{
    _EventHandleFd = EventHandleFd;
    Start(ParentAsyncContext, CallbackPtr);
}

        
KAWIpcEventKicker::KAWIpcEventKicker(
    )
{
    // Should not be used
    KInvariant(false);
}

KAWIpcEventKicker::KAWIpcEventKicker(
    /* [in] */ EVENTHANDLEFD EventHandleFd
    )
{
    _EventHandleFd = EventHandleFd;
}

KAWIpcEventKicker::~KAWIpcEventKicker()
{
}

ktl::StatusCode KAWIpcEventKicker::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ EVENTHANDLEFD EventHandleFd,
    /* [out] */ KAWIpcEventKicker::SPtr& Context
)
{
    KAWIpcEventKicker::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcEventKicker(EventHandleFd);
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

ktl::StatusCode KAWIpcEventKicker::Kick()
{
    return EventStatus(opensf::os::ipc_event::signal(_EventHandleFd.Get()));
}
