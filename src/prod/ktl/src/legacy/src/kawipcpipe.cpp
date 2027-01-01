/*++

Module Name:

    KAWIpcPipe.cpp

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

void KAWIpcPipe::CloseSocketHandleFd(
    /* [in] */ SOCKETHANDLEFD SocketHandleFd
    )
{
    opensf::os::ipc_socket::close(SocketHandleFd.Get());
}



const std::uint32_t KAWIpcPipe::_OperationLinkageOffset = FIELD_OFFSET(KAWIpcPipeAsyncOperation,
                                                               _ListEntry);

ktl::StatusCode KAWIpcPipe::AddOperation(
    /* [in] */ KAWIpcPipeAsyncOperation& Operation
    )
{
    //
    // Take ref count when adding to the list. The ref count will be
    // removed when the item is removed from the list.
    //
    Operation.AddRef();
    K_LOCK_BLOCK(_OperationsListLock)
    {
        _OperationsList.AppendTail(&Operation);
    }
    
    return(ktl::status::success);
}

ktl::StatusCode KAWIpcPipe::RemoveOperation(
    /* [in] */ KAWIpcPipeAsyncOperation& Operation
    )
{
    KAWIpcPipeAsyncOperation* operation = nullptr;
    
    K_LOCK_BLOCK(_OperationsListLock)
    {
        operation = _OperationsList.Remove(&Operation);
    }
    
    if (operation == nullptr)
    {
        return(ktl::status::not_found);
    }

    //
    // Release ref count taken when added to list
    //
    Operation.Release();

    return(ktl::status::success);
}

ktl::StatusCode KAWIpcPipe::RundownAllOperations(
    )
{
    KAWIpcPipeAsyncOperation* operation = nullptr;

    KDbgCheckpointWDataInformational(0,
                        "RundownAllOperations", ktl::status::success, (std::uint64_t)this, (std::uint64_t)_SocketHandleFd.Get(), 0, 0);
    
    K_LOCK_BLOCK(_OperationsListLock)
    {
        operation = _OperationsList.PeekHead();
        while (operation != nullptr)
        {
            operation->Cancel();
            operation = _OperationsList.Successor(operation);
        }
    }
    return(ktl::status::success);
}

KAWIpcPipe::AsyncSendData::AsyncSendData()
{
    KInvariant(false);
}

KAWIpcPipe::AsyncSendData::AsyncSendData(
    /* [in] */ KAWIpcPipe& Pipe,
    /* [in] */ SOCKETHANDLEFD SocketHandleFd
    )
{
    _Pipe = &Pipe;
    _SocketHandleFd = SocketHandleFd;
}

KAWIpcPipe::AsyncSendData::~AsyncSendData()
{
}

ktl::StatusCode KAWIpcPipe::CreateAsyncSendData(
    /* [out] */ AsyncSendData::SPtr& Context)
{
    KAWIpcPipe::AsyncSendData::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcPipe::AsyncSendData(*this, _SocketHandleFd);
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

ktl::Awaitable<ktl::StatusCode> KAWIpcPipe::SendDataAsync(
	/* [in] */ bool IsFdData,
    /* [in] */ KBuffer& Data,
    /* [out] */ std::uint32_t& BytesSent,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    ktl::StatusCode status2;
    KAWIpcPipe::AsyncSendData::SPtr context;
    KBuffer::SPtr data = &Data;

    status = CreateAsyncSendData(context);
    if (! ktl::status::succeeded(status))
    {
        co_return status ;
    }   

    context->_Data = &Data;
    context->_BytesSent = &BytesSent;
	context->_SendFd = IsFdData;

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

    status = AddOperation(*context);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        co_return(status);
    }
    
    status = co_await *awaiter;

    status2 = RemoveOperation(*context);
    KInvariant(ktl::status::succeeded(status2));
    co_return status;       
}

