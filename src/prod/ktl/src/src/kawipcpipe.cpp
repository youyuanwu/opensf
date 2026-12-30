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

#include <chrono>
#include <thread>
#include <ktl.h>
#include <ktrace.h>
#include <kawipc.h>

#include <unistd.h>
#include <poll.h>


void KAWIpcPipe::CloseSocketHandleFd(
    /* [in] */ SOCKETHANDLEFD SocketHandleFd
    )
{
    shutdown(SocketHandleFd.Get(), SHUT_RDWR);
    close(SocketHandleFd.Get());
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
    _Cancelled = false;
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

void KAWIpcPipe::AsyncSendData::Execute(
    )
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcPipe::AsyncSendData::SPtr thisPtr = this;
    
    ktl::StatusCode status;
    ssize_t bytesSent;
    int error;
    std::uint32_t retries = 0;

	void* cmsgBuf;
	struct msghdr msg = { 0 };
	struct cmsghdr *cmsg;
	
	if (_SendFd)
	{
		int *fdPtrSource;
		int *fdPtr;
		std::uint32_t fdCount;

		fdPtrSource = (int*)_Data->GetBuffer();
		fdCount = _Data->QuerySize() / sizeof(int);
		
		int cmsgBufLen = CMSG_SPACE(fdCount * sizeof(int));		
		cmsgBuf = (void*) _new(GetThisAllocationTag(), GetThisAllocator()) std::uint8_t[cmsgBufLen];
		if (cmsgBuf == nullptr)
		{
			status = ktl::status::insufficient_resources;
			KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), cmsgBufLen);    
			Complete(status);
			return;
		}

		msg.msg_control = (char*)cmsgBuf;
		msg.msg_controllen = cmsgBufLen;
		cmsg = CMSG_FIRSTHDR(&msg);
		cmsg->cmsg_level = SOL_SOCKET;
		cmsg->cmsg_type = SCM_RIGHTS;
		cmsg->cmsg_len = CMSG_LEN(sizeof(int) * fdCount);
		fdPtr = (int *) CMSG_DATA(cmsg);    /* Initialize the payload */
		for (std::uint32_t i = 0; i < fdCount; i++)
		{
			fdPtr[i] = fdPtrSource[i];
		}
	}
	
    //
    // Wait for writing to be possible
    //
    while (! _Cancelled)
    {
        struct pollfd p;
        p.fd = _SocketHandleFd.Get();
        p.events = POLLOUT;
        p.revents = 0;

        //
        // TODO: Rather than use a timeout, use ppoll and have this get
        // notified of a cancel via a signal via pthread_kill. Note
        // that there is a race condition and so you would use
        // InterlockedExchange to swap cancel flag and PID.
        //
        // Or event better, use a single thread that waits on all
        // sockets and work with the async to send without the use of a
        // separate thread or blocking call.
        //
        error = poll(&p, 1, 1000);
        if (error == 1)
        {
			if (_SendFd)
			{
				bytesSent = sendmsg(_SocketHandleFd.Get(), &msg, MSG_EOR | MSG_DONTWAIT);		
			} else {
				bytesSent = send(_SocketHandleFd.Get(), _Data->GetBuffer(), _Data->QuerySize(), 0);
			}
            if (bytesSent == -1)
            {
                //
                // Error occured on send
                //
                error = errno;
                status = LinuxError::LinuxErrorToNTStatus(error);
                KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), error);
                break;
            } else {
                _Pipe->_SendCount++;
                *_BytesSent = (std::uint32_t)bytesSent;
                status = ktl::status::success;
                break;
            }
        } else if (error == 0) {
            //
            // Timeout, try again
            //
            retries++;
            if (retries == 15)
            {
                KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), (std::uint64_t)_Pipe.RawPtr());
                retries = 0;
            }
            continue;
        } else {
            //
            // Error occured on poll
            //
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), error);
            break;
        }
    }
        
    if (_Cancelled)
    {
        status = ktl::status::cancelled;
        KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), 0);
    }

	if (_SendFd)
	{
		_delete(cmsgBuf);
	}
		
    Complete(status);
    return;
    
}

void KAWIpcPipe::AsyncSendData::OnReuse(
    )
{
    _Cancelled = false;
}

