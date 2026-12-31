// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "KtlLogShimUser.h"
#include "KtlLogShimKernel.h"

import std;

class DevIoControlInprocUser;

class OpenCloseUser : public OpenCloseDriver, public KThreadPool::WorkItem
{
    K_FORCE_SHARED(OpenCloseUser);

    friend DevIoControlInprocUser;
    friend OpenCloseDriver;
    
    public:     
        void StartOpenDevice(
            /* [in] */ const KStringView& FileName,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        ) override;
            
        void StartWaitForCloseDevice(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        ) override;

        void SignalCloseDevice(
        ) override;
        
        void PostCloseCompletion(
        ) override;

        FileObjectTable* GetFileObjectTable(
            ) override
        {
            return(_FOT.RawPtr());
        }

        void* GetKernelPointerFromObjectId(
            /* [in] */ std::uint64_t ObjectId
        ) override ;
        
    protected:
        void
        OnStart(
            );

        void
        OnReuse(
            );

    private:
        void
        Execute(
            );

    private:
        //
        // General members
        //
        std::uint32_t _AllocationTag;

        //
        // Parameters to api
        //
        KStringView _FileName;
        
        //
        // Members needed for functionality
        //
        FileObjectTable::SPtr _FOT;

        enum { NotDefined, OpenDevice, WaitForCloseDevice, CloseDevice } _Mode;     
};

class DevIoControlInprocKernel;

class DevIoControlInprocUser : public DevIoControlUser
{
    K_FORCE_SHARED(DevIoControlInprocUser);

    friend DevIoControlUser;
    friend DevIoControlInprocKernel;
    
    DevIoControlInprocUser(
        /* [in] */ std::uint32_t AllocationTag
    );
    
    public:
        void StartDeviceIoControl(
            /* [in] */ OpenCloseDriver::SPtr& OpenCloseHandle,
            /* [in] */ std::uint32_t Ioctl,
            /* [in] */ KBuffer::SPtr InKBuffer,
            /* [in] */ std::uint32_t InBufferSize,
            /* [in][optional] */ KBuffer::SPtr OutKBuffer,
            /* [in] */ std::uint32_t OutBufferSize,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
        ) override ;
            
        std::uint32_t GetOutBufferSize() override
        {
            return(_OutBufferSize);
        }

        void SetRetryCount(
            /* [in] */ std::uint32_t MaxRetries
        ) override
        {
            _MaxRetries = MaxRetries;
            _Retries = 0;
        }
                
        std::uint8_t* GetTransferBuffer()
        {
            return((std::uint8_t*)_TransferKBuffer->GetBuffer());
        }

        std::uint32_t GetTransferBufferSize()
        {
            return(_TransferKBuffer->QuerySize());
        }

    private:
        void
        OnStart(
            ) override ;

        void
        OnReuse(
            ) override ;

        void
        OnCancel(
            ) override ;

        void
        Execute(
            );

        std::uint64_t GetRequestId()
        {
            return(_RequestId);
        }

        ktl::StatusCode
        RequestMarkCancelableEx(
            );

        ktl::StatusCode
        RequestUnmarkCancelable(
            );
        
    private:
        //
        // General members
        //
        std::uint32_t _AllocationTag;
        std::mutex _CancelLock;

        //
        // Parameters to api
        //
        OpenCloseUser::SPtr _OpenCloseHandle;
        std::uint32_t _Ioctl;
        std::uint32_t _InBufferSize;
        KBuffer::SPtr _InKBuffer;
        std::uint32_t _OutBufferSize;
        KBuffer::SPtr _OutKBuffer;
        std::uint32_t _MaxRetries;

        //
        // Members needed for functionality
        //
        RequestMarshallerKernel::SPtr _Marshaller;
        DevIoControlKernel::SPtr _DevIoCtlKernel;
        std::uint64_t _RequestId;

        KBuffer::SPtr _TransferKBuffer;
        std::uint32_t _Retries;
        
        bool _IsCancelled;         // TRUE if cancel called on this async
        bool _CancelCallbackSet;   // TRUE if cancel callback should be invoked
};

