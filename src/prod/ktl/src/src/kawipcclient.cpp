/*++

Module Name:

    KAWIpcClient.cpp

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

import std;

ktl::Awaitable<ktl::StatusCode> KAWIpcClient::OpenAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride)
{
    KDbgCheckpointInformational(PtrToActivityId(this), "OpenAsync");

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

    co_return co_await *awaiter;
}

void KAWIpcClient::OnServiceOpen()
{
    SetDeferredCloseBehavior();
    OpenTask();
}

Task KAWIpcClient::OpenTask()
{
    ktl::StatusCode status = ktl::status::success;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClient::SPtr thisPtr = this;
    
    CompleteOpen(status);
    co_return;
}

ktl::Awaitable<ktl::StatusCode> KAWIpcClient::CloseAsync()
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

void KAWIpcClient::OnServiceClose()
{
    CloseTask();
}

Task KAWIpcClient::CloseTask()
{   
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClient::SPtr thisPtr = this;
    
    co_await RundownAllClientServerConnections();
    CompleteClose(ktl::status::success);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcClient::ConnectPipe(
    /* [in] */ std::uint64_t SocketAddress,
    /* [in] */ KAWIpcClientServerConnection& Connection,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status = ktl::status::success;
    bool pipeConnected = false;
    bool connectionStarted = false;
    KAWIpcClientPipe::SPtr pipe = nullptr;
    KAWIpcClientServerConnection::SPtr connection = &Connection;
    
    status = CreateClientPipe(pipe);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, SocketAddress, 0);
        goto done;
    }

    status = co_await pipe->OpenAsync(SocketAddress);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, SocketAddress, 0);
        goto done;
    }
    pipeConnected = true;

    status = co_await connection->OpenAsync(*pipe);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, SocketAddress, 0);
        goto done;
    }
    connectionStarted = true;

    AddClientServerConnection(*connection);

    KDbgCheckpointWDataInformational(0,
                        "KAWIpcClient::ConnectPipe", status,
                        (std::uint64_t)SocketAddress,
                        (std::uint64_t)pipe.RawPtr(),
                        (std::uint64_t)connection.RawPtr(),
                        0);

    
done:
    if (! ktl::status::succeeded(status))
    {
        ktl::StatusCode statusDontCare;

        if (pipeConnected)
        {           
            statusDontCare = co_await pipe->CloseAsync();
            if (! ktl::status::succeeded(statusDontCare))
            {
                KTraceFailedAsyncRequest(statusDontCare, this, SocketAddress, 0);
            }
        }
        
        if (connectionStarted)
        {
            statusDontCare = co_await connection->CloseAsync();
            if (! ktl::status::succeeded(statusDontCare))
            {
                KTraceFailedAsyncRequest(statusDontCare, this, SocketAddress, 0);
            }
            connectionStarted = false;
        }       
    }
    
    co_return status;
}


ktl::Awaitable<ktl::StatusCode> KAWIpcClient::DisconnectPipe(
    /* [in] */ KAWIpcClientServerConnection& Connection,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    KCoService$ApiEntry(true);
    KAWIpcClientServerConnection::SPtr connection = &Connection;
    co_return co_await DisconnectPipeInternal(Connection, true, ParentAsync);
}

ktl::Awaitable<ktl::StatusCode> KAWIpcClient::DisconnectPipeInternal(
    /* [in] */ KAWIpcClientServerConnection& Connection,
    /* [in] */ bool RemoveFromList,
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    //
    // Do not take a service activity since this runs during client
    // shutdown
    //
    
    ktl::StatusCode status = ktl::status::success;
    KAWIpcClientPipe::SPtr pipe = nullptr;
    KAWIpcClientServerConnection::SPtr connection = &Connection;

    if (RemoveFromList)
    {
        status = RemoveClientServerConnection(*connection);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, (std::uint64_t)(Connection.GetClientPipe()->GetSocketHandleFd().Get()), (std::uint64_t)&Connection);
            co_return status;
        }
    }

    pipe = connection->GetClientPipe(); 
    status = co_await pipe->CloseAsync();

    KDbgCheckpointWDataInformational(0,
                        "ClosedPipe", status,
                        (RemoveFromList ? 1 : 0),
                        (std::uint64_t)(pipe->GetSocketHandleFd().Get()),
                        (std::uint64_t)pipe.RawPtr(),
                        (std::uint64_t)connection);
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    status = co_await connection->CloseAsync();
    KDbgCheckpointWDataInformational(0,
                        "ClosedConnection", status,
                        (RemoveFromList ? 1 : 0),
                        connection->GetClientPipe() ? (std::uint64_t)(connection->GetClientPipe()->GetSocketHandleFd().Get()) : -1,
                        (std::uint64_t)connection->GetClientPipe(),
                        (std::uint64_t)connection);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    co_return ktl::status::success;
}


const std::uint32_t KAWIpcClient::_ConnectionLinkageOffset = FIELD_OFFSET(KAWIpcClientServerConnection,
                                                                 _ListEntry);

void KAWIpcClient::AddClientServerConnection(
    /* [in] */ KAWIpcClientServerConnection& Connection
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

ktl::StatusCode KAWIpcClient::RemoveClientServerConnection(
    /* [in] */ KAWIpcClientServerConnection& Connection
    )
{
    KAWIpcClientServerConnection* connection = nullptr;
    
    K_LOCK_BLOCK(_ConnectionsListLock)
    {
        connection = _ConnectionsList.Remove(&Connection);
    }
    if (connection == nullptr)
    {
        KTraceFailedAsyncRequest(ktl::status::not_found,
                                 this,
                                 (std::uint64_t)(Connection.GetClientPipe()->GetSocketHandleFd().Get()),
                                 (std::uint64_t)&Connection);
        return(ktl::status::not_found);
    }

    //
    // Release ref count taken when added to list
    //
    Connection.Release();
    return(ktl::status::success);
}

ktl::Awaitable<void> KAWIpcClient::RundownAllClientServerConnections(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    ktl::StatusCode statusDontCare = ktl::status::success;
    
    KAWIpcClientServerConnection* connection = nullptr;

    do
    {
        K_LOCK_BLOCK(_ConnectionsListLock)
        {
            connection = _ConnectionsList.RemoveHead();
        }

        if (connection)
        {
            statusDontCare = co_await DisconnectPipeInternal(*connection, false, ParentAsync);

            //
            // Release ref count taken when added to list
            //
            connection->Release();      
        }
    } while (connection != nullptr);        
}


KAWIpcClient::KAWIpcClient() :
   _ConnectionsList(_ConnectionLinkageOffset)
{
}

KAWIpcClient::~KAWIpcClient()
{
}

ktl::StatusCode KAWIpcClient::Create(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [out] */ KAWIpcClient::SPtr& Context
)
{
    KAWIpcClient::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcClient();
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

ktl::StatusCode KAWIpcClient::CreateClientPipe(
    /* [out] */ KAWIpcClientPipe::SPtr& Context
)
{
    KAWIpcClientPipe::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcClientPipe(*this);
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

ktl::StatusCode KAWIpcClient::CreateClientServerConnection(
    /* [out] */ KAWIpcClientServerConnection::SPtr& Context
)
{
    KService$ApiEntry(true);
    
    KAWIpcClientServerConnection::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcClientServerConnection();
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