void KAWIpcPipe::AsyncSendData::OnStart()
{
    // Close may have begun between service entry and starting this operation.
    if (!_Pipe->IsOpen()) { Complete(ktl::status::cancelled); return; }
    auto status = ktl::ipc::submit([this](auto& service) {
        _Stop = std::stop_source{};
        auto data = std::span(static_cast<std::byte const*>(_Data->GetBuffer()), _Data->QuerySize());
        return service.async_send(_SocketHandleFd.Get(), data, _SendFd, [this](auto result) {
            if (result)
            {
                ++_Pipe->_SendCount;
                *_BytesSent = *result;
            }
            Complete(result ? ktl::status::success : ktl::ipc::to_status(result.error()));
        }, _Stop.get_token());
    });
    if (!ktl::status::succeeded(status)) { Complete(status); }
}

KAWIpcPipe::AsyncReceiveData::AsyncReceiveData()
{
    KInvariant(false);
}

KAWIpcPipe::AsyncReceiveData::AsyncReceiveData(
    /* [in] */ KAWIpcPipe& Pipe,
    /* [in] */ SOCKETHANDLEFD SocketHandleFd
    )
{
    _Pipe = &Pipe;
    _SocketHandleFd = SocketHandleFd;
}

KAWIpcPipe::AsyncReceiveData::~AsyncReceiveData()
{
}

ktl::StatusCode KAWIpcPipe::CreateAsyncReceiveData(
    /* [out] */ AsyncReceiveData::SPtr& Context)
{
    KAWIpcPipe::AsyncReceiveData::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) KAWIpcPipe::AsyncReceiveData(*this, _SocketHandleFd);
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

ktl::Awaitable<ktl::StatusCode> KAWIpcPipe::ReceiveDataAsync(
	/* [in] */ bool IsFdData,
    /* [in][out] */ KBuffer& Data,
    /* [out] */ std::uint32_t& BytesReceived,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    KCoService$ApiEntry(true);
    
    ktl::StatusCode status;
    ktl::StatusCode status2;
    KAWIpcPipe::AsyncReceiveData::SPtr context;
    KBuffer::SPtr data = &Data;

    status = CreateAsyncReceiveData(context);
    if (! ktl::status::succeeded(status))
    {
        co_return status ;
    }   

    context->_Data = &Data;
    context->_BytesReceived = &BytesReceived;
	context->_ReceiveFd = IsFdData;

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

    status = AddOperation(*context);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        co_return status;
    }    
    
    status = co_await *awaiter;

    status2 = RemoveOperation(*context);
    KInvariant(ktl::status::succeeded(status2));
    
    co_return status;       
}

void KAWIpcPipe::AsyncReceiveData::OnStart()
{
    if (!_Pipe->IsOpen()) { Complete(ktl::status::cancelled); return; }
    auto status = ktl::ipc::submit([this](auto& service) {
        _Stop = std::stop_source{};
        auto data = std::span(static_cast<std::byte*>(_Data->GetBuffer()), _Data->QuerySize());
        return service.async_receive(_SocketHandleFd.Get(), data, _ReceiveFd, [this](auto result) {
            if (result)
            {
                ++_Pipe->_ReceiveCount;
                *_BytesReceived = *result;
            }
            Complete(result ? ktl::status::success : ktl::ipc::to_status(result.error()));
        }, _Stop.get_token());
    });
    if (!ktl::status::succeeded(status)) { Complete(status); }
}

KAWIpcPipe::KAWIpcPipe() :
   _OperationsList(_OperationLinkageOffset)
{
    _SocketHandleFd = (SOCKETHANDLEFD)0;
    _SendCount = 0;
    _ReceiveCount = 0;
}

KAWIpcPipe::~KAWIpcPipe()
{
    KInvariant(_SocketHandleFd == (SOCKETHANDLEFD)0);
}

KAWIpcPipeAsyncOperation::KAWIpcPipeAsyncOperation()
{
}

KAWIpcPipeAsyncOperation::~KAWIpcPipeAsyncOperation()
{
}

void KAWIpcPipeAsyncOperation::OnCancel(
    )
{
    KTraceCancelCalled(this, true, false, 0);
    _Stop.request_stop();
}