class DevIoControlInprocKernel : public DevIoControlKernel
{
    K_FORCE_SHARED(DevIoControlInprocKernel);

    friend DevIoControlInprocUser;
    
    DevIoControlInprocKernel(
        /* [in] */ std::uint32_t AllocationTag
        );

    public:
        static ktl::StatusCode Create(
            /* [out] */ DevIoControlKernel::SPtr& Result,
            /* [in] */ DevIoControlInprocUser* UserAsync,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        void Initialize(
            /* [in] */ std::uint8_t* Buffer,
            /* [in] */ std::uint32_t InBufferSize,
            /* [in] */ std::uint32_t OutBufferSize
        );

        void CompleteRequest(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ std::uint32_t OutBufferSize
            ) override ;

        std::uint32_t GetInBufferSize() override
        {
            return(_InBufferSize);
        }
        
        std::uint32_t GetOutBufferSize() override
        {
            return(_OutBufferSize);
        }
        
        std::uint8_t* GetBuffer() override
        {
            return(_Buffer);
        }
        
    private:
        std::uint32_t _AllocationTag;
        
        std::uint8_t* _Buffer;
        std::uint32_t _InBufferSize;
        std::uint32_t _OutBufferSize;
        
        DevIoControlInprocUser* _UserAsync;
};


DevIoControlUser::DevIoControlUser()
{
}

DevIoControlUser::~DevIoControlUser()
{
}

DevIoControlInprocUser::DevIoControlInprocUser()
{
}

DevIoControlInprocUser::DevIoControlInprocUser(
    /* [in] */ std::uint32_t AllocationTag
    ) :
   _AllocationTag(AllocationTag),
   _MaxRetries(0)
{
}

DevIoControlInprocUser::~DevIoControlInprocUser()
{
}

ktl::StatusCode
DevIoControlUser::Create(
    /* [out] */ DevIoControlUser::SPtr& Context,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status;
    DevIoControlInprocUser::SPtr context;
    
    context = _new(AllocationTag, Allocator) DevIoControlInprocUser(AllocationTag);
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, AllocationTag, 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_AllocationTag = AllocationTag;
    context->_TransferKBuffer = nullptr;
    context->_InKBuffer = nullptr;
    context->_OutKBuffer = nullptr;
    context->_Retries = 0;
    context->_IsCancelled = false;
    context->_CancelCallbackSet = false;
    context->_RequestId = (std::uint64_t)-1;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
    
}

void
DevIoControlInprocUser::StartDeviceIoControl(
    /* [in] */ OpenCloseDriver::SPtr& OpenCloseHandle,
    /* [in] */ std::uint32_t Ioctl,
    /* [in] */ KBuffer::SPtr InKBuffer,
    /* [in] */ std::uint32_t InBufferSize,
    /* [in][optional] */ KBuffer::SPtr OutKBuffer,
    /* [in] */ std::uint32_t OutBufferSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _OpenCloseHandle = down_cast<OpenCloseUser, OpenCloseDriver>(OpenCloseHandle);
    _Ioctl = Ioctl;

    KAssert(InKBuffer->QuerySize() >= InBufferSize);
    KAssert((OutKBuffer == nullptr) || ( OutKBuffer->QuerySize() >= OutBufferSize));  
    _InBufferSize = InBufferSize;   
    _InKBuffer = InKBuffer;
    _OutBufferSize = OutBufferSize;
    _OutKBuffer = OutKBuffer;
    
    Start(ParentAsyncContext, CallbackPtr);
    
    Execute();
}

void
DevIoControlInprocUser::OnStart(
    )
{
}

void
DevIoControlInprocUser::Execute(
    )

{
    ktl::StatusCode status = STATUS_SUCCESS;
    RequestMarshaller::REQUEST_BUFFER* r;

    r = (RequestMarshaller::REQUEST_BUFFER*)_InKBuffer->GetBuffer();
    _RequestId = r->RequestId;
    
    KFinally([&]() 
    {
        if (status != STATUS_PENDING)
        {
            Complete(status);
        }
        
        //
        // If returned pending then async gets completed by the devIoCtlKernel
        // CompleteRequest()
        //
    });
    
    //
    // Check for an invalid handle. It may be that the handle
    // has been closed already
    //
    if (!_OpenCloseHandle->GetFileObjectTable())
    {
        status = STATUS_INVALID_HANDLE;
        KTraceFailedAsyncRequest(status, this, GetRequestId(), 0);
        return;
    }

    status = RequestMarshallerKernel::Create(_Marshaller,
                                             GetThisAllocator(),
                                             _AllocationTag);

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, GetRequestId(), 0);
        return;
    }

    status = DevIoControlInprocKernel::Create(_DevIoCtlKernel,
                                              this,
                                              GetThisAllocator(),
                                              _AllocationTag);

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, GetRequestId(), 0);
        return;
    }

    //
    // Emulate buffered IO by creating a buffer and using this
    // buffer for the call to the "kernel" side
    //
    status = KBuffer::Create(MAX(_InBufferSize, _OutBufferSize),
                             _TransferKBuffer,
                             GetThisAllocator(),
                             _AllocationTag);
    if (! ktl::status::succeeded(status))
    {
        return;
    }
    KMemCpySafe(GetTransferBuffer(), GetTransferBufferSize(), _InKBuffer->GetBuffer(), _InBufferSize);

    //
    // User mode is invoking a device io control and so we
    // package this up and pass off to the kernel mode
    // environment
    //
    FileObjectTable::SPtr fOT;
    bool completeRequest;

    fOT = _OpenCloseHandle->GetFileObjectTable();

    _DevIoCtlKernel->Initialize(GetTransferBuffer(),
                                _InBufferSize,
                                _OutBufferSize);

    status = _Marshaller->MarshallRequest((void*)this,
                                          fOT,
                                          _DevIoCtlKernel,
                                          &completeRequest,
                                          &_OutBufferSize);

    if (completeRequest)
    {
        KTraceFailedAsyncRequest(status, this, GetRequestId(), 0);
        _DevIoCtlKernel->CompleteRequest(status, _OutBufferSize);
        return;
    }

    status = _Marshaller->PerformRequest(fOT,
                                        _DevIoCtlKernel);

    if (status != STATUS_PENDING)
    {
        KTraceFailedAsyncRequest(status, this, GetRequestId(), 0);
        _DevIoCtlKernel->CompleteRequest(status, 0);
        return;
    }

    RequestMarkCancelableEx();
}