void KAWIpcPipe::AsyncSendData::OnCancel(
    )
{
    KTraceCancelCalled(this, true, false, 0);
    _Cancelled = true;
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
    _Cancelled = false;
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

void KAWIpcPipe::AsyncReceiveData::Execute(
    )
{
    //
    // For safety, keep a ref on this for the lifetime of the whole
    // routine.
    //
    KAWIpcPipe::AsyncReceiveData::SPtr thisPtr = this;
    
    ktl::StatusCode status;
    int error;
    ssize_t bytesReceived;

    //
    // Wait for writing to be possible
    //
    std::uint32_t retries = 0;

	void* cmsgBuf;
	struct msghdr msgh = { 0 };
	struct cmsghdr *cmhp;
	struct iovec iov;
	int *fdPtrDest;
	std::uint32_t fdCount;
	int* data;
	
	if (_ReceiveFd)
	{
		int cmsgBufLen;
		struct cmsghdr* cmsg;

		fdPtrDest = (int*)_Data->GetBuffer();
		fdCount = _Data->QuerySize() / sizeof(int);
		
		cmsgBufLen = CMSG_SPACE(fdCount * sizeof(int));		
		cmsgBuf = (void*) _new(GetThisAllocationTag(), GetThisAllocator()) std::uint8_t[cmsgBufLen];
		if (cmsgBuf == nullptr)
		{
			status = ktl::status::insufficient_resources;
			KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), cmsgBufLen);    
			Complete(status);
			return;
		}

		data = (int*) _new(GetThisAllocationTag(), GetThisAllocator()) int[fdCount];
		if (data == nullptr)
		{
			_delete(cmsgBuf);
			status = ktl::status::insufficient_resources;
			KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), cmsgBufLen);    
			Complete(status);
			return;
		}
				
		cmsg = (struct cmsghdr*)cmsgBuf;

		cmsg->cmsg_len = CMSG_LEN(fdCount * sizeof(int));
		cmsg->cmsg_level = SOL_SOCKET;
		cmsg->cmsg_type = SCM_RIGHTS;

		/* Set 'msgh' fields to describe 'control_un' */

		msgh.msg_control = (char*)cmsgBuf;
		msgh.msg_controllen = cmsgBufLen;

		/* Set fields of 'msgh' to point to buffer used to receive (real)
		   data read by recvmsg() */

		msgh.msg_iov = &iov;
		msgh.msg_iovlen = 1;
		iov.iov_base = data;
		iov.iov_len = fdCount * sizeof(int);

		msgh.msg_name = nullptr;               /* We don't need address of peer */
		msgh.msg_namelen = 0;
	}
	
    while (! _Cancelled)
    {
        struct pollfd p;
        p.fd = _SocketHandleFd.Get();
        p.events = POLLIN;
        p.revents = 0;

        //
        // TODO: Rather than use a timeout, use ppoll and have this get
        // notified of a cancel via a signal via pthread_kill. Note
        // that there is a race condition and so you would use
        // InterlockedExchange to swap cancel flag and PID
        //
        // Or event better, use a single thread that waits on all
        // sockets and work with the async to send without the use of a
        // separate thread or blocking call.
        //
        error = poll(&p, 1, 1000);
        if (error == 1)
        {
			if (_ReceiveFd)
			{
				bytesReceived = recvmsg(_SocketHandleFd.Get(), &msgh, 0);
				if (bytesReceived != -1)
				{
					cmhp = CMSG_FIRSTHDR(&msgh);
					KInvariant(cmhp != nullptr);
					KInvariant(cmhp->cmsg_len == CMSG_LEN(fdCount * sizeof(int)));
					KInvariant(cmhp->cmsg_level == SOL_SOCKET);
					KInvariant(cmhp->cmsg_type == SCM_RIGHTS);

					int *fdPtr = (int *)CMSG_DATA(cmhp);
					for (std::uint32_t i = 0; i < fdCount; i++)
					{
						fdPtrDest[i] = fdPtr[i];
					}					
				}
			} else {
				bytesReceived = recv(_SocketHandleFd.Get(), _Data->GetBuffer(), _Data->QuerySize(), 0);
			}
            if (bytesReceived == -1)
            {
                //
                // Error occured on receive
                //
                error = errno;
                status = LinuxError::LinuxErrorToNTStatus(error);
                KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), error);
                break;
            } else if ((bytesReceived == 0) && (! _ReceiveFd)) {
                if ((p.revents & (POLLERR | POLLHUP | POLLRDHUP)) != 0)
                {
                    status = ktl::status::pipe_broken;
                    KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), error);
                    break;
                } else {
                    //
                    // Not sure why we woke up
                    //
					
                    KAssert(false);
                    KTraceFailedAsyncRequest(status, this, (std::uint64_t)_SocketHandleFd.Get(), 0);
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                    continue;
                }
            } else {
                _Pipe->_ReceiveCount++;
                *_BytesReceived = (std::uint32_t)bytesReceived;
                status = ktl::status::success;
                break;
            }
        } else if (error == 0) {
            //
            // Timeout, try again
            //
            retries++;
            if (retries == 15)
            {
                KTraceFailedAsyncRequest(status, this, (std::uint64_t)_SocketHandleFd.Get(), (std::uint64_t)_Pipe.RawPtr());
                retries = 0;
            }
            continue;
        } else {
            //
            // Error occured on poll
            //
            error = errno;
            status = LinuxError::LinuxErrorToNTStatus(error);
            KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), error);
            break;
        }
    }

    if (_Cancelled)
    {
        status = ktl::status::cancelled;
        KTraceFailedAsyncRequest(status, this, _SocketHandleFd.Get(), 0);
    }

	if (_ReceiveFd)
	{
		_delete(cmsgBuf);
		_delete(data);
	}
	
	
    Complete(status);
    return;
    
}

void KAWIpcPipe::AsyncReceiveData::OnReuse(
    )
{
    _Cancelled = false;
}

void KAWIpcPipe::AsyncReceiveData::OnCancel(
    )
{
    KTraceCancelCalled(this, true, false, 0);
    _Cancelled = true;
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
}
