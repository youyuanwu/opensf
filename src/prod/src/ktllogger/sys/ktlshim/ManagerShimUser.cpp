// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define KDRIVER 1
#endif

#include "KtlLogShimUser.h"
#include <stdint.h>

import std;

//************************************************************************************
//
// KtlLogManager Implementation
//
//************************************************************************************


KtlLogManagerUser::KtlLogManagerUser(
    )
{
    SetObjectId(0);     
}

#if UINTPTR_MAX == UINT64_MAX
void
KtlLogManagerUser::DeleteObjectCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;
    
    status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, ParentAsync, 0, 0);          
    }
}
#endif

KtlLogManagerUser::~KtlLogManagerUser()
{
    ktl::StatusCode status;
    std::uint64_t objectId;

    objectId = GetObjectId();

    if (objectId == 0)
    {
        return;
    }
        
    status = _Marshaller->InitializeForDeleteObject(RequestMarshaller::LogManager,
                                                    GetObjectId());
    if (! ktl::status::succeeded(status))
    {
        return;             
    }

    _DevIoCtl->Reuse();

#if UINTPTR_MAX == UINT64_MAX
    KAsyncContextBase::CompletionCallback completion(&KtlLogManagerUser::DeleteObjectCompletion);
#endif
    _DevIoCtl->StartDeviceIoControl(_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    NULL,
                                    0,
                                    nullptr,
                                    nullptr);
}

ktl::StatusCode
KtlLogManager::CreateDriver(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ KtlLogManager::SPtr& Result
    )
{
    ktl::StatusCode status;
    KtlLogManagerUser::SPtr logManUser;

    Result = nullptr;

    logManUser = _new(AllocationTag, Allocator) KtlLogManagerUser();
    if (! logManUser)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, AllocationTag, 0);
        return(status);
    }

    status = logManUser->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    status = OpenCloseDriver::Create(logManUser->_DeviceHandle,
                                     Allocator,
                                     AllocationTag);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    //
    // Allocate resources needed
    //
    status = DevIoControlUser::Create(logManUser->_DevIoCtl,
                                      Allocator,
                                      AllocationTag);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = RequestMarshallerUser::Create(logManUser->_Marshaller,
                                      Allocator,
                                      AllocationTag);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    Result = logManUser.RawPtr();
    return(status);
}

void
KtlLogManagerUser::CloseLogManagerCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    CloseLogManagerFSM(status); 
}


void
KtlLogManagerUser::CloseLogManagerFSM(
    /* [in] */ ktl::StatusCode Status
)
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerUser::CloseLogManagerCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _CloseState, 0);
        CompleteClose(Status);
        return;
    }
    
    switch (_CloseState)
    {
        case Initial:
        {
            _CloseState = CloseDeviceHandle;

            _DeviceHandle->SignalCloseDevice();
            
            break;
        }

        case CloseDeviceHandle:
        {
            _CloseState = Completed;
            _DeviceHandle->PostCloseCompletion();
            CompleteClose(STATUS_SUCCESS);   
            return;
        }
        
        default:
        {
            KInvariant(false);
        }
    }       
}

void
KtlLogManagerUser::OnServiceClose(
    )
{
    _CloseState = Initial;
    CloseLogManagerFSM(STATUS_SUCCESS);
}

void
KtlLogManagerUser::OnServiceReuse(
    )
{
    // CONSIDER: What should this really do ?
    KInvariant(false);
}

void
KtlLogManagerUser::DoCompleteOpen(
    /* [in] */ ktl::StatusCode Status
)
{
    if (! ktl::status::succeeded(Status))
    {
        _OpenState = CompletedWithError;
    }

    CompleteOpen(Status);
}

void
KtlLogManagerUser::OpenLogManagerCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    OpenLogManagerFSM(status); 
}


