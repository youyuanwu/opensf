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
// KtlLogStream Implementation
//
//************************************************************************************
KtlLogStreamUser::KtlLogStreamUser(
    /* [in] */ OpenCloseDriver::SPtr DeviceHandle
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

	status = KInstrumentedComponent::Create(_InstrumentedComponent, GetThisAllocator(), GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
	
    _DeviceHandle = DeviceHandle;
    
    _PreAllocDataSize = RequestMarshaller::DefaultPreAllocDataSize;
    _PreAllocRecordMetadataSize = RequestMarshaller::DefaultPreAllocRecordMetadataSize;
    _PreAllocMetadataSize = RequestMarshaller::DefaultPreAllocMetadataSize;

    _ReservationSpaceHeld = 0;

    _IsClosed = false;
}

#if UINTPTR_MAX == UINT64_MAX
void
KtlLogStreamUser::DeleteObjectCompletion(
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
   
KtlLogStreamUser::~KtlLogStreamUser()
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

        status = _Marshaller->InitializeForDeleteObject(RequestMarshaller::LogStream,
                                                        objectId);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, nullptr, 0, 0);          
            return;             
        }

        _DevIoCtl->Reuse();

#if UINTPTR_MAX == UINT64_MAX
        KAsyncContextBase::CompletionCallback completion(&KtlLogStreamUser::DeleteObjectCompletion);
#endif
        _DevIoCtl->StartDeviceIoControl(_DeviceHandle,
                                        RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                        _Marshaller->GetInKBuffer(),
                                        _Marshaller->GetWriteSize(),
                                        NULL,
                                        0,
                                        nullptr,
#if UINTPTR_MAX == UINT64_MAX
                                        completion);
#else
                                        nullptr);
#endif
    }
}

#ifdef UDRIVER
void* KtlLogStreamUser::GetKernelPointer()
{
    void* p;
    
    p = _DeviceHandle->GetKernelPointerFromObjectId(_ObjectId);
    
    return(p);
}
#endif

//
// Stream specific routines
//
void
KtlLogStreamUser::QueryLogStreamId(/* [out] */ KtlLogStreamId& LogStreamId
    )
{
    //
    // Returned cached value for log stream id
    //
    LogStreamId = _LogStreamId;
}


std::uint32_t KtlLogStreamUser::QueryReservedMetadataSize(
    )
{
    return(sizeof(KtlLogVerify::KtlMetadataHeader) + _CoreLoggerMetadataOverhead);
}

bool KtlLogStreamUser::IsFunctional(
    )
{
    return(true);
}

//
// Query Record Range async
//
void
KtlLogStreamUser::AsyncQueryRecordRangeContextUser::RecordRangeQueried(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    KtlLogAsn lowestAsn, highestAsn, logTruncationAsn;
    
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

        status = _Marshaller->ReadData<KtlLogAsn>(lowestAsn);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
        
        if (_LowestAsn)
        {
            *_LowestAsn = lowestAsn;
        }
        
        status = _Marshaller->ReadData<KtlLogAsn>(highestAsn);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
        
        if (_HighestAsn)
        {
            *_HighestAsn = highestAsn;
        }
        
        status = _Marshaller->ReadData<KtlLogAsn>(logTruncationAsn);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }
        
        if (_LogTruncationAsn)
        {
            *_LogTruncationAsn = logTruncationAsn;
        }
        
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogStreamUser::AsyncQueryRecordRangeContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     QueryRecordRange
    //
    // <-                                     LowestAsn, HighestAsn, TruncationAsn        
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::QueryRecordRange);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncQueryRecordRangeContextUser::RecordRangeQueried);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);
}

