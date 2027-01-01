/*++

Module Name:

    KAWIpcServerPipeEndpoint.cpp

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

#include "KtlIpcSocket.h"

import std;

ktl::StatusCode KAWIpcServerPipeEndpoint::CreateServerPipe(
    /* [out] */ KSharedPtr<KAWIpcServerPipe>& Context
)
{
    KAWIpcServerPipe::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcServerPipe();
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

//
// This is the top level task that spins up the resources for an new
// incoming client. It will start a KAWIpcServerPipe object to
// represent the server end of the pipe and then forward on to the
// Server's OnIncomingConnection. 
//
Task KAWIpcServerPipeEndpoint::ProcessIncomingConnection(
    /* [in] */ SOCKETHANDLEFD SocketHandleFd
    )
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServerPipeEndpoint::SPtr thisPtr = this;

    bool b = TryAcquireServiceActivity();
    if (!b)
    {
        KAWIpcServerPipe::CloseSocketHandleFd(SocketHandleFd);
        co_return;
    }
    KFinally([&] { ReleaseServiceActivity(); });
    
    ktl::StatusCode status;
    KAWIpcServerPipe::SPtr pipe;
    KAWIpcServerClientConnection::SPtr connection;
    bool pipeStarted, connectionStarted;

    pipeStarted = false;
    connectionStarted = false;

    //
    // Create and start the ServerPipe object
    //
    status = CreateServerPipe(pipe);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)SocketHandleFd.Get(), 0);
        goto done;
    }

    status = co_await pipe->OpenAsync(*_Server, SocketHandleFd);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)SocketHandleFd.Get(), (std::uint64_t)pipe.RawPtr());
        goto done;
    }
    pipeStarted = true;

    status = co_await _Server->OnIncomingConnection(*pipe,
                                                    connection);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)SocketHandleFd.Get(), (std::uint64_t)connection.RawPtr());
        goto done;
    }
    connectionStarted = true;

    _Server->AddServerClientConnection(*connection);

done:
    {
        //
        // Cleanup on error condition
        //
        if (! ktl::status::succeeded(status))
        {
            ktl::StatusCode statusDontCare;
            
            if (connectionStarted)
            {
                statusDontCare = co_await connection->CloseAsync();
                if (! ktl::status::succeeded(statusDontCare))
                {
                    KTraceFailedAsyncRequest(statusDontCare, this, (std::uint64_t)SocketHandleFd.Get(), (std::uint64_t)connection.RawPtr());
                }
                pipeStarted = false;
            }

            if (pipeStarted)
            {               
                statusDontCare = co_await pipe->CloseAsync();
                if (! ktl::status::succeeded(statusDontCare))
                {
                    KTraceFailedAsyncRequest(statusDontCare, this, (std::uint64_t)SocketHandleFd.Get(), (std::uint64_t)pipe.RawPtr());
                }
                SocketHandleFd = (SOCKETHANDLEFD)0;
            }
            
            if (SocketHandleFd != (SOCKETHANDLEFD)0)
            {
                KAWIpcServerPipe::CloseSocketHandleFd(SocketHandleFd);
            }
        }

    }
}

ktl::Awaitable<ktl::StatusCode> KAWIpcServerPipeEndpoint::OpenAsync(
    /* [in] */ KAWIpcServer& Server,
    /* [in] */ std::uint64_t SocketAddress,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    KDbgCheckpointInformational(PtrToActivityId(this), "OpenAsync");

    ktl::StatusCode status;
    KAWIpcServer::SPtr server = &Server;
    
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

    _Server = server;
    _SocketAddress = SocketAddress;

    co_return co_await *awaiter;
}

void KAWIpcServerPipeEndpoint::OnServiceOpen()
{
    KDbgCheckpointInformational(PtrToActivityId(this), "OnServiceOpen");
    SetDeferredCloseBehavior();

    auto status = _AcceptStopped.CreateWaitContext(GetThisAllocationTag(), GetThisAllocator(), _AcceptStoppedWait);
    if (ktl::status::succeeded(status))
    {
        status = KTimer::Create(_AcceptRetry, GetThisAllocator(), GetThisAllocationTag());
    }
    if (ktl::status::succeeded(status))
    {
        auto listener = opensf::os::ipc_socket::listen(_SocketAddress);
        if (listener)
        {
            _Listener = *listener;
            status = StartAccept();
        }
        else { status = ktl::ipc::to_status(listener.error()); }
    }
    if (!ktl::status::succeeded(status))
    {
        if (_Listener.Get()) { KAWIpcServerPipe::CloseSocketHandleFd(_Listener); }
        _Server = nullptr;
    }
    CompleteOpen(status);
}

ktl::StatusCode KAWIpcServerPipeEndpoint::StartAccept()
{
    return ktl::ipc::submit([this](auto& service) {
        if (!_Stop.stop_possible()) { _Stop = std::stop_source{}; }
        KAWIpcServerPipeEndpoint::SPtr self = this;
        return service.async_accept(_Listener.Get(), [self](auto incoming) {
            if (incoming)
            {
                self->ProcessIncomingConnection(*incoming);
                self->ContinueAccept(ktl::status::success);
            }
            else
            {
                self->ContinueAccept(incoming.error() == std::errc::no_buffer_space
                    ? ktl::status::insufficient_resources : ktl::ipc::to_status(incoming.error()));
            }
        }, _Stop.get_token());
    });
}

void KAWIpcServerPipeEndpoint::ContinueAccept(ktl::StatusCode status)
{
    if (!_Stop.stop_requested() && ktl::status::succeeded(status))
    {
        status = StartAccept();
        if (ktl::status::succeeded(status)) { return; }
    }
    if (!_Stop.stop_requested())
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
        if (status == ktl::status::insufficient_resources)
        {
            // Both accept4 and duplicating the listener to rearm can exhaust descriptors.
            _AcceptRetry->Reuse();
            _AcceptRetry->StartTimer(100, nullptr, CompletionCallback(this, &KAWIpcServerPipeEndpoint::OnAcceptRetry));
            // Close may have tried to cancel before StartTimer made the timer pending.
            if (_Stop.stop_requested()) { _AcceptRetry->Cancel(); }
            return;
        }
    }
    _AcceptStopped.SetEvent();
}

void KAWIpcServerPipeEndpoint::OnAcceptRetry(KAsyncContextBase*, KAsyncContextBase& timer)
{
    KAWIpcServerPipeEndpoint::SPtr self = this;
    ContinueAccept(timer.Status());
}

ktl::Awaitable<ktl::StatusCode> KAWIpcServerPipeEndpoint::CloseAsync()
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

void KAWIpcServerPipeEndpoint::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcServerPipeEndpoint::CloseTask()
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServerPipeEndpoint::SPtr thisPtr = this;
    
    _Stop.request_stop();
    _AcceptRetry->Cancel();
    auto status = co_await _AcceptStoppedWait->StartWaitUntilSetAsync(nullptr);
    KInvariant(ktl::status::succeeded(status));
    KAWIpcServerPipe::CloseSocketHandleFd(_Listener);
    _Listener = 0;

    //
    // Break backlink to KAWIpcServer
    //
    _Server = nullptr;

   KDbgCheckpointWDataInformational(0,
                        "KAWIpcServerPipeEndpoint::CloseTask", ktl::status::success,
                        _SocketAddress,
                        0,
                        0,
                        0);
        
    CompleteClose(ktl::status::success);
}


KAWIpcServerPipeEndpoint::KAWIpcServerPipeEndpoint()
{
}


KAWIpcServerPipeEndpoint::~KAWIpcServerPipeEndpoint()
{
}