void
KtlLogManagerUser::OpenLogManagerFSM(
    /* [in] */ ktl::StatusCode Status
)
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerUser::OpenLogManagerCompletion);

    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _OpenState, 0);
        DoCompleteOpen(Status);
        return;
    }
    
    switch (_OpenState)
    {
        case Initial:
        {
            _OpenState = OpenDeviceHandle;

            _DeviceHandle->Reuse();
            _DeviceHandle->StartOpenDevice(KStringView(RequestMarshaller::KTLLOGGER_DEVICE_NAME),
                                              this,
                                              completion);
            
            break;
        }

        case OpenDeviceHandle:
        {           
            _OpenState = CreateLogManager;

            //
            // Start the async that completes when the handle to the
            // device is completely closed. This needs to be done
            // before the first DeviceIoControl is issued
            //
            KAsyncContextBase::CompletionCallback closeCompletion(this, &KtlLogManagerUser::CloseLogManagerCompletion);
            _DeviceHandle->Reuse();
            _DeviceHandle->StartWaitForCloseDevice(this,
                                                   closeCompletion);
            
            Status = _Marshaller->InitializeForCreateObject(RequestMarshaller::LogManager);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OpenState, 0);
                DoCompleteOpen(Status);
                return;             
            }

            
            _DevIoCtl->Reuse();
            _DevIoCtl->StartDeviceIoControl(_DeviceHandle,
                                            RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                            _Marshaller->GetInKBuffer(),
                                            _Marshaller->GetWriteSize(),
                                            _Marshaller->GetOutKBuffer(),
                                            _Marshaller->GetMaxOutBufferSize(),
                                            this,
                                            completion);                                                
            break;
        }
        case CreateLogManager:
        {
            RequestMarshaller::OBJECT_TYPEANDID objectTypeAndId;
            
            _OpenState = Completed;

            Status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OpenState, 0);
                DoCompleteOpen(Status);
                return;             
            }

            Status = _Marshaller->ReadObjectTypeAndId(objectTypeAndId);
            if (! ktl::status::succeeded(Status))
            {
                KTraceFailedAsyncRequest(Status, this, _OpenState, 0);
                DoCompleteOpen(Status);
                return;             
            }

            if (objectTypeAndId.ObjectType != RequestMarshaller::LogManager)
            {
                Status = STATUS_OBJECT_TYPE_MISMATCH;
                KTraceFailedAsyncRequest(Status, this, _OpenState, 0);
                DoCompleteOpen(Status);
                return;             
            }

            SetObjectId(objectTypeAndId.ObjectId);

            DoCompleteOpen(STATUS_SUCCESS);   
            return;
        }
        
        default:
        {
            KInvariant(false);
        }
    }       
}


void
KtlLogManagerUser::OnServiceOpen(
    )
{
    _OpenState = Initial;
    OpenLogManagerFSM(STATUS_SUCCESS);
}


ktl::StatusCode
KtlLogManagerUser::StartOpenLogManager(  
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride
    )
{
    ktl::StatusCode status;
    
    status = StartOpen(ParentAsync,
                       OpenCallbackPtr,
                       GlobalContextOverride);
    
    return(status);
}


#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::OpenLogManagerAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride
    )
{
    ktl::kservice::OpenAwaiter::SPtr awaiter;
    ktl::StatusCode status = ktl::kservice::OpenAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        ParentAsync,
        GlobalContextOverride);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif


ktl::StatusCode
KtlLogManagerUser::StartCloseLogManager(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
    )
{
    ktl::StatusCode status;
    
    status = StartClose(ParentAsync,
                        CloseCallbackPtr);

    return(status);
}


#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::CloseLogManagerAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync
    )
{
    ktl::kservice::CloseAwaiter::SPtr awaiter;
    ktl::StatusCode status = ktl::kservice::CloseAwaiter::Create(
        GetThisAllocator(),
        GetThisAllocationTag(),
        *this,
        awaiter,
        ParentAsync,
        nullptr);

    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    status = co_await *awaiter;
    co_return status;
}
#endif
                

//
// CreateLogContainer
//
void
KtlLogManagerUser::AsyncCreateLogContainerUser::OnCompleted(
    )
{
    _LogContainer = nullptr;
    _Path = nullptr;
}

void
KtlLogManagerUser::AsyncCreateLogContainerUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _LogManager->ReleaseActivities();
    Complete(Status);
}