void
KtlLogStreamUser::AsyncQueryRecordRangeContextUser::StartQueryRecordRange(
    /* [out][optional] */ KtlLogAsn* const LowestAsn,
    /* [out][optional] */ KtlLogAsn* const HighestAsn,
    /* [out][optional] */ KtlLogAsn* const LogTruncationAsn,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _LowestAsn = LowestAsn;
    _HighestAsn = HighestAsn;
    _LogTruncationAsn = LogTruncationAsn;

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncQueryRecordRangeContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncQueryRecordRangeContextUser::AsyncQueryRecordRangeContextUser()
{
}

KtlLogStreamUser::AsyncQueryRecordRangeContextUser::~AsyncQueryRecordRangeContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncQueryRecordRangeContext(
    /* [out] */ AsyncQueryRecordRangeContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncQueryRecordRangeContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordRangeContextUser();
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

    context->_LogStream = this;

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
// Query Record async
//
void
KtlLogStreamUser::AsyncQueryRecordContextUser::QueryRecordCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    std::uint64_t version = 0;
#ifdef USE_RVDLOGGER_OBJECTS
    RvdLogStream::RecordDisposition disposition;
#else
    KtlLogStream::RecordDisposition disposition;
#endif
    std::uint32_t ioBufferSize = 0;
    std::uint64_t debugInfo = 0;
        
    if (ktl::status::succeeded(status))
    {
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        status = _Marshaller->ReadData<std::uint64_t>(version);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        if (_Version)
        {
            *_Version = version;
        }       

        status = _Marshaller->ReadRecordDisposition(disposition);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }       

        if (_Disposition)
        {
            *_Disposition =  disposition;
        }
        
        status = _Marshaller->ReadData<std::uint32_t>(ioBufferSize);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        if (_IoBufferSize)
        {
            *_IoBufferSize = ioBufferSize;
        }
        
        status = _Marshaller->ReadData<std::uint64_t>(debugInfo);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            Complete(status);
            return;             
        }

        if (_DebugInfo)
        {
            *_DebugInfo = debugInfo;
        }

    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogStreamUser::AsyncQueryRecordContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     QueryRecord, Asn
    //
    // <-                                     Version, Disposition, IoBufferSize, DebugInfo
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::QueryRecord);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _Marshaller->WriteData(_RecordAsn);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncQueryRecordContextUser::QueryRecordCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogStreamUser::AsyncQueryRecordContextUser::StartQueryRecord(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
#ifdef USE_RVDLOGGER_OBJECTS
    /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
#else
    /* [out][optional] */ KtlLogStream::RecordDisposition* const Disposition,
#endif
    /* [out][optional] */ std::uint32_t* const IoBufferSize,
    /* [out][optional] */ std::uint64_t* const DebugInfo,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _RecordAsn = RecordAsn;
    _Version =  Version;
    _Disposition = Disposition;
    _IoBufferSize =  IoBufferSize;
    _DebugInfo =  DebugInfo;

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncQueryRecordContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncQueryRecordContextUser::AsyncQueryRecordContextUser()
{
}

KtlLogStreamUser::AsyncQueryRecordContextUser::~AsyncQueryRecordContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncQueryRecordContext(/* [out] */ AsyncQueryRecordContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncQueryRecordContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordContextUser();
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

    context->_LogStream = this;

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
// Query Records async
//
void
KtlLogStreamUser::AsyncQueryRecordsContextUser::QueryRecordsCompleted(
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

        status = _Marshaller->ReadRecordMetadataArray(*_ResultsArray);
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
KtlLogStreamUser::AsyncQueryRecordsContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     QueryRecords, LowestAsn. HighestAsn
    //
    // <-                                     RecordArray
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::QueryRecords);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _Marshaller->WriteData(_LowestAsn);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_HighestAsn);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // This may require a retry if there are many records
    //
    _DevIoCtl->SetRetryCount(4);
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncQueryRecordsContextUser::QueryRecordsCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogStreamUser::AsyncQueryRecordsContextUser::StartQueryRecords(
    /* [in] */ KtlLogAsn LowestAsn,
    /* [in] */ KtlLogAsn HighestAsn,
#ifdef USE_RVDLOGGER_OBJECTS
    /* [in] */ KArray<RvdLogStream::RecordMetadata>& ResultsArray,
#else
    /* [in] */ KArray<RecordMetadata>& ResultsArray,
#endif
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _LowestAsn = LowestAsn;
    _HighestAsn = HighestAsn;
    _ResultsArray = &ResultsArray;     

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncQueryRecordsContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncQueryRecordsContextUser::AsyncQueryRecordsContextUser()
{
}

KtlLogStreamUser::AsyncQueryRecordsContextUser::~AsyncQueryRecordsContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncQueryRecordsContext(
    /* [out] */ AsyncQueryRecordsContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncQueryRecordsContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordsContextUser();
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

    context->_LogStream = this;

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

void
KtlLogStreamUser::AsyncWriteContextUser::WriteCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    KFinally([&status, this]
    {
        if (ktl::status::succeeded(status))
        {
            _InstrumentedOperation.EndOperation(_MetaDataBuffer->QuerySize() + _IoBuffer->QuerySize());
        }

        KDbgCheckpointWDataInformational(
            _LogStream->GetActivityId(),
            "UserWriteCompletion",
            status,
            (std::uint64_t)this,
            _RecordAsn.Get(),
            _Version,
            0);

        Complete(status);
    });

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        return;
    } 
		
    if (_MetaDataBuffer->QuerySize() > _LogStream->_PreAllocRecordMetadataSize)
    {
        _LogStream->_PreAllocRecordMetadataSize = _MetaDataBuffer->QuerySize();
    }

    if (_IoBuffer->QuerySize() > _LogStream->_PreAllocDataSize)
    {
        _LogStream->_PreAllocDataSize = _IoBuffer->QuerySize();
    }

    _LogStream->AdjustReservationSpace(-1 * _ReservationSpace);

    status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());

    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        return;
    }

    if (_LogSize != nullptr)
    {
        KAssert(_LogSpaceRemaining != nullptr);

        status = _Marshaller->ReadData<std::uint64_t>(*_LogSize);
        if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            return;
        }

        status = _Marshaller->ReadData<std::uint64_t>(*_LogSpaceRemaining);
        if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            return;
        }
    }
}

