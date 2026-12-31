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

#include <sys/eventfd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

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
    if (!b) co_return;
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

// A dedicated thread waits for incoming Unix socket connections or cancellation.
void KAWIpcServerPipeEndpoint::ServerWorkerRoutine()
{
    ktl::StatusCode status;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServerPipeEndpoint::SPtr thisPtr = this;
    
    //
    // Do not take a request reference on the service as if one is
    // taken then the service close will deadlock as this thread is
    // shutdown by the service close itself. If this thread holds a
    // service reference then the service close routine will never be
    // called. Because of this, it is critical that the owner of the
    // thread not go away until this thread has exited.
    //

    struct sockaddr_un serverAddress;
    int epollFileDescriptor = -1;
    struct epoll_event evnts[1];
    int sfd = -1;
    int error;
    int count;

    KFinally([&] {
        if (sfd != -1)
        {
            close(sfd);
        }
        if (epollFileDescriptor != -1)
        {
            close(epollFileDescriptor);
        }
    });
    
    {
        KFinally([&] {
            _WorkerStartAcs->SetResult(status);
        });
        
        _CancelThreadEventFd = eventfd(0, EFD_CLOEXEC);
        if (_CancelThreadEventFd == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }

        //
        // Start our socket listener
        //
        sfd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
        if (sfd == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, _SocketAddress, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }

        memset(&serverAddress, 0, sizeof(struct sockaddr_un));
        serverAddress.sun_family = AF_UNIX;
        *serverAddress.sun_path = 0;
        *((unsigned long long*)&serverAddress.sun_path[1]) = _SocketAddress;

        error = bind(sfd, (struct sockaddr *)&serverAddress, sizeof(struct sockaddr_un));
        if (error == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, sfd, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }

        int flags = fcntl(sfd, F_GETFL);     // Set lister to be non blocking
        if (flags == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, sfd, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }
        flags |= O_NONBLOCK;
        error = fcntl(sfd, F_SETFL, flags);
        if (error == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, sfd, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }
        
        error = listen(sfd, 1024);
        if (error == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, sfd, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }

        //
        // Create an epoll to drive wakeups
        //
        struct epoll_event evnt = {0};

        epollFileDescriptor = epoll_create1(EPOLL_CLOEXEC);
        if (epollFileDescriptor == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, sfd, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }

        evnt.data.fd = sfd;
        evnt.events = EPOLLIN | EPOLLOUT | EPOLLHUP | EPOLLERR;
        error = epoll_ctl(epollFileDescriptor, EPOLL_CTL_ADD, sfd, &evnt);
        if (error == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, sfd, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }

        evnt.data.fd = _CancelThreadEventFd;
        evnt.events = EPOLLIN | EPOLLONESHOT;
        error = epoll_ctl(epollFileDescriptor, EPOLL_CTL_ADD, _CancelThreadEventFd, &evnt);
        if (error == -1)
        {
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, sfd, error);
            // Fatal error - bring down whole process in debug
            KAssert(false);
            return;
        }
        
        status = ktl::status::success;
    }

    //
    // Main loop waiting for incoming connections
    //
    while(true)
    {
        count = epoll_wait(epollFileDescriptor, evnts, 1, -1);
        if (count == -1)
        {
            error = errno;
            if (error != EINTR)
            {
                status = LinuxError::LinuxErrorToNTStatus(error);
                KTraceFailedAsyncRequest(status, this, sfd, error);
                KAssert(false);
            }

            //
            // Signal or other error, try again
            //
            continue;               
        }
        
        if (evnts[0].data.fd == _CancelThreadEventFd)
        {
            //
            // Thread should exit
            //
            break;
        } else if (evnts[0].data.fd == sfd) {
            //
            // Incoming connection, let's start it up
            //
            int incomingSfd;
            struct sockaddr_un clientAddress;
            socklen_t len;

            len = sizeof(struct sockaddr_un);
            incomingSfd = accept4(sfd, (struct sockaddr *)&clientAddress, &len, SOCK_NONBLOCK | SOCK_CLOEXEC);
            if (incomingSfd == -1) 
            {
                error = errno;
                if (errno != EAGAIN)
                {
                    status = LinuxError::LinuxErrorToNTStatus(error);
                    KTraceFailedAsyncRequest(status, this, sfd, error);
                    KAssert(false);
                }
                continue;
            }

            ProcessIncomingConnection(incomingSfd);
            
        } else {
            //
            // Whose FD woke us ?
            //
            KTraceFailedAsyncRequest(status, this, _SocketAddress, evnts[0].data.fd);
            KInvariant(false);
        }       
    }

  
    //
    // Indicate that the worker thread is completed. No work should be
    // done after this.
    //
    _WorkerThreadExit.SetEvent();
}

