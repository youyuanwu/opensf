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
// KtlLogContainer Implementation
//
//************************************************************************************


KtlLogContainerUser::KtlLogContainerUser(
    /* [in] */ KtlLogContainerId LogContainerId,
    /* [in] */ OpenCloseDriver& DeviceHandle
    )
{
    ktl::StatusCode status;
    
    SetObjectId(0);
    
    //
    // Allocate resources needed
    //
    status = DevIoControlUser::Create(_DevIoCtl,
                                      GetThisAllocator(),
                                      GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    status = RequestMarshallerUser::Create(_Marshaller,
                                           GetThisAllocator(),
                                           GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }

    _IsClosed = false;
    _DeviceHandle = &DeviceHandle;
    _LogContainerId = LogContainerId;
}

#if UINTPTR_MAX == UINT64_MAX
void
KtlLogContainerUser::DeleteObjectCompletion(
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

KtlLogContainerUser::~KtlLogContainerUser()
{
    ktl::StatusCode status;
    std::uint64_t objectId;

    if (! _IsClosed)
    {
        objectId = GetObjectId();
        if (objectId == 0)
        {
            return;
        }

        status = _Marshaller->InitializeForDeleteObject(RequestMarshaller::LogContainer,
                                                        GetObjectId());
        if (! ktl::status::succeeded(status))
        {
            return;             
        }

        _DevIoCtl->Reuse();
        
#if UINTPTR_MAX == UINT64_MAX
        KAsyncContextBase::CompletionCallback completion(&KtlLogContainerUser::DeleteObjectCompletion);
#endif
        _DevIoCtl->StartDeviceIoControl(_DeviceHandle,
                                        RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                        _Marshaller->GetInKBuffer(),
                                        _Marshaller->GetWriteSize(),
                                        nullptr,
                                        0,
                                        nullptr,    // ParentAsync
#if UINTPTR_MAX == UINT64_MAX
                                        completion);
#else
                                        nullptr);
#endif
    }
}

//
// IsFunctional()
//
bool KtlLogContainerUser::IsFunctional(
    )
{    
    // TODO: Implement this
    return(true);
}


//
// Create Log Stream
//
void
KtlLogContainerUser::AsyncCreateLogStreamContextUser::OnCompleted(
    )
{
    _SecurityDescriptor = nullptr;
    _Path = nullptr;
    _LogStreamAlias = nullptr;
}

void
KtlLogContainerUser::AsyncCreateLogStreamContextUser::LogStreamCreated(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    std::uint64_t objectId;
    std::uint32_t coreLoggerMetadataOverhead;

    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadObject(RequestMarshaller::LogStream,
                                         objectId);
        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadData<std::uint32_t>(coreLoggerMetadataOverhead);

        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _LogStream->_InstrumentedComponent->SetComponentName(L"UserWrite", _LogStreamId.Get());
        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
		
        _LogStream->SetObjectId(objectId);
        _LogStream->_LogStreamId = _LogStreamId;
        
        _LogStream->_InstrumentedComponent->SetReportFrequency(KInstrumentedComponent::DefaultReportFrequency);
        
        _LogStream->_CoreLoggerMetadataOverhead = coreLoggerMetadataOverhead;
        
        (*_ResultLogStreamPtr) = std::move(reinterpret_cast<KtlLogStream::SPtr&>(_LogStream));
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogContainerUser::AsyncCreateLogStreamContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    opensf::guid guidNull = { 0 };

    //
    // Validate log stream id is not null
    //
    if (_LogStreamId.Get() == guidNull)
    {
        status = STATUS_INVALID_PARAMETER;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Validate the log stream type
    //
    if ((_LogStreamType != KtlLogInformation::KtlLogDefaultStreamType()) &&
        (_LogStreamType != KLogicalLogInformation::GetLogicalLogStreamType()))
    {
        status = STATUS_INVALID_PARAMETER;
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
            Complete(status);
            return;
        }
    }

    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    _LogStream = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogStreamUser((_LogContainer->_DeviceHandle));
    if (_LogStream == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        Complete(status);
        return;
    }
    
    status = _LogStream->Status();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     CreateLogStream,  LogStreamId,  
    //                                                             MaximumMetaDataLength, MaximumStreamSize, MaximumRecordSize
    //                                                             LogStreamAlias, Path, SecurityDescriptor
    //
    // <-                                      LogStreamObject, CoreLoggerMetadataOverhead
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::CreateLogStream);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKtlLogStreamId(_LogStreamId);
                                   
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKtlLogStreamType(_LogStreamType);
                                   
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_MaximumMetaDataLength);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_MaximumStreamSize);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_MaximumRecordSize);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_Flags);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteString(_LogStreamAlias);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteString(_Path);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKBuffer(_SecurityDescriptor);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncCreateLogStreamContextUser::LogStreamCreated);
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogContainerUser::AsyncCreateLogStreamContextUser::StartCreateLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;
    _LogStreamType = KtlLogInformation::KtlLogDefaultStreamType();
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;   
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = 0;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogContainerUser::AsyncCreateLogStreamContextUser::StartCreateLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in] */ const KtlLogStreamType& LogStreamType,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;   
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = 0;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