void
KtlLogStreamUser::AsyncWriteContextUser::OnStart(
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;

    KDbgCheckpointWDataInformational(_LogStream->GetActivityId(),
                        "UserWriteStart", status, (std::uint64_t)this, _RecordAsn.Get(), _Version, 0);
    
    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    //
    // If write uses reservation space, verify that reservation space is available
    //
    if (! _LogStream->IsReservationSpaceAvailable(_ReservationSpace))
    {
        status = K_STATUS_LOG_RESERVE_TOO_SMALL;
        KTraceFailedAsyncRequest(status, this, _ReservationSpace, _LogStream->_ReservationSpaceHeld);
        Complete(status);
        return;
    }


    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     Write, RecordAsn, Version, MetaDataLength, MetaDataBuffer, IoBuffer
    //
    // <-
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::WriteAndReturnLogUsage);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _Marshaller->WriteData(_RecordAsn);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_Version);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
        
    status = _Marshaller->WriteData(_MetaDataLength);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData<std::uint64_t>(_ReservationSpace);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKIoBuffer(*_MetaDataBuffer,
                                         true);             // Make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteKIoBuffer(*_IoBuffer,
                                         true);             // Make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncWriteContextUser::WriteCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
}

void
KtlLogStreamUser::AsyncWriteContextUser::StartWrite(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint32_t MetaDataLength,
    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
    /* [in] */ std::uint64_t ReservationSpace,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
	_InstrumentedOperation.BeginOperation();
	
    _RecordAsn = RecordAsn;
    _Version = Version;
    _MetaDataLength = MetaDataLength;
    _MetaDataBuffer = MetaDataBuffer;
    _IoBuffer = IoBuffer;
    _ReservationSpace = ReservationSpace;
    _LogSize = nullptr;
    _LogSpaceRemaining = nullptr;
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncWriteContextUser::StartWrite(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint32_t MetaDataLength,
    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
    /* [in] */ std::uint64_t ReservationSpace,
    /* [out] */ std::uint64_t& LogSize,
    /* [out] */ std::uint64_t& LogSpaceRemaining,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
)
{
    _InstrumentedOperation.BeginOperation();

    _RecordAsn = RecordAsn;
    _Version = Version;
    _MetaDataLength = MetaDataLength;
    _MetaDataBuffer = MetaDataBuffer;
    _IoBuffer = IoBuffer;
    _ReservationSpace = ReservationSpace;
    _LogSize = &LogSize;
    _LogSpaceRemaining = &LogSpaceRemaining;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamUser::AsyncWriteContextUser::WriteAsync(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint32_t MetaDataLength,
    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
    /* [in] */ std::uint64_t ReservationSpace,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
	_InstrumentedOperation.BeginOperation();
	
    _RecordAsn = RecordAsn;
    _Version = Version;
    _MetaDataLength = MetaDataLength;
    _MetaDataBuffer = MetaDataBuffer;
    _IoBuffer = IoBuffer;
    _ReservationSpace = ReservationSpace;
    _LogSize = nullptr;
    _LogSpaceRemaining = nullptr;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}

ktl::Awaitable<ktl::StatusCode>
KtlLogStreamUser::AsyncWriteContextUser::WriteAsync(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint32_t MetaDataLength,
    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
    /* [in] */ std::uint64_t ReservationSpace,
    /* [out] */ std::uint64_t& LogSize,
    /* [out] */ std::uint64_t& LogSpaceRemaining,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
)
{
    _InstrumentedOperation.BeginOperation();

    _RecordAsn = RecordAsn;
    _Version = Version;
    _MetaDataLength = MetaDataLength;
    _MetaDataBuffer = MetaDataBuffer;
    _IoBuffer = IoBuffer;
    _ReservationSpace = ReservationSpace;
    _LogSize = &LogSize;
    _LogSpaceRemaining = &LogSpaceRemaining;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogStreamUser::AsyncWriteContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncWriteContextUser::AsyncWriteContextUser()
{
}

KtlLogStreamUser::AsyncWriteContextUser::~AsyncWriteContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncWriteContext(/* [out] */ AsyncWriteContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncWriteContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncWriteContextUser();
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

    context->_LogStream = this;
	context->_InstrumentedOperation.SetInstrumentedComponent(*_InstrumentedComponent);
    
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
// Allocate Reservation Context
//
void
KtlLogStreamUser::AsyncReservationContextUser::ReservationSizeChanged(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();

    if (ktl::status::succeeded(status))
    {
        _LogStream->AdjustReservationSpace(_ReservationDelta);
    } else {
        KTraceFailedAsyncRequest(status, this, _ReservationDelta, 0);
    }
    
    Complete(status);
}

void
KtlLogStreamUser::AsyncReservationContextUser::OnStart(
    )
{
    ktl::StatusCode status = STATUS_SUCCESS;

    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // If contract reservation space, verify that reservation space is available
    //
    if (_ReservationDelta < 0)
    {
        if (!_LogStream->IsReservationSpaceAvailable(-1 * _ReservationDelta))
        {
            status = K_STATUS_LOG_RESERVE_TOO_SMALL;
            KTraceFailedAsyncRequest(status, this, _ReservationDelta, _LogStream->_ReservationSpaceHeld);
            Complete(status);
            return;
        }
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     Reservation, ReservationDelta
    //
    // <-
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::Reservation);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _Marshaller->WriteData<std::int64_t>(_ReservationDelta);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncReservationContextUser::ReservationSizeChanged);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
}

void
KtlLogStreamUser::AsyncReservationContextUser::StartExtendReservation(
    /* [in] */ std::uint64_t ReservationSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _ReservationDelta = ReservationSize;
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncReservationContextUser::StartContractReservation(
    /* [in] */ std::uint64_t ReservationSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    //
    // Core logger api takes a negative value for the reservation delta
    // to effect a contraction of the reservation size
    //
    _ReservationDelta = -1 * ReservationSize;
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncReservationContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncReservationContextUser::AsyncReservationContextUser()
{
}

KtlLogStreamUser::AsyncReservationContextUser::~AsyncReservationContextUser()
{
}

std::uint64_t
KtlLogStreamUser::QueryReservationSpace(
    )
{
    return(_ReservationSpaceHeld);
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncReservationContext(/* [out] */ AsyncReservationContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncReservationContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncReservationContextUser();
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

    context->_LogStream = this;
    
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
// Read Record
//
void
KtlLogStreamUser::AsyncReadContextUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _PreAllocMetadataBuffer = nullptr;
    _PreAllocDataBuffer = nullptr;
    
    Complete(Status);
}

void
KtlLogStreamUser::AsyncReadContextUser::ReadCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    bool tryAgain = false;
    std::uint32_t size;
    
    if (ktl::status::succeeded(status))
    {
        KtlLogAsn actualAsn;
        
        status = _Marshaller->InitializeForResponse(_DevIoCtl->GetOutBufferSize());
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;             
        }

        status = _Marshaller->ReadData<KtlLogAsn>(actualAsn);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;             
        }

        if (_ActualReadAsnPtr)
        {
            *_ActualReadAsnPtr = actualAsn;
        }
        
        status = _Marshaller->ReadData<std::uint64_t>(*_Version);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;             
        }
        
        status = _Marshaller->ReadData<std::uint32_t>(*_MetaDataLength);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;             
        }
        
        status = _Marshaller->ReadKIoBufferPreAlloc(*_MetaDataBuffer,
                                                    _PreAllocMetadataBuffer,
                                                    size);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, size, 0);
            if (status == STATUS_BUFFER_TOO_SMALL)
            {
                tryAgain = true;
                if (size > _LogStream->_PreAllocRecordMetadataSize)
                {
                    _LogStream->_PreAllocRecordMetadataSize = size;
                }
            } else {
                DoComplete(status);
                return;
            }
        }
        
        status = _Marshaller->ReadKIoBufferPreAlloc(*_IoBuffer,
                                                    _PreAllocDataBuffer,
                                                    size);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, size, 0);
            if (status == STATUS_BUFFER_TOO_SMALL)
            {
                tryAgain = true;
                if (size > _LogStream->_PreAllocDataSize)
                {
                    _LogStream->_PreAllocDataSize = size;
                }
            } else if (! tryAgain) {
                DoComplete(status);
                return;
            }
        }

    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;             
    }

    if (tryAgain)
    {
        //
        // We want to try again with larger pre allocated data buffers
        //
        _PreAllocMetadataBuffer = nullptr;
        _PreAllocDataBuffer = nullptr;
        _DevIoCtl->Reuse();
        _Marshaller->Reset();
        OnStart();
    } else {
        DoComplete(STATUS_SUCCESS);
    }
}

