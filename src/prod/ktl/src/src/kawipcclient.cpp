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


ktl::Awaitable<NTSTATUS> KAWIpcClient::OpenAsync(
    KAsyncContextBase* const ParentAsync,
    KAsyncGlobalContext* const GlobalContextOverride)
{
    KDbgCheckpointInformational(PtrToActivityId(this), "OpenAsync");

    NTSTATUS status;
    
    OpenAwaiter::SPtr awaiter;
    status = OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        ParentAsync,
        GlobalContextOverride);

    if (!NT_SUCCESS(status))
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
    NTSTATUS status = STATUS_SUCCESS;

    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcClient::SPtr thisPtr = this;
    
    CompleteOpen(status);
    co_return;
}

ktl::Awaitable<NTSTATUS> KAWIpcClient::CloseAsync()
{
    NTSTATUS status;

    CloseAwaiter::SPtr awaiter;
    status = CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this, 
        awaiter,
        nullptr,
        nullptr);

    if (!NT_SUCCESS(status))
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
    CompleteClose(STATUS_SUCCESS);
}

ktl::Awaitable<NTSTATUS> KAWIpcClient::ConnectPipe(
    std::uint64_t SocketAddress,
    KAWIpcClientServerConnection& Connection,
    KAsyncContextBase* const ParentAsync
    )
{
    KCoService$ApiEntry(true);
    
    NTSTATUS status = STATUS_SUCCESS;
    std::uint8_t pipeConnected = false;
    std::uint8_t connectionStarted = false;
    KAWIpcClientPipe::SPtr pipe = nullptr;
    KAWIpcClientServerConnection::SPtr connection = &Connection;
    
    status = CreateClientPipe(pipe);
    if (! NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, SocketAddress, 0);
        goto done;
    }

    status = co_await pipe->OpenAsync(SocketAddress);
    if (! NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, SocketAddress, 0);
        goto done;
    }
    pipeConnected = true;

    status = co_await connection->OpenAsync(*pipe);
    if (! NT_SUCCESS(status))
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
    if (! NT_SUCCESS(status))
    {
        NTSTATUS statusDontCare;

        if (pipeConnected)
        {           
            statusDontCare = co_await pipe->CloseAsync();
            if (! NT_SUCCESS(statusDontCare))
            {
                KTraceFailedAsyncRequest(statusDontCare, this, SocketAddress, 0);
            }
        }
        
        if (connectionStarted)
        {
            statusDontCare = co_await connection->CloseAsync();
            if (! NT_SUCCESS(statusDontCare))
            {
                KTraceFailedAsyncRequest(statusDontCare, this, SocketAddress, 0);
            }
            connectionStarted = false;
        }       
    }
    
    co_return status;
}


ktl::Awaitable<NTSTATUS> KAWIpcClient::DisconnectPipe(
    KAWIpcClientServerConnection& Connection,
    KAsyncContextBase* const ParentAsync
    )
{
    KCoService$ApiEntry(true);
    KAWIpcClientServerConnection::SPtr connection = &Connection;
    co_return co_await DisconnectPipeInternal(Connection, true, ParentAsync);
}

ktl::Awaitable<NTSTATUS> KAWIpcClient::DisconnectPipeInternal(
    KAWIpcClientServerConnection& Connection,
    std::uint8_t RemoveFromList,
    KAsyncContextBase* const ParentAsync
    )
{
    //
    // Do not take a service activity since this runs during client
    // shutdown
    //
    
    NTSTATUS status = STATUS_SUCCESS;
    KAWIpcClientPipe::SPtr pipe = nullptr;
    KAWIpcClientServerConnection::SPtr connection = &Connection;

    if (RemoveFromList)
    {
        status = RemoveClientServerConnection(*connection);
        if (! NT_SUCCESS(status))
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
    
    if (! NT_SUCCESS(status))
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
    if (! NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    co_return STATUS_SUCCESS;
}


const std::uint32_t KAWIpcClient::_ConnectionLinkageOffset = FIELD_OFFSET(KAWIpcClientServerConnection,
                                                                 _ListEntry);

void KAWIpcClient::AddClientServerConnection(
    KAWIpcClientServerConnection& Connection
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

NTSTATUS KAWIpcClient::RemoveClientServerConnection(
    KAWIpcClientServerConnection& Connection
    )
{
    KAWIpcClientServerConnection* connection = nullptr;
    
    K_LOCK_BLOCK(_ConnectionsListLock)
    {
        connection = _ConnectionsList.Remove(&Connection);
    }
    if (connection == nullptr)
    {
        KTraceFailedAsyncRequest(STATUS_NOT_FOUND,
                                 this,
                                 (std::uint64_t)(Connection.GetClientPipe()->GetSocketHandleFd().Get()),
                                 (std::uint64_t)&Connection);
        return(STATUS_NOT_FOUND);
    }

    //
    // Release ref count taken when added to list
    //
    Connection.Release();
    return(STATUS_SUCCESS);
}

ktl::Awaitable<void> KAWIpcClient::RundownAllClientServerConnections(
    KAsyncContextBase* const ParentAsync
    )
{
    NTSTATUS statusDontCare = STATUS_SUCCESS;
    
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

NTSTATUS KAWIpcClient::Create(
    KAllocator& Allocator,
    std::uint32_t AllocationTag,
    KAWIpcClient::SPtr& Context
)
{
    KAWIpcClient::SPtr context;
    
    context = _new(AllocationTag, Allocator) KAWIpcClient();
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

NTSTATUS KAWIpcClient::CreateClientPipe(
    KAWIpcClientPipe::SPtr& Context
)
{
    KAWIpcClientPipe::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcClientPipe(*this);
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

NTSTATUS KAWIpcClient::CreateClientServerConnection(
    KAWIpcClientServerConnection::SPtr& Context
)
{
    KService$ApiEntry(true);
    
    KAWIpcClientServerConnection::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcClientServerConnection();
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

