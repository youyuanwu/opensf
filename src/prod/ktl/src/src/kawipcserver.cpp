/*++

Module Name:

    KAWIpcServer.cpp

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

ktl::Awaitable<ktl::StatusCode> KAWIpcServer::OpenAsync(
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
        KDbgErrorWStatus(PtrToActivityId(this), "OpenAwaiter::Create", status);
        co_return status;
    }

    _SocketAddress = SocketAddress;

    co_return co_await *awaiter;
}

void KAWIpcServer::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcServer::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;
    bool isPipeStarted = false;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServer::SPtr thisPtr = this;
    
    //
    // Create a pipe endpoint and start it up
    //
    status = CreateServerPipeEndpoint(_PipeEndpoint);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
        goto done;
    }

    status = co_await _PipeEndpoint->OpenAsync(*this, _SocketAddress);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, 0);
        goto done;
    }
    isPipeStarted = true;

    KDbgCheckpointWDataInformational(0,
                        "KAWIpcServer::OpenTask", status,
                        (std::uint64_t)this,
                        _SocketAddress,
                        (std::uint64_t)_PipeEndpoint.RawPtr(),
                        0); 
done:
    //
    // Cleanup on error condition
    //
    if (! ktl::status::succeeded(status))
    {
        if ((_PipeEndpoint) && (isPipeStarted))
        {
             co_await _PipeEndpoint->CloseAsync();              
        }
    }

    CompleteOpen(status);   
}

ktl::Awaitable<ktl::StatusCode> KAWIpcServer::CloseAsync()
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

void KAWIpcServer::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcServer::CloseTask()
{
    ktl::StatusCode status;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcServer::SPtr thisPtr = this;
    
    // Drain accepted connections only after the endpoint can no longer publish new ones.
    status = co_await _PipeEndpoint->CloseAsync();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _SocketAddress, (std::uint64_t)_PipeEndpoint.RawPtr());
    }

    co_await RundownAllServerClientConnections();

    KDbgCheckpointWDataInformational(0,
                        "KAWIpcServer::CloseTask", status,
                        (std::uint64_t)this,
                        _SocketAddress,
                        (std::uint64_t)_PipeEndpoint.RawPtr(),
                        0);
    
    CompleteClose(ktl::status::success);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcServer::OnIncomingConnection(
    /* [in] */ KAWIpcServerPipe& Pipe,
    /* [out] */ KAWIpcServerClientConnection::SPtr& PerClientConnection
    )
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    KAWIpcServerClientConnection::SPtr connection;
    KAWIpcServerPipe::SPtr pipe = &Pipe;
    
    //
    // Default incoming connection handler. Typically the application
    // would override KAWIpcServer and replace this with its own
    // routine
    //
    status = CreateServerClientConnection(connection);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        co_return status;
    }
    
    status = co_await connection->OpenAsync(*pipe);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        co_return status;
    }

    PerClientConnection = std::move(connection);
    co_return status;
}


ktl::StatusCode KAWIpcServer::CreateServerPipeEndpoint(
    /* [out] */ KAWIpcServerPipeEndpoint::SPtr& Context
)
{
    KAWIpcServerPipeEndpoint::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcServerPipeEndpoint();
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

ktl::StatusCode KAWIpcServer::CreateServerClientConnection(
    /* [out] */ KSharedPtr<KAWIpcServerClientConnection>& Context
)
{
    KService$ApiEntry(true);
    
    KAWIpcServerClientConnection::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcServerClientConnection();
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

const std::uint32_t KAWIpcServer::_ConnectionLinkageOffset = FIELD_OFFSET(KAWIpcServerClientConnection,
                                                                 _ListEntry);

void KAWIpcServer::AddServerClientConnection(
    /* [in] */ KAWIpcServerClientConnection& Connection
    )
{
    //
    // Take ref count when adding to the list. The ref count will be
    // removed when the item is removed from the list.
    //
    Connection.AddRef();
    
    K_LOCK_BLOCK(_ConnectionsListLock)
    {
        _ConnectionsList.AppendTail(&Connection);
    }
}

ktl::StatusCode KAWIpcServer::RemoveServerClientConnection(
    /* [in] */ KAWIpcServerClientConnection& Connection
    )
{
    KAWIpcServerClientConnection::SPtr connection = nullptr;
    
    K_LOCK_BLOCK(_ConnectionsListLock)
    {
        connection = _ConnectionsList.Remove(&Connection);
    }
    
    if (! connection)
    {
        return(ktl::status::not_found);
    }
    
    //
    // Release ref count taken when added to list
    //
    Connection.Release();
    
    return(ktl::status::success);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcServer::ShutdownServerClientConnection(
    /* [in] */ KAWIpcServerClientConnection& Connection,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride
    )
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    KAWIpcServerClientConnection::SPtr connection = &Connection;
    SOCKETHANDLEFD socketHandleFd;
    KAWIpcServerPipe::SPtr pipe;

    pipe = connection->GetServerPipe();
    socketHandleFd = (pipe ? pipe->GetSocketHandleFd() : (SOCKETHANDLEFD)0);

    status = RemoveServerClientConnection(*connection);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, (std::uint64_t)connection, 0);
        co_return status;
    }
    
    status = co_await connection->CloseAsync();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    KDbgCheckpointWDataInformational(0,
                        "KAWIpcServer::ShutdownServerClientConnetion", status,
                        (std::uint64_t)this,
                        _SocketAddress,
                        (std::uint64_t)connection.RawPtr(),
                        (std::uint64_t)socketHandleFd.Get());
    
    co_return status;
}


ktl::Awaitable<void> KAWIpcServer::RundownAllServerClientConnections()
{
    ktl::StatusCode statusDontCare;

    KAWIpcServerClientConnection::SPtr connection = nullptr;

    do
    {
        K_LOCK_BLOCK(_ConnectionsListLock)
        {
            connection = _ConnectionsList.RemoveHead();
        }
        
        if (connection)
        {
            SOCKETHANDLEFD socketHandleFd;
            KAWIpcServerPipe::SPtr pipe;

            pipe = connection->GetServerPipe();
            socketHandleFd = (pipe ? pipe->GetSocketHandleFd() : (SOCKETHANDLEFD)0);
            
            KDbgCheckpointWDataInformational(0,
                                "KAWIpcServer::ShutdownServerClientConnetion", ktl::status::success,
                                (std::uint64_t)this,
                                _SocketAddress,
                                (std::uint64_t)connection.RawPtr(),
                                (std::uint64_t)socketHandleFd.Get());
                                             
            statusDontCare = co_await connection->CloseAsync();
            if (! ktl::status::succeeded(statusDontCare))
            {
                KTraceFailedAsyncRequest(statusDontCare, this, 0, 0);
                // TODO: What else can we do ?
            }
            
            //
            // Release ref count taken when added to list
            //
            connection->Release();      
        }
    } while (connection);        
}
        

KAWIpcServer::KAWIpcServer() :
   _ConnectionsList(_ConnectionLinkageOffset)
{
}

KAWIpcServer::~KAWIpcServer()
{
    KInvariant(_ConnectionsList.IsEmpty());
}

ktl::StatusCode KAWIpcServer::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ KAWIpcServer::SPtr& Context
)
{
    KAWIpcServer::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcServer();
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