void
DevIoControlInprocUser::OnReuse(
    )
{
    _TransferKBuffer = nullptr;
    _OutKBuffer = nullptr;
    _InKBuffer = nullptr;
    _Retries = 0;
    _DevIoCtlKernel = nullptr;
    _Marshaller = nullptr;
    _IsCancelled = false;
    _CancelCallbackSet = false;
    _RequestId = (std::uint64_t)-1;
}

void
DevIoControlInprocUser::OnCancel(
    )
{
    K_LOCK_BLOCK(_CancelLock)
    {
        //
        // Remember that cancel has been called
        //
        _IsCancelled = true;
        if (_CancelCallbackSet)
        {
            //
            // Invoke the cancel callback if the kernel side has set a
            // callback
            //
            _Marshaller->PerformCancel();
        }
    }
}

ktl::StatusCode
DevIoControlInprocUser::RequestMarkCancelableEx(
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;
    
    K_LOCK_BLOCK(_CancelLock)
    {
        if (_IsCancelled)
        {
            //
            // if cancel was already called then return an error so
            // that the caller can know its request was cancelled and
            // that it needs to complete with a cancelled status
            //
            return(STATUS_CANCELLED);
        }

        //
        // Set flag that cancel callback is set. If async is cancelled
        // the cancel callback is going to be invoked.
        //
        _CancelCallbackSet = true;
    }
    
    return(status);
}