void
KtlLogManagerUser::AsyncCreateLogContainerUser::LogContainerCreated(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    std::uint64_t objectId;

    _LogManager->ReleaseActivities();
    
    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadObject(RequestMarshaller::LogContainer,
                                         objectId);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        _LogContainer->SetObjectId(objectId);
        
        (*_ResultLogContainerPtr) = std::move(reinterpret_cast<KtlLogContainer::SPtr&>(_LogContainer));
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogManagerUser::AsyncCreateLogContainerUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    if (!_LogManager->TryAcquireActivities())
    {
        status = K_STATUS_SHUTDOWN_PENDING;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Ensure path name is not too long
    //
    if (_Path != nullptr)
    {
        if (_Path->Length() > KtlLogManager::MaxPathnameLengthInChar-1)
        {
            status = STATUS_INVALID_PARAMETER;
            KTraceFailedAsyncRequest(status, this, _Path->Length(), KtlLogManager::MaxPathnameLengthInChar-1);
            DoComplete(status);
            return;
        }
    }

    _LogContainer = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogContainerUser(_LogContainerId,
                                                                                 *(_LogManager->_DeviceHandle)
                                                                                 );
    if (! _LogContainer)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        DoComplete(status);
        return;
    }
    
    status = _LogContainer->Status();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }



    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogManagerObject    CreateLogContainer,
    //                                           DiskId, Path
    //                                           LogContainerId,
    //                                           LogSize,
    //                                           MaximumRecordSize,
    //                                           MaximumNumberStreams,
    //                                           Flags
    //
    // <-                                      LogContainerObject

    RequestMarshallerUser::REQUEST_BUFFER* requestBuffer;
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogManager->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogManager->GetObjectId(),
                                                    RequestMarshaller::CreateLogContainer);
    if (! ktl::status::succeeded(status))
    {
        _LogContainer = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);

    status = _Marshaller->WriteGuid(_DiskId);
                                   
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);

    status = _Marshaller->WriteString(_Path);
                                   
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);    

    status = _Marshaller->WriteKtlLogContainerId(_LogContainerId);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);

    status = _Marshaller->WriteData<std::int64_t>(_LogSize);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);

    status = _Marshaller->WriteData<std::uint32_t>(_MaximumNumberStreams);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);

    status = _Marshaller->WriteData<std::uint32_t>(_MaximumRecordSize);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);

    status = _Marshaller->WriteData<std::uint32_t>(_Flags);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);

    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerUser::AsyncCreateLogContainerUser::LogContainerCreated);
    _DevIoCtl->StartDeviceIoControl(_LogManager->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogManagerUser::AsyncCreateLogContainerUser::StartCreateLogContainer(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = 0;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerUser::AsyncCreateLogContainerUser::StartCreateLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    
    _Path = &Path;
    _DiskId = nullGUID;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = 0;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerUser::AsyncCreateLogContainerUser::StartCreateLogContainer(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerUser::AsyncCreateLogContainerUser::StartCreateLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    
    _Path = &Path;
    _DiskId = nullGUID;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::AsyncCreateLogContainerUser::CreateLogContainerAsync(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = 0;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}

ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::AsyncCreateLogContainerUser::CreateLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    opensf::guid nullGUID = { 0 };

    _Path = &Path;
    _DiskId = nullGUID;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = 0;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}

ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::AsyncCreateLogContainerUser::CreateLogContainerAsync(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}

ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::AsyncCreateLogContainerUser::CreateLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ KtlLogContainerId const& LogContainerId,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaximumNumberStreams,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);
    
    opensf::guid nullGUID = { 0 };

    _Path = &Path;
    _DiskId = nullGUID;
    _LogContainerId = LogContainerId;
    _LogSize = LogSize;
    _MaximumRecordSize = MaximumRecordSize;
    _MaximumNumberStreams = MaximumNumberStreams;
    _Flags = Flags;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogManagerUser::AsyncCreateLogContainerUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogManagerUser::AsyncCreateLogContainerUser::AsyncCreateLogContainerUser()
{
}

KtlLogManagerUser::AsyncCreateLogContainerUser::~AsyncCreateLogContainerUser()
{
}

ktl::StatusCode
KtlLogManagerUser::CreateAsyncCreateLogContainerContext(
    /* [out] */ AsyncCreateLogContainer::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerUser::AsyncCreateLogContainerUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCreateLogContainerUser();
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;
    
    status = RequestMarshallerUser::Create(context->_Marshaller,
                                          GetThisAllocator(),
                                          GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = DevIoControlUser::Create(context->_DevIoCtl,
                                      GetThisAllocator(),
                                      GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}

//
// Open log container
//
void
KtlLogManagerUser::AsyncOpenLogContainerUser::OnCompleted(
    )
{
    _LogContainer = nullptr;
    _Path = nullptr;
}

void
KtlLogManagerUser::AsyncOpenLogContainerUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _LogManager->ReleaseActivities();
    Complete(Status);
}

void
KtlLogManagerUser::AsyncOpenLogContainerUser::OpenLogContainerCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    std::uint64_t objectId;

    _LogManager->ReleaseActivities();
    
    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadObject(RequestMarshaller::LogContainer,
                                         objectId);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
        
        _LogContainer->SetObjectId(objectId);

        (*_ResultLogContainerPtr) = std::move(reinterpret_cast<KtlLogContainer::SPtr&>(_LogContainer));
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogManagerUser::AsyncOpenLogContainerUser::OnStart(
    )
{
    ktl::StatusCode status;
    RequestMarshallerUser::REQUEST_BUFFER* requestBuffer;
    
    if (!_LogManager->TryAcquireActivities())
    {
        status = K_STATUS_SHUTDOWN_PENDING;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

                
    //
    // Ensure path name is not too long
    //
    if (_Path != nullptr)
    {
        if (_Path->Length() > KtlLogManager::MaxPathnameLengthInChar-1)
        {
            status = STATUS_INVALID_PARAMETER;
            KTraceFailedAsyncRequest(status, this, _Path->Length(), KtlLogManager::MaxPathnameLengthInChar-1);
            KDbgPrintf("%s: pathname %ws is longer than the limit of %d characters",
                       __FUNCTION__, _Path.RawPtr(), KtlLogManager::MaxPathnameLengthInChar-1);
            DoComplete(status);
            return;
        }
    }

    _LogContainer = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogContainerUser(_LogContainerId,
                                                                                         *(_LogManager->_DeviceHandle));
    
    if (_LogContainer == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory(0, status, NULL, GetThisAllocationTag(), 0);
        DoComplete(status);
    }

    status = _LogContainer->Status();
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogManagerObject     OpenLogContainer, DiskId, Path LogContainerId
    //
    // <-                                      LogContainerObject    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogManager->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogManager->GetObjectId(),
                                                    RequestMarshaller::OpenLogContainer);
    
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);
    
    status = _Marshaller->WriteGuid(_DiskId);

    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);
    
    status = _Marshaller->WriteString(_Path);

    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);
    
    status = _Marshaller->WriteKtlLogContainerId(_LogContainerId);
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    requestBuffer = (RequestMarshallerUser::REQUEST_BUFFER*)_Marshaller->GetInKBuffer()->GetBuffer();   
    KInvariant(_LogManager->GetObjectId() == requestBuffer->ObjectTypeAndId.ObjectId);
    
    KAsyncContextBase::CompletionCallback completion(this,
                                                     &KtlLogManagerUser::AsyncOpenLogContainerUser::OpenLogContainerCompletion);
    
    _DevIoCtl->StartDeviceIoControl(_LogManager->_DeviceHandle,
        RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
        _Marshaller->GetInKBuffer(),
        _Marshaller->GetWriteSize(),
        _Marshaller->GetOutKBuffer(),
        _Marshaller->GetMaxOutBufferSize(),
        this,
        completion);
}