void
KtlLogStreamUser::AsyncReadContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    void* p;
    
    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    KInvariant(_ReadType != RvdLogStream::AsyncReadContext::ReadTypeNotSpecified);
    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     Read, ReadType, RecordAsn, PreAlloc Metadata buffer, PreAlloc Io Buffer
    //
    // <-                                     Actual Read Asn, Version, Metadata length, Metadata Buffer, IoBuffer
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::Read);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_ReadType);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_RecordAsn);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    //
    // Assumption is that any preallocated IoBuffers have only a single
    // element.
    //
    status = KIoBuffer::CreateSimple(_LogStream->_PreAllocRecordMetadataSize,
                                     _PreAllocMetadataBuffer,
                                     p,
                                     GetThisAllocator(),
                                     GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
        
    status = _Marshaller->WriteKIoBuffer(*_PreAllocMetadataBuffer,
                                        false);       // Do not make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    status = KIoBuffer::CreateSimple(_LogStream->_PreAllocDataSize,
                                     _PreAllocDataBuffer,
                                     p,
                                     GetThisAllocator(),
                                     GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    status = _Marshaller->WriteKIoBuffer(*_PreAllocDataBuffer,
                                         false);       // Do not make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
        
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncReadContextUser::ReadCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
}

void
KtlLogStreamUser::AsyncReadContextUser::StartRead(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ std::uint32_t& MetaDataLength,
    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _ReadType = RvdLogStream::AsyncReadContext::ReadExactRecord;
    _RecordAsn = RecordAsn;
    _ActualReadAsnPtr = NULL;
    _Version = Version;
    _MetaDataLength = &MetaDataLength,
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;  
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncReadContextUser::StartReadPrevious(
    /* [in] */ KtlLogAsn PreviousRecordAsn,
    /* [out][optional] */ KtlLogAsn* RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ std::uint32_t& MetaDataLength,
    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{

    _ReadType = RvdLogStream::AsyncReadContext::ReadPreviousRecord;
    _RecordAsn = PreviousRecordAsn;
    _ActualReadAsnPtr = RecordAsn;
    _Version = Version;
    _MetaDataLength = &MetaDataLength,
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;  
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncReadContextUser::StartReadNext(
    /* [in] */ KtlLogAsn NextRecordAsn,
    /* [out][optional] */ KtlLogAsn* RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ std::uint32_t& MetaDataLength,
    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{

    _ReadType = RvdLogStream::AsyncReadContext::ReadNextRecord;
    _RecordAsn = NextRecordAsn;
    _ActualReadAsnPtr = RecordAsn;
    _Version = Version;
    _MetaDataLength = &MetaDataLength,
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;  
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncReadContextUser::StartReadContaining(
    /* [in] */ KtlLogAsn ContainingRecordAsn,
    /* [out][optional] */ KtlLogAsn* RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ std::uint32_t& MetaDataLength,
    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{

    _ReadType = RvdLogStream::AsyncReadContext::ReadContainingRecord;
    _RecordAsn = ContainingRecordAsn;
    _ActualReadAsnPtr = RecordAsn;
    _Version = Version;
    _MetaDataLength = &MetaDataLength,
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;  
    
    Start(ParentAsyncContext, CallbackPtr); 
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamUser::AsyncReadContextUser::ReadContainingAsync(
    /* [in] */ KtlLogAsn ContainingRecordAsn,
    /* [out][optional] */ KtlLogAsn* RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ std::uint32_t& MetaDataLength,
    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _ReadType = RvdLogStream::AsyncReadContext::ReadContainingRecord;
    _RecordAsn = ContainingRecordAsn;
    _ActualReadAsnPtr = RecordAsn;
    _Version = Version;
    _MetaDataLength = &MetaDataLength,
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogStreamUser::AsyncReadContextUser::OnReuse(
    )
{
    _ReadType = RvdLogStream::AsyncReadContext::ReadTypeNotSpecified;
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncReadContextUser::AsyncReadContextUser()
{
}

KtlLogStreamUser::AsyncReadContextUser::~AsyncReadContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncReadContext(/* [out] */ AsyncReadContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncReadContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncReadContextUser();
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

    context->_LogStream = this;
    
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
// Multi Record Read Record
//
void
KtlLogStreamUser::AsyncMultiRecordReadContextUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    Complete(Status);
}

void
KtlLogStreamUser::AsyncMultiRecordReadContextUser::ReadCompleted(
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
            DoComplete(status);
            return;             
        }
    } else {
        if (status == STATUS_NOT_FOUND)
        {
            KDbgCheckpointWDataInformational(_LogStream->GetActivityId(),
                                "AsyncMultiRecordReadContextUser", status, (std::uint64_t)this, _RecordAsn.Get(), 0, 0);
        } else {        
            KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), 0);
        }
        DoComplete(status);
        return;             
    }

    DoComplete(STATUS_SUCCESS);
}

void
KtlLogStreamUser::AsyncMultiRecordReadContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    //
    // Ensure that passed KIoBuffers have only a single KIoBufferElement
    //
    if ((_MetaDataBuffer->QueryNumberOfIoBufferElements() != 1) ||
        (_IoBuffer->QueryNumberOfIoBufferElements() > 1))
    {
        status = STATUS_INVALID_PARAMETER;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     MultiRecordRead, RecordAsn, PreAlloc Metadata IO buffer, PreAlloc Io Buffer
    //
    // <-                                     <data is already written to user buffers>
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::MultiRecordRead);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_RecordAsn);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
        
    status = _Marshaller->WriteKIoBuffer(*_MetaDataBuffer,
                                         false);       // Do not make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    status = _Marshaller->WriteKIoBuffer(*_IoBuffer,
                                         false);       // Do not make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
        
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncMultiRecordReadContextUser::ReadCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
}

void
KtlLogStreamUser::AsyncMultiRecordReadContextUser::StartRead(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [out] */ KIoBuffer& MetaDataBuffer,
    /* [out] */ KIoBuffer& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _RecordAsn = RecordAsn;
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;  
    
    Start(ParentAsyncContext, CallbackPtr); 
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamUser::AsyncMultiRecordReadContextUser::ReadAsync(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in][out] */ KIoBuffer& MetaDataBuffer,
    /* [in][out] */ KIoBuffer& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _RecordAsn = RecordAsn;
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogStreamUser::AsyncMultiRecordReadContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncMultiRecordReadContextUser::AsyncMultiRecordReadContextUser()
{
}

KtlLogStreamUser::AsyncMultiRecordReadContextUser::~AsyncMultiRecordReadContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncMultiRecordReadContext(/* [out] */ AsyncMultiRecordReadContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncMultiRecordReadContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncMultiRecordReadContextUser();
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

    context->_LogStream = this;
    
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
// Truncate
//
void
KtlLogStreamUser::AsyncTruncateContextUser::TruncationCompleted(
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
KtlLogStreamUser::AsyncTruncateContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     Truncate, Truncate Asn, Preferred truncate Asn
    //
    // <-                                      
        
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::Truncate);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _Marshaller->WriteData(_TruncationPoint);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData(_PreferredTruncationPoint);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncTruncateContextUser::TruncationCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogStreamUser::AsyncTruncateContextUser::StartTruncate(
    /* [in] */ KtlLogAsn TruncationPoint,
    /* [in] */ KtlLogAsn PreferredTruncationPoint,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _TruncationPoint = TruncationPoint;
    _PreferredTruncationPoint = PreferredTruncationPoint;
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncTruncateContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncTruncateContextUser::AsyncTruncateContextUser()
{
}

KtlLogStreamUser::AsyncTruncateContextUser::~AsyncTruncateContextUser()
{
}

void
KtlLogStreamUser::AsyncTruncateContextUser::Truncate(
    /* [in] */ KtlLogAsn TruncationPoint,
    /* [in] */ KtlLogAsn PreferredTruncationPoint
    )
{
    StartTruncate(TruncationPoint, PreferredTruncationPoint, nullptr, nullptr); 
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncTruncateContext(
    /* [out] */ AsyncTruncateContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncTruncateContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncTruncateContextUser();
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

    context->_LogStream = this;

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
// Wait For Notification
//
void
KtlLogStreamUser::AsyncStreamNotificationContextUser::WaitCompleted(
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
KtlLogStreamUser::AsyncStreamNotificationContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     StreamNotification, Threshold, Threshold Value
    //
    // <-                                      
        
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::StreamNotification);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _Marshaller->WriteData<ThresholdTypeEnum>(_ThresholdType);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    status = _Marshaller->WriteData<std::uint64_t>(_ThresholdValue);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncStreamNotificationContextUser::WaitCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogStreamUser::AsyncStreamNotificationContextUser::StartWaitForNotification(
    /* [in] */ ThresholdTypeEnum ThresholdType,
    /* [in] */ std::uint64_t ThresholdValue,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _ThresholdType = ThresholdType;
    _ThresholdValue = ThresholdValue;
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncStreamNotificationContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}

void
KtlLogStreamUser::AsyncStreamNotificationContextUser::OnCancel(
    )
{
    _DevIoCtl->Cancel();
}

KtlLogStreamUser::AsyncStreamNotificationContextUser::AsyncStreamNotificationContextUser()
{
}

KtlLogStreamUser::AsyncStreamNotificationContextUser::~AsyncStreamNotificationContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncStreamNotificationContext(
    /* [out] */ AsyncStreamNotificationContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncStreamNotificationContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncStreamNotificationContextUser();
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

    context->_LogStream = this;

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
// Write Metadata
//
void
KtlLogStreamUser::AsyncWriteMetadataContextUser::WriteMetadataCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;
    
    status = Async.Status();

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);          
    } else {
        if (_MetadataBuffer->QuerySize() > _LogStream->_PreAllocMetadataSize)
        {
            _LogStream->_PreAllocMetadataSize = _MetadataBuffer->QuerySize();
        }
    }

    _MetadataBuffer = nullptr;
    
    Complete(status);
}

void
KtlLogStreamUser::AsyncWriteMetadataContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        _MetadataBuffer = nullptr;
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     WriteMetadata, MetadataBuffer
    //
    // <-                                      
        
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::WriteMetadata);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    status = _Marshaller->WriteKIoBuffer(*_MetadataBuffer,
                                         true);       // Make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncWriteMetadataContextUser::WriteMetadataCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogStreamUser::AsyncWriteMetadataContextUser::StartWriteMetadata(
    /* [in] */ const KIoBuffer::SPtr& MetadataBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{

    _MetadataBuffer = MetadataBuffer;
        
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncWriteMetadataContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncWriteMetadataContextUser::AsyncWriteMetadataContextUser()
{
}

KtlLogStreamUser::AsyncWriteMetadataContextUser::~AsyncWriteMetadataContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncWriteMetadataContext(
    /* [out] */ AsyncWriteMetadataContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncWriteMetadataContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncWriteMetadataContextUser();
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
    
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Read Metadata
//
void
KtlLogStreamUser::AsyncReadMetadataContextUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _PreAllocMetadataBuffer = nullptr;
    
    Complete(Status);
}

void
KtlLogStreamUser::AsyncReadMetadataContextUser::ReadMetadataCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;
    std::uint32_t size;
    bool tryAgain = false;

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

        status = _Marshaller->ReadKIoBufferPreAlloc(*_MetadataBuffer,
                                                    _PreAllocMetadataBuffer,
                                                    size);
        if (! ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, size, 0);
            if (status == STATUS_BUFFER_TOO_SMALL)
            {
                tryAgain = true;
                if (size > _LogStream->_PreAllocMetadataSize)
                {
                    _LogStream->_PreAllocMetadataSize = size;
                }
            } else {
                DoComplete(status);
                return;
            }
        }
    } else {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    if (tryAgain)
    {
        //
        // We want to try again with larger pre allocated data buffers
        //
        _PreAllocMetadataBuffer = nullptr;
        _DevIoCtl->Reuse();
        _Marshaller->Reset();
        OnStart();
    } else {
        DoComplete(status);
    }   
}

void
KtlLogStreamUser::AsyncReadMetadataContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    void* p;
    
    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     ReadMetadata, PreAlloc MetaData Buffer
    //
    // <-                                     Metadata buffer
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::ReadMetadata);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    //
    // Assumption is that all preallocated IoBuffers have only a single
    // element.
    //
    status = KIoBuffer::CreateSimple(_LogStream->_PreAllocMetadataSize,
                                     _PreAllocMetadataBuffer,
                                     p,
                                     GetThisAllocator(),
                                     GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
        
    status = _Marshaller->WriteKIoBuffer(*_PreAllocMetadataBuffer,
                                         false);     // Do not make read only
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }
        
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncReadMetadataContextUser::ReadMetadataCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
}

void
KtlLogStreamUser::AsyncReadMetadataContextUser::StartReadMetadata(
    /* [out] */ KIoBuffer::SPtr& MetadataBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{

    _MetadataBuffer = &MetadataBuffer;
        
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamUser::AsyncReadMetadataContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncReadMetadataContextUser::AsyncReadMetadataContextUser()
{
}

KtlLogStreamUser::AsyncReadMetadataContextUser::~AsyncReadMetadataContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncReadMetadataContext(
    /* [out] */ AsyncReadMetadataContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncReadMetadataContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncReadMetadataContextUser();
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
        
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}


//
// Ioctl
//
void
KtlLogStreamUser::AsyncIoctlContextUser::DoComplete(
    /* [in] */ ktl::StatusCode Status
    )
{
    _InBuffer = nullptr;
    
    Complete(Status);
}

void
KtlLogStreamUser::AsyncIoctlContextUser::IoctlCompleted(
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
KtlLogStreamUser::AsyncIoctlContextUser::OnStart(
    )
{
    ktl::StatusCode status;
    
    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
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
    // ->   ObjectMethod, LogStreamObject     Ioctl, Control Code, InBuffer
    //
    // <-                                     Result, OutBuffer
    
    
    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::Ioctl);
    status = _Marshaller->WriteData<std::uint32_t>(_ControlCode);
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
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncIoctlContextUser::IoctlCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                    
}

void
KtlLogStreamUser::AsyncIoctlContextUser::StartIoctl(
    /* [in] */ std::uint32_t ControlCode,
    /* [in][optional] */ KBuffer* const InBuffer,
    /* [out] */ std::uint32_t& Result,
    /* [out] */ KBuffer::SPtr& OutBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _ControlCode = ControlCode;
    _InBuffer = InBuffer;
    _Result = &Result;
    _OutBuffer = &OutBuffer;
        
    Start(ParentAsyncContext, CallbackPtr); 
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamUser::AsyncIoctlContextUser::IoctlAsync(
    /* [in] */ std::uint32_t ControlCode,
    /* [in][optional] */ KBuffer* const InBuffer,
    /* [out] */ std::uint32_t& Result,
    /* [out] */ KBuffer::SPtr& OutBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _ControlCode = ControlCode;
    _InBuffer = InBuffer;
    _Result = &Result;
    _OutBuffer = &OutBuffer;

    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogStreamUser::AsyncIoctlContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncIoctlContextUser::AsyncIoctlContextUser()
{
}

KtlLogStreamUser::AsyncIoctlContextUser::~AsyncIoctlContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncIoctlContext(
    /* [out] */ AsyncIoctlContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncIoctlContextUser::SPtr context;
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncIoctlContextUser();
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
        
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}
   

//
// Close
//
ktl::StatusCode
KtlLogStreamUser::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
)
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncCloseContextUser::SPtr closeContext;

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
KtlLogStreamUser::CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext)
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncCloseContextUser::SPtr closeContext;

    status = CreateAsyncCloseContext(closeContext);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }
    
    co_return co_await closeContext->CloseAsync(ParentAsyncContext);
}
#endif

void
KtlLogStreamUser::AsyncCloseContextUser::OnCompleted(
    )
{
    if (_CloseCallbackPtr)
    {
        _CloseCallbackPtr(_ParentAsyncContext,
            *up_cast<KtlLogStream, KtlLogStreamUser>(_LogStream),
            Status());
    }
}

void
KtlLogStreamUser::AsyncCloseContextUser::CloseCompleted(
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
        _LogStream->_IsClosed = true;
        _LogStream->_ReservationSpaceHeld = 0;
    }
    
    Complete(status);
}