ktl::Awaitable<void> KAWIpcServerPipeEndpoint::ShutdownServerWorker()
{
    ktl::StatusCode status;
    
    int error;
    error = eventfd_write(_CancelThreadEventFd, 1);
    if (error != 0)
    {
        status = LinuxError::LinuxErrorToNTStatus(error);
        KTraceFailedAsyncRequest(status, this, 0, error);

        // Bring down whole process on error
        KInvariant(false);
    }
    

    status = co_await _WorkerThreadExitWait->StartWaitUntilSetAsync(nullptr);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
    }
    _WorkerThread.join();
    close(std::exchange(_CancelThreadEventFd, -1));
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

    OpenTask();
}

Task KAWIpcServerPipeEndpoint::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServerPipeEndpoint::SPtr thisPtr = this;
    
    KInvariant(!_WorkerThread.joinable());
    
    //
    // Start up the worker thread that will process incoming
    // connections, reads, writes, etc
    //
    status = ktl::AwaitableCompletionSource<ktl::StatusCode>::Create(GetThisAllocator(), GetThisAllocationTag(), _WorkerStartAcs);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
        goto done;
    }
    
    status = _WorkerThreadExit.CreateWaitContext(GetThisAllocationTag(), GetThisAllocator(), _WorkerThreadExitWait);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
        goto done;
    }

    try
    {
        _WorkerThread = std::jthread(&KAWIpcServerPipeEndpoint::ServerWorkerRoutine, this);
    }
    catch (std::system_error const&) { status = ktl::status::insufficient_resources; }
    catch (std::bad_alloc const&) { status = ktl::status::insufficient_resources; }
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
        goto done;
    }

    status = co_await _WorkerStartAcs->GetAwaitable();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
        goto done;
    }

    // TODO: Replace with KFinally when there is one that works with
    //       coroutines.
done:
    if (! ktl::status::succeeded(status))
    {
        // Failed startup returns before entering epoll or signaling normal shutdown.
        if (_WorkerThread.joinable()) { _WorkerThread.join(); }
        if (_CancelThreadEventFd >= 0) { close(std::exchange(_CancelThreadEventFd, -1)); }
        _Server = nullptr;
    }

   KDbgCheckpointWDataInformational(0,
                        "KAWIpcServerPipeEndpoint::OpenTask", status,
                        _SocketAddress,
                        0,
                        0,
                        0);
    
    CompleteOpen(status);   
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
    
    //
    // Tell the worker thread to exit and wait for it
    //
    co_await ShutdownServerWorker();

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

KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::AsyncWaitForIncomingConnection()
{
}

KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::~AsyncWaitForIncomingConnection()
{
}

ktl::StatusCode KAWIpcServerPipeEndpoint::CreateAsyncWaitForIncomingConnection(
    /* [out] */ AsyncWaitForIncomingConnection::SPtr& Context)
{
    KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection();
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

ktl::Awaitable<ktl::StatusCode> KAWIpcServerPipeEndpoint::WaitForIncomingConnectionAsync(
    /* [in] */ SOCKETHANDLEFD ListeningSocketHandleFd,
    /* [out] */ SOCKETHANDLEFD& SocketHandleFd,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::SPtr context;

    status = CreateAsyncWaitForIncomingConnection(context);
    if (! ktl::status::succeeded(status))
    {
        co_return status ;
    }   
    
    context->_ListeningSocketHandleFd = ListeningSocketHandleFd;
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

void KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::Execute(
    )
{
    ktl::StatusCode status = ktl::status::success;
    
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //

    KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::SPtr thisPtr = this;
    
    // On Linux this is done on the server thread
    
    Complete(status);
}


void KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::OnReuse(
    )
{
}

void KAWIpcServerPipeEndpoint::AsyncWaitForIncomingConnection::OnCancel(
    )
{
}
