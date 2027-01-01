/*++

Module Name:

    KAWIpcClientPipe.cpp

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
#include <KAsyncService.h>
#include <kawipc.h>

#include "KtlIpcSocket.h"

import std;

ktl::Awaitable<ktl::StatusCode> KAWIpcClientPipe::OpenAsync(
    /* [in] */ std::uint64_t SocketAddress,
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
        KDbgErrorWStatus(PtrToActivityId(this), "ktl::kservice::OpenAwaiter::Create", status);
        co_return status;
    }

    _SocketAddress = SocketAddress;

    co_return co_await *awaiter;
}

void KAWIpcClientPipe::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcClientPipe::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClientPipe::SPtr thisPtr = this;
    
    status = co_await ConnectToServerAsync(_SocketAddress,
                                           _SocketHandleFd,
                                           nullptr);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
    } else {
        KDbgCheckpointWDataInformational(0,
                            "KAWIpcClientPipe::OpenTask", status,
                            (std::uint64_t)this,
                            (std::uint64_t)_SocketHandleFd.Get(),
                            0,
                            0);
    }

    
    CompleteOpen(status);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcClientPipe::CloseAsync()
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

void KAWIpcClientPipe::OnDeferredClosing()
{
    RundownAllOperations();
}


void KAWIpcClientPipe::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcClientPipe::CloseTask()
{   
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClientPipe::SPtr thisPtr = this;
    
    if (_SocketHandleFd != (SOCKETHANDLEFD)0)
    {
        CloseSocketHandleFd(_SocketHandleFd);
        _SocketHandleFd = (SOCKETHANDLEFD)0;
    }
    
    KDbgCheckpointWDataInformational(0, "KAWIpcClientPipe::CloseTask",
                                     ktl::status::success, (std::uint64_t)this, (std::uint64_t)_SocketHandleFd.Get(), 0, 0);

    CompleteClose(ktl::status::success);
    co_return;
}

KAWIpcClientPipe::KAWIpcClientPipe()
{
    KInvariant(false);
}

KAWIpcClientPipe::KAWIpcClientPipe(/* [in] */ KAWIpcClient& Client)
{
    _Client = &Client;
}

KAWIpcClientPipe::~KAWIpcClientPipe()
{
}


KAWIpcClientPipe::AsyncConnectToServer::AsyncConnectToServer()
{
    KInvariant(false);
}

KAWIpcClientPipe::AsyncConnectToServer::AsyncConnectToServer(/* [in] */ KAWIpcClientPipe& Pipe)
{
    _Pipe = &Pipe;
}

KAWIpcClientPipe::AsyncConnectToServer::~AsyncConnectToServer()
{
}

ktl::StatusCode KAWIpcClientPipe::CreateAsyncConnectToServer(
    /* [out] */ AsyncConnectToServer::SPtr& Context)
{
    KAWIpcClientPipe::AsyncConnectToServer::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcClientPipe::AsyncConnectToServer(*this);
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

ktl::Awaitable<ktl::StatusCode> KAWIpcClientPipe::ConnectToServerAsync(
    /* [in] */ std::uint64_t SocketAddress,
    /* [out] */ SOCKETHANDLEFD& SocketHandleFd,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    //
    // Do not take a service activity since it is called from within
    // KAWIpcClientPipe OpenTask
    //
    
    ktl::StatusCode status;
    KAWIpcClientPipe::AsyncConnectToServer::SPtr context;

    status = CreateAsyncConnectToServer(context);
    if (! ktl::status::succeeded(status))
    {
        co_return status ;
    }   
    
    context->_SocketAddress = SocketAddress;
    context->_SocketHandleFd = &SocketHandleFd;

    StartAwaiter::SPtr awaiter;

    status = StartAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *context,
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

void KAWIpcClientPipe::AsyncConnectToServer::OnStart()
{
    auto status = ktl::ipc::submit([this](auto& service) {
        _Stop = std::stop_source{};
        return service.async_connect(_SocketAddress, [this](auto result) {
            if (result) { *_SocketHandleFd = *result; }
            Complete(result ? ktl::status::success : ktl::ipc::to_status(result.error()));
        }, _Stop.get_token());
    });
    if (!ktl::status::succeeded(status)) { Complete(status); }
}