ktl::StatusCode
DevIoControlInprocUser::RequestUnmarkCancelable(
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;
    
    K_LOCK_BLOCK(_CancelLock)
    {        
        //
        // Reset flag that cancel callback is set. If async is cancelled
        // the cancel callback is not going to be invoked.
        //
        _CancelCallbackSet = false;
    }

    return(status);
}

//
// Kernel side of IoControl
//

DevIoControlKernel::DevIoControlKernel()
{
}

DevIoControlKernel::~DevIoControlKernel()
{
}

DevIoControlInprocKernel::DevIoControlInprocKernel()
{
}

DevIoControlInprocKernel::DevIoControlInprocKernel(
    /* [in] */ std::uint32_t AllocationTag
    ) :
   _AllocationTag(AllocationTag)
{
}

DevIoControlInprocKernel::~DevIoControlInprocKernel()
{
}

ktl::StatusCode
DevIoControlInprocKernel::Create(
    /* [out] */ DevIoControlKernel::SPtr& Context,
    /* [in] */ DevIoControlInprocUser* UserAsync,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status;
    DevIoControlInprocKernel::SPtr context;
    
    context = _new(AllocationTag, Allocator) DevIoControlInprocKernel(AllocationTag);
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, AllocationTag, 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_AllocationTag = AllocationTag;
    context->_UserAsync = UserAsync;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

void
DevIoControlInprocKernel::Initialize(
    /* [in] */ std::uint8_t* Buffer,
    /* [in] */ std::uint32_t InBufferSize,
    /* [in] */ std::uint32_t OutBufferSize
)
{
    _Buffer = Buffer;
    _InBufferSize = InBufferSize;
    _OutBufferSize = OutBufferSize;
}

void
DevIoControlInprocKernel::CompleteRequest(
    /* [in] */ ktl::StatusCode Status,
    /* [in] */ std::uint32_t OutBufferSize
    )
{
    ktl::StatusCode finalStatus;
    RequestMarshaller::REQUEST_BUFFER* requestBuffer;

    _UserAsync->RequestUnmarkCancelable();
    
    if (ktl::status::succeeded(Status))
    {
        requestBuffer = (RequestMarshaller::REQUEST_BUFFER*)_UserAsync->GetTransferBuffer();
        finalStatus = requestBuffer->FinalStatus;

        if (finalStatus == STATUS_BUFFER_TOO_SMALL)
        {
            //
            // Retry the request with a larger outbuffer size
            //
            std::uint32_t outSizeNeeded = requestBuffer->SizeNeeded + 0x10000;

            Status = _UserAsync->_OutKBuffer->SetSize(outSizeNeeded,
                                                      true);         // Preserve contents
            if (ktl::status::succeeded(Status))
            {
                KDbgCheckpointWData(0, "Retry IOCTL request", STATUS_SUCCESS, 0, (std::uint64_t)this, outSizeNeeded, 0);
                _UserAsync->_OutBufferSize = outSizeNeeded;

                if (_UserAsync->_Retries++ >= _UserAsync->_MaxRetries)
                {
                    KAssert(false);
                    Status = STATUS_BUFFER_TOO_SMALL;
                } else {                    
                    _UserAsync->_TransferKBuffer = nullptr;
                    _UserAsync->_Marshaller = nullptr;
                    _UserAsync->_DevIoCtlKernel = nullptr;
                    _UserAsync->Execute();
                    return;
                }
            }
            
        } else {
            Status = finalStatus;
            _UserAsync->_OutBufferSize = OutBufferSize;

            if ((ktl::status::succeeded(Status)) && (_UserAsync->_OutKBuffer))
            {
                KMemCpySafe(
                    _UserAsync->_OutKBuffer->GetBuffer(), 
                    _UserAsync->_OutKBuffer->QuerySize(), 
                    _UserAsync->GetTransferBuffer(), 
                    OutBufferSize);
            }
        }
    }
    
    _UserAsync->_OutKBuffer = nullptr;
    _UserAsync->_InKBuffer = nullptr;
    _UserAsync->_TransferKBuffer = nullptr;    
    _UserAsync->_Marshaller = nullptr;

    AddRef();
    _UserAsync->AddRef();
    _UserAsync->Complete(Status);
    
    _UserAsync->_DevIoCtlKernel = nullptr;
    _UserAsync->Release();
    Release();
}

OpenCloseDriver::OpenCloseDriver()
{
}

OpenCloseDriver::~OpenCloseDriver()
{
}

OpenCloseUser::OpenCloseUser()
{
}

OpenCloseUser::~OpenCloseUser()
{
}

ktl::StatusCode
OpenCloseDriver::Create(
    /* [out] */ OpenCloseDriver::SPtr& Context,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag
)
{
    ktl::StatusCode status;
    OpenCloseUser::SPtr context;
    
    context = _new(AllocationTag, Allocator) OpenCloseUser();
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, AllocationTag, 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_AllocationTag = AllocationTag;
    context->_FOT = nullptr;
    context->_Mode = OpenCloseUser::NotDefined;
                                    
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);    
}