void
KtlLogManagerUser::AsyncOpenLogContainerUser::StartOpenLogContainer(
    /* [in] */ const KGuid& DiskId,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::AsyncOpenLogContainerUser::OpenLogContainerAsync(
    /* [in] */ const KGuid& DiskId,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [out] */ KtlLogContainer::SPtr& LogContainer
)
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogManagerUser::AsyncOpenLogContainerUser::StartOpenLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [out] */ KtlLogContainer::SPtr& LogContainer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    
    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::AsyncOpenLogContainerUser::OpenLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [out] */ KtlLogContainer::SPtr& LogContainer
)
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    opensf::guid nullGUID = { 0 };

    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;
    _ResultLogContainerPtr = &LogContainer;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogManagerUser::AsyncOpenLogContainerUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogManagerUser::AsyncOpenLogContainerUser::AsyncOpenLogContainerUser()
{
}

KtlLogManagerUser::AsyncOpenLogContainerUser::~AsyncOpenLogContainerUser()
{
}

ktl::StatusCode
KtlLogManagerUser::CreateAsyncOpenLogContainerContext(
    /* [out] */ AsyncOpenLogContainer::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerUser::AsyncOpenLogContainerUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncOpenLogContainerUser();
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;

    status = RequestMarshallerUser::Create(context->_Marshaller,
                                          GetThisAllocator(),
                                          GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = DevIoControlUser::Create(context->_DevIoCtl,
                                      GetThisAllocator(),
                                      GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}

//
// Delete log container
//
void
KtlLogManagerUser::AsyncDeleteLogContainerUser::OnCompleted(
    )
{
    _Path = nullptr;
}

void
KtlLogManagerUser::AsyncDeleteLogContainerUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _LogManager->ReleaseActivities();
    Complete(Status);
}

void
KtlLogManagerUser::AsyncDeleteLogContainerUser::LogContainerDeleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    _LogManager->ReleaseActivities();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogManagerUser::AsyncDeleteLogContainerUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    if (!_LogManager->TryAcquireActivities())
    {
        status = K_STATUS_SHUTDOWN_PENDING;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Ensure path name is not too long
    //
    if (_Path != nullptr)
    {
        if (_Path->Length() > KtlLogManager::MaxPathnameLengthInChar-1)
        {
            status = STATUS_INVALID_PARAMETER;
            KTraceFailedAsyncRequest(status, this, _Path->Length(), KtlLogManager::MaxPathnameLengthInChar-1);
            DoComplete(status);
            return;
        }
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogManagerObject     DeleteLogContainer, DiskId, Path, LogContainerId, LogSize
    //
    // <-                                      
        
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogManager->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogManager->GetObjectId(),
                                                    RequestMarshaller::DeleteLogContainer);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteGuid(_DiskId);
                                   
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteString(_Path);
                                   
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteKtlLogContainerId(_LogContainerId);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerUser::AsyncDeleteLogContainerUser::LogContainerDeleted);
    _DevIoCtl->StartDeviceIoControl(_LogManager->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
    
}

void
KtlLogManagerUser::AsyncDeleteLogContainerUser::StartDeleteLogContainer(
    /* [in] */ const KGuid& DiskId,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _Path = nullptr;
    _LogContainerId = LogContainerId;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerUser::AsyncDeleteLogContainerUser::StartDeleteLogContainer(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    opensf::guid nullGUID = { 0 };
    
    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogManagerUser::AsyncDeleteLogContainerUser::DeleteLogContainerAsync(
    /* [in] */ KString const & Path,
    /* [in] */ const KtlLogContainerId& LogContainerId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext)
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    opensf::guid nullGUID = { 0 };

    _DiskId = nullGUID;
    _Path = &Path;
    _LogContainerId = LogContainerId;

    status = co_await awaiter;
    co_return status;
}
#endif  

void
KtlLogManagerUser::AsyncDeleteLogContainerUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogManagerUser::AsyncDeleteLogContainerUser::AsyncDeleteLogContainerUser()
{
}

KtlLogManagerUser::AsyncDeleteLogContainerUser::~AsyncDeleteLogContainerUser()
{
}

ktl::StatusCode
KtlLogManagerUser::CreateAsyncDeleteLogContainerContext(
    /* [out] */ AsyncDeleteLogContainer::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerUser::AsyncDeleteLogContainerUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncDeleteLogContainerUser();
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;
    
    status = RequestMarshallerUser::Create(context->_Marshaller,
                                          GetThisAllocator(),
                                          GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = DevIoControlUser::Create(context->_DevIoCtl,
                                      GetThisAllocator(),
                                      GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}


//
// Enumerate log containers
//
void
KtlLogManagerUser::AsyncEnumerateLogContainersUser::OnCompleted(
    )
{
}

void
KtlLogManagerUser::AsyncEnumerateLogContainersUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _LogManager->ReleaseActivities();
    Complete(Status);
}

void
KtlLogManagerUser::AsyncEnumerateLogContainersUser::LogContainersEnumerated(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    _LogManager->ReleaseActivities();

    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadKtlLogContainerIdArray(*_LogIdArray);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
        
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogManagerUser::AsyncEnumerateLogContainersUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    if (!_LogManager->TryAcquireActivities())
    {
        status = K_STATUS_SHUTDOWN_PENDING;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogManagerObject     EnumerateLogContainers, DiskId
    //
    // <-                                      LogIdArray
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogManager->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogManager->GetObjectId(),
                                                    RequestMarshaller::EnumerateLogContainers);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteGuid(_DiskId);
                                   
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    _DevIoCtl->SetRetryCount(1);
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerUser::AsyncEnumerateLogContainersUser::LogContainersEnumerated);
    _DevIoCtl->StartDeviceIoControl(_LogManager->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
    
}

void
KtlLogManagerUser::AsyncEnumerateLogContainersUser::StartEnumerateLogContainers(
    /* [in] */ const KGuid& DiskId,
    /* [out] */ KArray<KtlLogContainerId>& LogIdArray,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _DiskId = DiskId;
    _LogIdArray = &LogIdArray;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogManagerUser::AsyncEnumerateLogContainersUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogManagerUser::AsyncEnumerateLogContainersUser::AsyncEnumerateLogContainersUser()
{
}

KtlLogManagerUser::AsyncEnumerateLogContainersUser::~AsyncEnumerateLogContainersUser()
{
}

ktl::StatusCode
KtlLogManagerUser::CreateAsyncEnumerateLogContainersContext(
    /* [out] */ AsyncEnumerateLogContainers::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerUser::AsyncEnumerateLogContainersUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncEnumerateLogContainersUser();
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogManager = this;
    
    status = RequestMarshallerUser::Create(context->_Marshaller,
                                          GetThisAllocator(),
                                          GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = DevIoControlUser::Create(context->_DevIoCtl,
                                      GetThisAllocator(),
                                      GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS);
}

//
// Configure
//
void
KtlLogManagerUser::AsyncConfigureContextUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _InBuffer = nullptr;
    
    _LogManager->ReleaseActivities();
    Complete(Status);
}

void
KtlLogManagerUser::AsyncConfigureContextUser::ConfigureCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;

    status = Async.Status();

    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;             
        }

        status = _Marshaller->ReadData<std::uint32_t>(*_Result);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;
        }
        
        status = _Marshaller->ReadKBuffer(*_OutBuffer);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;
        }
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    DoComplete(status);
}