void
KtlLogStreamUser::AsyncCloseContextUser::OnStart(
    )
{
    ktl::StatusCode status;

    //
    // Fail if object already closed
    //
    if (_LogStream->_IsClosed)
    {
        status = STATUS_OBJECT_NO_LONGER_EXISTS;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    
    //    [RequestHeader                   ] [Parameters ]
    // ->   ObjectMethod, LogStreamObject     CloseStream
    //
    // <-                                      

    status = _Marshaller->InitializeForObjectMethod(static_cast<RequestMarshaller::OBJECT_TYPE>(_LogStream->GetObjectType()),
                                                    (std::uint64_t)this,
                                                    _LogStream->GetObjectId(),
                                                    RequestMarshaller::CloseStream);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamUser::AsyncCloseContextUser::CloseCompleted);
    _DevIoCtl->StartDeviceIoControl(_LogStream->_DeviceHandle,
                                    RequestMarshaller::KTLLOGGER_DEVICE_IOCTL,
                                    _Marshaller->GetInKBuffer(),
                                    _Marshaller->GetWriteSize(),
                                    _Marshaller->GetOutKBuffer(),
                                    _Marshaller->GetMaxOutBufferSize(),
                                    this,
                                    completion);                                                
    
}

void
KtlLogStreamUser::AsyncCloseContextUser::StartClose(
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
KtlLogStreamUser::AsyncCloseContextUser::CloseAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    _ParentAsyncContext = ParentAsyncContext;

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogStreamUser::AsyncCloseContextUser::OnReuse(
    )
{
    _DevIoCtl->Reuse();
    _Marshaller->Reset();
}


KtlLogStreamUser::AsyncCloseContextUser::AsyncCloseContextUser()
{
}

KtlLogStreamUser::AsyncCloseContextUser::~AsyncCloseContextUser()
{
}

ktl::StatusCode
KtlLogStreamUser::CreateAsyncCloseContext(
    /* [out] */ AsyncCloseContextUser::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamUser::AsyncCloseContextUser::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCloseContextUser();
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

    context->_LogStream = this;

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