void
OpenCloseUser::StartOpenDevice(
    /* [in] */ const KStringView& FileName,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    static_cast<void>(FileName);
    
    KAssert(_Mode == NotDefined);
    
    _Mode = OpenDevice; 
    Start(ParentAsyncContext, CallbackPtr); 
}

void
OpenCloseUser::StartWaitForCloseDevice(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    KAssert(_Mode == NotDefined);
    KAssert(_FOT);
    
    _Mode = WaitForCloseDevice;
    Start(ParentAsyncContext, CallbackPtr);
}           

void
OpenCloseUser::OnStart(
    )
{
    if (_Mode != WaitForCloseDevice)
    {
        //
        // Since CreateFile, DeviceIoControl and CloseHandle are potentialy
        // blocking operations, we queue this to a worker thread. The worker thread is invoked at
        // DevIoControlInprocUser::Execute. Take a ref count here to
        // account for the work item.
        //
        AddRef();
        GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
    }
}

void
OpenCloseUser::Execute(
    )
{
    ktl::StatusCode status;

    KAssert( (_Mode == OpenDevice) ||
             (_Mode == WaitForCloseDevice) ||
             (_Mode == CloseDevice) );
    
    switch(_Mode)
    {
        case OpenDevice:
        {
            //
            // Open device will instantiate the kernel mode
            // environment, in this case create the file object table
            // associated with this "handle"
            //
            status = FileObjectTable::Create(GetThisAllocator(),
                                             _AllocationTag,
                                             _FOT);
            if (ktl::status::succeeded(status))
            {
                //
                // Take refcount on the FOT, it will be released when
                // the "handle" is closed. 
                //
                _FOT->AddRef();
            } else {
                KTraceFailedAsyncRequest(status, this, 0, 0);
            }
            
            break;
        }

        case WaitForCloseDevice:
        {
            //
            // Async doesn't get completed until SignalCloseDevice()
            // is called and we are kicked again
            //
            KInvariant(false);
            return;
        }
        
        case CloseDevice:
        {            
            RequestMarshallerKernel::Cleanup(*_FOT, GetThisAllocator());

            status = STATUS_SUCCESS;
            
            break;
        }

        default:
        {
            KAssert(false);
            status = STATUS_UNSUCCESSFUL;
        }
    }

    //
    // Release ref taken in OnStart() to account for the work item
    //
    Release();
    Complete(status);
}

void
OpenCloseUser::OnReuse(
    )
{
    _Mode = NotDefined;
}

void
OpenCloseUser::SignalCloseDevice(
    )
{
    //
    // Since CreateFile and CloseHandle are potentialy
    // blocking operations, we queue this to a worker thread. The worker thread is invoked at
    // OpenCloseUser::Execute. Take ref count here to account for the
    // work item.
    //
    KAssert(_FOT);
    
    _Mode = CloseDevice;
    AddRef();
    GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(*this);
}


void
OpenCloseUser::PostCloseCompletion(
    )
{           
}

void* OpenCloseUser::GetKernelPointerFromObjectId(
    /* [in] */ std::uint64_t ObjectId
    )
{
    void* p;

    p = _FOT->LookupObjectPointer(ObjectId);

	return(p);
}
