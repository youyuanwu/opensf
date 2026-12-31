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

#include <sys/types.h>          /* See NOTES */
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <unistd.h>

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
    _Cancelled = false;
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
    context->_SocketHandleFd = &SocketHandleFd;;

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


void KAWIpcClientPipe::AsyncConnectToServer::Execute(
    )
{
    ktl::StatusCode status = ktl::status::success;
    
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClientPipe::AsyncConnectToServer::SPtr thisPtr = this;
    
    struct sockaddr_un serverAddress;
    int error;
    int sx;
    
    sx = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (sx == -1)
    {
        error = errno;
        status = LinuxError::LinuxErrorToNTStatus(error);
        KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
        goto done;
    }
    
    memset(&serverAddress, 0, sizeof(struct sockaddr_un));
    serverAddress.sun_family = AF_UNIX;
    *serverAddress.sun_path = 0;
    *((unsigned long long*)&serverAddress.sun_path[1]) = _SocketAddress;

    error = connect (sx, (const struct sockaddr *) &serverAddress, sizeof(struct sockaddr_un));
    if (error == 0)
    {
        //
        // Instant connect
        //
        status = ktl::status::success;
        goto done;
    } else {
        KInvariant(error == -1);
        
        error = errno;
        if (error != EINPROGRESS)
        {
            //
            // An error occured
            //
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
            goto done;
        }

        //
        // Wait for socket to be ready
        //
        while (! _Cancelled)
        {
            struct pollfd p;
            p.fd = sx;
            p.events = POLLOUT;
            p.revents = 0;

            error = poll(&p, 1, 1000);
            if (error == 1)
            {
                //
                // connect completed, harvest the error code
                //
                int error2;
                socklen_t len = sizeof(error);
                error2 = getsockopt(sx, SOL_SOCKET, SO_ERROR, (void *)&error, &len);
                if (error2 == -1)                   
                {
                    error = errno;
                    status = LinuxError::LinuxErrorToNTStatus(error);
                    KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
                    goto done;
                }

                if (error == 0)
                {
                    status = ktl::status::success;
                    goto done;
                } else {
                    status = LinuxError::LinuxErrorToNTStatus(error);
                    KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
                    goto done;
                }                                   
            } else if (error == 0) {
                //
                // Timeout
                //
                status = ktl::status::io_timeout;
                KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
                goto done;
            } else {
                //
                // poll error
                //
                error = errno;

                if (error == EINTR)
                {
                    //
                    // Signal happened, let's retry
                    //
                    continue;
                }
                
                status = LinuxError::LinuxErrorToNTStatus(error);
                KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
                goto done;
            }
        }
    }

done:
    if (ktl::status::succeeded(status))
    {
        *_SocketHandleFd = sx;
    } else {
        close(sx);
    }   
    Complete(status);
}


void KAWIpcClientPipe::AsyncConnectToServer::OnReuse(
    )
{
    _Cancelled = false;
}

void KAWIpcClientPipe::AsyncConnectToServer::OnCancel(
    )
{
    _Cancelled = true;
}
