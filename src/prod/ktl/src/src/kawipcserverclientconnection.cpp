/*++

Module Name:

    KAWIpcServerClientConnection.cpp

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


ktl::Awaitable<ktl::StatusCode> KAWIpcServerClientConnection::OpenAsync(
    /* [in] */ KAWIpcServerPipe& ServerPipe,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    ktl::StatusCode status;
    KAWIpcServerPipe::SPtr serverPipe = &ServerPipe;
    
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

    _ServerPipe = serverPipe;

    co_return co_await *awaiter;
}

void KAWIpcServerClientConnection::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcServerClientConnection::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServerClientConnection::SPtr thisPtr = this;
    
    CompleteOpen(status);
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcServerClientConnection::CloseAsync()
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

void KAWIpcServerClientConnection::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcServerClientConnection::CloseTask()
{
    ktl::StatusCode statusDontCare;
    KAWIpcServerPipe::SPtr pipe;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServerClientConnection::SPtr thisPtr = this;
    
    pipe = _ServerPipe;
    statusDontCare = co_await pipe->CloseAsync();
    if (! ktl::status::succeeded(statusDontCare))
    {
        KTraceFailedAsyncRequest(statusDontCare, this, 0, 0);
        // TODO: What else can we do ?
    }
    
    CompleteClose(ktl::status::success);
}

KAWIpcServerClientConnection::KAWIpcServerClientConnection()
{
}

KAWIpcServerClientConnection::~KAWIpcServerClientConnection()
{
}