void
KtlLogContainerUser::AsyncCreateLogStreamContextUser::StartCreateLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in] */ const KtlLogStreamType& LogStreamType,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;   
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = Flags;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncCreateLogStreamContextUser::CreateLogStreamAsync(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in] */ const KtlLogStreamType& LogStreamType,
    /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
    /* [in][optional] */ const KString::CSPtr& Path,
    /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
    /* [in] */ std::uint32_t MaximumMetaDataLength,
    /* [in] */ std::int64_t MaximumStreamSize,
    /* [in] */ std::uint32_t MaximumRecordSize,
    /* [in] */ std::uint32_t Flags,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
)
{
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _LogStreamAlias = LogStreamAlias;
    _Path = Path;
    _SecurityDescriptor = SecurityDescriptor;
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _MaximumStreamSize = MaximumStreamSize;
    _MaximumRecordSize = MaximumRecordSize;
    _Flags = Flags;
    _ResultLogStreamPtr = &LogStream;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncCreateLogStreamContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncCreateLogStreamContextUser::AsyncCreateLogStreamContextUser()
{
}

KtlLogContainerUser::AsyncCreateLogStreamContextUser::~AsyncCreateLogStreamContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncCreateLogStreamContext(
    /* [out] */ AsyncCreateLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncCreateLogStreamContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCreateLogStreamContextUser();
    if (context == nullptr)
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

    context->_LogContainer = this;
    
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
// Delete log stream
//
void
KtlLogContainerUser::AsyncDeleteLogStreamContextUser::LogStreamDeleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }
    
    Complete(status);   
}

