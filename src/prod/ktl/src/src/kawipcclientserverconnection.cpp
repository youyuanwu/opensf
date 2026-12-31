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

import std;

ktl::Awaitable<ktl::StatusCode> KAWIpcClientServerConnection::OpenAsync(
    /* [in] */ KAWIpcClientPipe& ClientPipe,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    ktl::StatusCode status;
    KAWIpcClientPipe::SPtr clientPipe = &ClientPipe;
    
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

    _ClientPipe = &ClientPipe;

    co_return co_await *awaiter;
}

void KAWIpcClientServerConnection::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcClientServerConnection::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClientServerConnection::SPtr thisPtr = this;
    
    KDbgCheckpointWDataInformational(0, "KAWIpcClientServerConnection::OpenTask",
                                     ktl::status::success,
                                     (std::uint64_t)this,
                                     (std::uint64_t)_ClientPipe->GetSocketHandleFd().Get(),
                                     (std::uint64_t)GetClientPipe(),
                                     (std::uint64_t)this);

    CompleteOpen(status);
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcClientServerConnection::CloseAsync()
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

void KAWIpcClientServerConnection::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcClientServerConnection::CloseTask()
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClientServerConnection::SPtr thisPtr = this;
    
    KDbgCheckpointWDataInformational(0, "KAWIpcClientServerConnection::CloseTask",
                                     ktl::status::success,
                                     (std::uint64_t)this,
                                     (std::uint64_t)_ClientPipe->GetSocketHandleFd().Get(),
                                     (std::uint64_t)GetClientPipe(),
                                     (std::uint64_t)this);

    CompleteClose(ktl::status::success);
    co_return;
}

KAWIpcClientServerConnection::KAWIpcClientServerConnection()
{
}

KAWIpcClientServerConnection::~KAWIpcClientServerConnection()
{
}

