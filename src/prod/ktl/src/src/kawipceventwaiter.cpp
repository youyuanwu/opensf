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

#include <sys/epoll.h>
#include <unistd.h>
#include <sys/eventfd.h>

NTSTATUS KAWIpcEventWaiter::CreateEventWaiter(
    wchar_t* Name,
    EVENTHANDLEFD& EventHandleFd
    )
{
    static_cast<void>(Name);

    NTSTATUS status = STATUS_SUCCESS;
    
    EventHandleFd = eventfd(0, EFD_CLOEXEC);
    if (EventHandleFd == -1)
    {
        status = LinuxError::LinuxErrorToNTStatus(EventHandleFd.Get());
    }

    return(status);
}

NTSTATUS KAWIpcEventWaiter::CleanupEventWaiter(
    EVENTHANDLEFD EventHandleFd
    )
{
    close(EventHandleFd.Get());

    return(STATUS_SUCCESS);
}


KAWIpcEventWaiter::KAWIpcEventWaiter()
{
    OnReuse();
}

KAWIpcEventWaiter::~KAWIpcEventWaiter()
{
}

NTSTATUS KAWIpcEventWaiter::Create(
    KAllocator& Allocator,
    std::uint32_t AllocationTag,
    KAWIpcEventWaiter::SPtr& Context
)
{
    KAWIpcEventWaiter::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcEventWaiter();
    if (! context)
    {
        KTraceOutOfMemory(0, STATUS_INSUFFICIENT_RESOURCES, nullptr, 0, 0);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    if (! NT_SUCCESS(context->Status()))
    {
        return(context->Status());
    }

    Context = std::move(context);
    return(STATUS_SUCCESS); 
}

ktl::Awaitable<NTSTATUS> KAWIpcEventWaiter::WaitAsync(
    EVENTHANDLEFD EventHandleFd,
    KAsyncContextBase* const ParentAsyncContext

    )
{   
    NTSTATUS status = STATUS_SUCCESS;

    Reuse();
    
    _EventHandleFd = EventHandleFd;
    _Cancel = false;
    _LastError = 0;

    StartAwaiter::SPtr awaiter;

    status = StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        ParentAsyncContext,
        nullptr);               // GlobalContext
    
    if (! NT_SUCCESS(status))
    {
        co_return status ;
    }

    status = co_await *awaiter;
    co_return status;   
}

void KAWIpcEventWaiter::Execute(
    )
{
    //
    // TODO: Replace blocking thread with syncfile support when KXM is
    //       ready.
    //
    
    NTSTATUS status;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcEventWaiter::SPtr thisPtr = this;
    
    int err;
    int epollFileDescriptor;
    struct epoll_event evnt = {0};
    struct epoll_event evnts[1];

    epollFileDescriptor = epoll_create1(EPOLL_CLOEXEC);
    if (epollFileDescriptor == -1)
    {
        _LastError = errno;
        status = LinuxError::LinuxErrorToNTStatus(_LastError);
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)_LastError, (std::uint64_t)_EventHandleFd.Get());
        Complete(status);
        return;
    }
    KFinally([&](){  close(epollFileDescriptor); });
        
    evnt.data.fd = _EventHandleFd.Get();
    evnt.events = EPOLLIN;
    err = epoll_ctl(epollFileDescriptor, EPOLL_CTL_ADD, _EventHandleFd.Get(), &evnt);
    if (err == -1)
    {
        _LastError = errno;
        status = LinuxError::LinuxErrorToNTStatus(_LastError);
        KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)_LastError, (std::uint64_t)_EventHandleFd.Get());
        Complete(status);
        return;
    }
    
    while (true)
    {
        if (_Cancel)
        {
            Complete(STATUS_CANCELLED);
            return;
        }

        err = epoll_wait(epollFileDescriptor, evnts, 1, _PollIntervalInMs);
        if (err == 0)
        {
            continue;
        }
        
        if (err == -1)
        {
            _LastError = errno;
            if (_LastError == EINTR)
            {
                continue;
            }
            status = LinuxError::LinuxErrorToNTStatus(_LastError);
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)_LastError, (std::uint64_t)_EventHandleFd.Get());
            Complete(status);
            return;
        }

        eventfd_t val;
        err = eventfd_read(_EventHandleFd.Get(), &val);
        if (err == -1)
        {
            _LastError = errno;
            status = LinuxError::LinuxErrorToNTStatus(_LastError);
            KTraceFailedAsyncRequest(status, nullptr, (std::uint64_t)_LastError, (std::uint64_t)_EventHandleFd.Get());
            Complete(status);
            return;
        }
        
        Complete(STATUS_SUCCESS);
        return;

    }
}

void KAWIpcEventWaiter::OnReuse(
    )
{
    _EventHandleFd = 0;
    _Cancel = false;
}

void KAWIpcEventWaiter::OnCancel(
    )
{
    _Cancel = true;
}


void KAWIpcEventWaiter::StartWait(
    EVENTHANDLEFD EventHandleFd,
    KAsyncContextBase* const ParentAsyncContext,
    CompletionCallback CallbackPtr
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
    EVENTHANDLEFD EventHandleFd
    )
{
    _EventHandleFd = EventHandleFd;
}

KAWIpcEventKicker::~KAWIpcEventKicker()
{
}

NTSTATUS KAWIpcEventKicker::Create(
    KAllocator& Allocator,
    std::uint32_t AllocationTag,
    EVENTHANDLEFD EventHandleFd,
    KAWIpcEventKicker::SPtr& Context
)
{
    KAWIpcEventKicker::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcEventKicker(EventHandleFd);
    if (! context)
    {
        KTraceOutOfMemory(0, STATUS_INSUFFICIENT_RESOURCES, nullptr, 0, 0);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    if (! NT_SUCCESS(context->Status()))
    {
        return(context->Status());
    }

    Context = std::move(context);
    return(STATUS_SUCCESS); 
}

NTSTATUS KAWIpcEventKicker::Kick()
{
    NTSTATUS status = STATUS_SUCCESS;
    
    int err;

    err = eventfd_write(_EventHandleFd.Get(), 1);
    if (err != 0)
    {
        status = LinuxError::LinuxErrorToNTStatus(err);
    }
    
    return(status);
}