void
KtlLogContainerUser::AsyncDeleteLogStreamContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     DeleteLogStream, LogStreamId
    //
    // <-                                      
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::DeleteLogStream);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKtlLogStreamId(_LogStreamId);
                                   
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncDeleteLogStreamContextUser::LogStreamDeleted);
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogContainerUser::AsyncDeleteLogStreamContextUser::StartDeleteLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncDeleteLogStreamContextUser::DeleteLogStreamAsync(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _LogStreamId = LogStreamId;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncDeleteLogStreamContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncDeleteLogStreamContextUser::AsyncDeleteLogStreamContextUser()
{
}

KtlLogContainerUser::AsyncDeleteLogStreamContextUser::~AsyncDeleteLogStreamContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncDeleteLogStreamContext(
    /* [out] */ AsyncDeleteLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncDeleteLogStreamContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncDeleteLogStreamContextUser();
    if (context == nullptr)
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
    
    context->_LogContainer = this;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// Open log stream
//
void
KtlLogContainerUser::AsyncOpenLogStreamContextUser::LogStreamOpened(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    std::uint32_t maximumMetaDataLength = 0;
    std::uint64_t objectId;
    std::uint32_t coreLoggerMetadataOverhead;

    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadObject(RequestMarshaller::LogStream,
                                         objectId);
        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadData<std::uint32_t>(maximumMetaDataLength);

        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadData<std::uint32_t>(coreLoggerMetadataOverhead);

        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _LogStream->_InstrumentedComponent->SetComponentName(L"UserWrite", _LogStreamId.Get());
        if (! ktl::status::succeeded(status))
        {
            _LogStream = nullptr;
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
		
        _LogStream->SetObjectId(objectId);
        
        _LogStream->_LogStreamId = _LogStreamId;

        _LogStream->_InstrumentedComponent->SetReportFrequency(KInstrumentedComponent::DefaultReportFrequency);
        
        *_MaximumMetaDataLength = maximumMetaDataLength;
        _LogStream->_CoreLoggerMetadataOverhead = coreLoggerMetadataOverhead;
        (*_ResultLogStreamPtr) = std::move(reinterpret_cast<KtlLogStream::SPtr&>(_LogStream));
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);   
}

void
KtlLogContainerUser::AsyncOpenLogStreamContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    _LogStream = _new(GetThisAllocationTag(), GetThisAllocator()) KtlLogStreamUser((_LogContainer->_DeviceHandle));
    if (_LogStream == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        Complete(status);
        return;
    }
    
    status = _LogStream->Status();
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }   

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     OpenLogStream, LogStreamId
    //
    // <-                                      LogStreamObject, MaximumMetaDataLength, CoreLoggerMetadataOverhead
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::OpenLogStream);
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKtlLogStreamId(_LogStreamId);
                                   
    if (! ktl::status::succeeded(status))
    {
        _LogStream = nullptr;
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncOpenLogStreamContextUser::LogStreamOpened);
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogContainerUser::AsyncOpenLogStreamContextUser::StartOpenLogStream(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [out] */ std::uint32_t* MaximumMetaDataLength,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _LogStreamId = LogStreamId;
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _ResultLogStreamPtr = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncOpenLogStreamContextUser::OpenLogStreamAsync(
    /* [in] */ const KtlLogStreamId& LogStreamId,
    /* [out] */ std::uint32_t* MaximumMetaDataLength,
    /* [out] */ KtlLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _LogStreamId = LogStreamId;
    _MaximumMetaDataLength = MaximumMetaDataLength;
    _ResultLogStreamPtr = &LogStream;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncOpenLogStreamContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncOpenLogStreamContextUser::AsyncOpenLogStreamContextUser()
{
}

KtlLogContainerUser::AsyncOpenLogStreamContextUser::~AsyncOpenLogStreamContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncOpenLogStreamContext(
    /* [out] */ AsyncOpenLogStreamContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncOpenLogStreamContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncOpenLogStreamContextUser();
    if (context == nullptr)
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

    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// assign alias
//
void
KtlLogContainerUser::AsyncAssignAliasContextUser::AliasAssigned(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }   

    Complete(status);   
}

void
KtlLogContainerUser::AsyncAssignAliasContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     AssignAlias, LogStreamId, LogStreamAlias
    //
    // <-                                      
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::AssignAlias);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKtlLogStreamId(_LogStreamId);
                                   
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteString(_Alias);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncAssignAliasContextUser::AliasAssigned); 
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogContainerUser::AsyncAssignAliasContextUser::StartAssignAlias(
    /* [in] */ KString::CSPtr& Alias,
    /* [in] */ KtlLogStreamId LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{    
    _LogStreamId = LogStreamId;
    _Alias = Alias;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncAssignAliasContextUser::AssignAliasAsync(
    /* [in] */ KString::CSPtr& Alias,
    /* [in] */ KtlLogStreamId LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{    
    _LogStreamId = LogStreamId;
    _Alias = Alias;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncAssignAliasContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncAssignAliasContextUser::AsyncAssignAliasContextUser()
{
}

KtlLogContainerUser::AsyncAssignAliasContextUser::~AsyncAssignAliasContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncAssignAliasContext(
    /* [out] */ AsyncAssignAliasContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncAssignAliasContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncAssignAliasContextUser();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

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
            
    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// Remove alias
//
void
KtlLogContainerUser::AsyncRemoveAliasContextUser::AliasRemoved(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }   

    Complete(status);   
}

void
KtlLogContainerUser::AsyncRemoveAliasContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     RemoveAlias, LogStreamAlias
    //
    // <-                                      
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::RemoveAlias);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
        
    status = _Marshaller->WriteString(_Alias);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncRemoveAliasContextUser::AliasRemoved);
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                        
}

void
KtlLogContainerUser::AsyncRemoveAliasContextUser::StartRemoveAlias(
    /* [in] */ KString::CSPtr& Alias,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Alias = Alias;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncRemoveAliasContextUser::RemoveAliasAsync(
    /* [in] */ KString::CSPtr& Alias,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{    
    _Alias = Alias;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncRemoveAliasContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncRemoveAliasContextUser::AsyncRemoveAliasContextUser()
{
}

KtlLogContainerUser::AsyncRemoveAliasContextUser::~AsyncRemoveAliasContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncRemoveAliasContext(
    /* [out] */ AsyncRemoveAliasContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncRemoveAliasContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncRemoveAliasContextUser();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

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

    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Resolve alias
//
void
KtlLogContainerUser::AsyncResolveAliasContextUser::AliasResolved(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    _Alias = nullptr;
    
    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
        
        status = _Marshaller->ReadKtlLogStreamId(*_LogStreamId);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }       
    } else {
        if (status == STATUS_NOT_FOUND)
        {
            KDbgCheckpointWDataInformational(0,
                                "AsyncResolveAlias", status, (std::uint64_t)this, 0, 0, 0);
        } else {
            KTraceFailedAsyncRequest(status, this, 0, 0);
        }
    }
    
    Complete(status);   
}

void
KtlLogContainerUser::AsyncResolveAliasContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     ResolveAlias, Alias
    //
    // <-                                      LogStreamId
        
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::ResolveAlias);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
        
    status = _Marshaller->WriteString(_Alias);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncResolveAliasContextUser::AliasResolved);
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
    
}