void
KtlLogManagerUser::AsyncConfigureContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    if (!_LogManager->TryAcquireActivities())
    {
        status = K_STATUS_SHUTDOWN_PENDING;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    if (! _InBuffer)
    {
        //
        // If user didn't pass an input buffer then build an empty one
        //
        status = KBuffer::Create(0, _InBuffer, GetThisAllocator());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;
        }
    }
    
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogManagerObject    ConfigureLogManager, Configure Code, InBuffer
    //
    // <-                                     Result, OutBuffer
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogManager->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogManager->GetObjectId(),
                                                    RequestMarshaller::ConfigureLogManager);
    status = _Marshaller->WriteData<std::uint32_t>(_Code);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteKBuffer(_InBuffer);
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
        
    _DevIoCtl->SetRetryCount(1);
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogManagerUser::AsyncConfigureContextUser::ConfigureCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogManager->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
}

void
KtlLogManagerUser::AsyncConfigureContextUser::StartConfigure(
    /* [in] */ std::uint32_t Code,
    /* [in][optional] */ KBuffer* const InBuffer,
    /* [out] */ std::uint32_t& Result,
    /* [out] */ KBuffer::SPtr& OutBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Code = Code;
    _InBuffer = InBuffer;
    _Result = &Result;
    _OutBuffer = &OutBuffer;
    *_OutBuffer = nullptr;
        
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogManagerUser::AsyncConfigureContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
    _OutBuffer = NULL;
}


KtlLogManagerUser::AsyncConfigureContextUser::AsyncConfigureContextUser()
{
}

KtlLogManagerUser::AsyncConfigureContextUser::~AsyncConfigureContextUser()
{
}

ktl::StatusCode
KtlLogManagerUser::CreateAsyncConfigureContext(
    /* [out] */ AsyncConfigureContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogManagerUser::AsyncConfigureContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncConfigureContextUser();
    if (! context)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, nullptr, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    status = RequestMarshallerUser::Create(context->_Marshaller,
                                          GetThisAllocator(),
                                          GetThisAllocationTag(),
                                          RequestMarshallerUser::_InitialInBufferSize +
                                          sizeof(KtlLogManager::SharedLogContainerSettings));
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = DevIoControlUser::Create(context->_DevIoCtl,
                                      GetThisAllocator(),
                                      GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
        
    context->_LogManager = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}