void
KtlLogContainerUser::AsyncResolveAliasContextUser::StartResolveAlias(
    /* [in] */ KString::CSPtr & Alias,
    /* [out] */ KtlLogStreamId* LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _Alias = Alias;
    _LogStreamId = LogStreamId;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncResolveAliasContextUser::ResolveAliasAsync(
    /* [in] */ KString::CSPtr & Alias,
    /* [out] */ KtlLogStreamId* LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{    
    _Alias = Alias;
    _LogStreamId = LogStreamId;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncResolveAliasContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncResolveAliasContextUser::AsyncResolveAliasContextUser()
{
}

KtlLogContainerUser::AsyncResolveAliasContextUser::~AsyncResolveAliasContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncResolveAliasContext(
    /* [out] */ AsyncResolveAliasContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncResolveAliasContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncResolveAliasContextUser();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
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

    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
//
// EnumerateStreams
//
void
KtlLogContainerUser::AsyncEnumerateStreamsContextUser::StreamsEnumerated(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
        
        status = _Marshaller->ReadKtlLogStreamIdArray(*_LogStreamIdArray);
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
KtlLogContainerUser::AsyncEnumerateStreamsContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     EnumerateStreams
    //
    // <-                                      LogStreamIdArray
        
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::EnumerateStreams);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
        
    _DevIoCtl->SetRetryCount(1);
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncEnumerateStreamsContextUser::StreamsEnumerated);
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
    
}

void
KtlLogContainerUser::AsyncEnumerateStreamsContextUser::StartEnumerateStreams(
    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _LogStreamIdArray = &LogStreamIds;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncEnumerateStreamsContextUser::EnumerateStreamsAsync(
    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _LogStreamIdArray = &LogStreamIds;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncEnumerateStreamsContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncEnumerateStreamsContextUser::AsyncEnumerateStreamsContextUser()
{
}

KtlLogContainerUser::AsyncEnumerateStreamsContextUser::~AsyncEnumerateStreamsContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncEnumerateStreamsContext(
    /* [out] */ AsyncEnumerateStreamsContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncEnumerateStreamsContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncEnumerateStreamsContextUser();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, NULL, GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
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

    context->_LogContainer = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// Close
//
ktl::StatusCode
KtlLogContainerUser::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
)
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncCloseContextUser::SPtr closeContext;

    status = CreateAsyncCloseContext(closeContext);
    if (ktl::status::succeeded(status))
    {
        closeContext->StartClose(ParentAsyncContext,
                                 CloseCallbackPtr);
    }
    
    return(status);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::CloseAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncCloseContextUser::SPtr closeContext;

    status = CreateAsyncCloseContext(closeContext);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }

    co_return co_await closeContext->CloseAsync(ParentAsyncContext);
}
#endif

void
KtlLogContainerUser::AsyncCloseContextUser::OnCompleted(
    )
{
    if (_CloseCallbackPtr)
    {
        _CloseCallbackPtr(_ParentAsyncContext,
            *up_cast<KtlLogContainer, KtlLogContainerUser>(_LogContainer),
            Status());
    }
}

void
KtlLogContainerUser::AsyncCloseContextUser::CloseCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    } else {
        _LogContainer->_IsClosed = true;
    }
    
    Complete(status);   
}

void
KtlLogContainerUser::AsyncCloseContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogContainer->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogContainerObject     CloseConatainer
    //
    // <-                                          
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogContainer->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogContainer->GetObjectId(),
                                                    RequestMarshaller::CloseContainer);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogContainerUser::AsyncCloseContextUser::CloseCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogContainer->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogContainerUser::AsyncCloseContextUser::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
    )
{
    _CloseCallbackPtr = CloseCallbackPtr;
    _ParentAsyncContext = ParentAsyncContext;
    Start(ParentAsyncContext, nullptr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogContainerUser::AsyncCloseContextUser::CloseAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _ParentAsyncContext = ParentAsyncContext;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogContainerUser::AsyncCloseContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

KtlLogContainerUser::AsyncCloseContextUser::AsyncCloseContextUser()
{
}

KtlLogContainerUser::AsyncCloseContextUser::~AsyncCloseContextUser()
{
}

ktl::StatusCode
KtlLogContainerUser::CreateAsyncCloseContext(
    /* [out] */ AsyncCloseContextUser::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogContainerUser::AsyncCloseContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCloseContextUser();
    if (context == nullptr)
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
    
    context->_LogContainer = this;

    Context = std::move(context);
    
    return(STATUS_SUCCESS); 
}
