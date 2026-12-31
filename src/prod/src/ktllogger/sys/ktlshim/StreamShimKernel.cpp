// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifdef UNIFY
#define UPASSTHROUGH 1
#endif

#include "KtlLogShimKernel.h"

import std;

//************************************************************************************
//
// KtlLogStream Implementation
//
//************************************************************************************
const std::uint32_t KtlLogStreamKernel::OverlayLinkageOffset = FIELD_OFFSET(KtlLogStreamKernel, _OverlayStreamEntry);

KtlLogStreamKernel::KtlLogStreamKernel(
    /* [in] */ KtlLogContainerKernel& LogContainer,
    /* [in] */ KGuid DiskId,
    /* [in] */ std::uint32_t CoreLoggerMetadataOverhead
) : _ContextList(ActiveContext::_LinkOffset),
    _CoreLoggerMetadataOverhead(CoreLoggerMetadataOverhead)
{
    ktl::StatusCode status;

    _BaseLogStream = nullptr;
    _DiskId = DiskId;
#if defined(UDRIVER) || defined(KDRIVER)
    _ObjectId = 0;
#endif
#ifdef UPASSTHROUGH
    _ReservationSpaceHeld = 0;  
#endif
    _IsClosed = false;
    
    _LogContainer = &LogContainer;

    status = KInstrumentedComponent::Create(_WriteIC, GetThisAllocator(), GetThisAllocationTag());
    if ( ! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
    
    status = CreateAsyncCloseContext(_AutoCloseContext);
    if ( ! ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
        return;
    }
        
    status = _LogContainer->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        //
        // It turns out that the container is closed at this point and
        // so this new stream can't be added to the list. So propogate
        // the error back so that the stream create/open can be failed
        //
        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                            "Container closed when adding stream", status,
                            (std::uint64_t)0,
                            (std::uint64_t)this,
                            (std::uint64_t)_LogContainer.RawPtr(),
                            (std::uint64_t)0);
        _AutoCloseContext = nullptr;
        _IsOnContainerActiveList = false;
        SetConstructorStatus(status);
    } else {
        _IsOnContainerActiveList = true;
    }
}

KtlLogStreamKernel::~KtlLogStreamKernel()
{   
    if (_IsOnContainerActiveList)
    {
        _LogContainer->RemoveActiveContext(_ActiveContext);
        //
        // Do not check if removed from list successfully as it may not
        // have been added in case of a race between stream create/open and
        // container close
        //
    }
    _IsOnContainerActiveList = false;
}

//
// Stream specific routines
//
void
KtlLogStreamKernel::QueryLogStreamId(/* [out] */ KtlLogStreamId& LogStreamId
    )
{
    KInvariant(_BaseLogStream != nullptr);

    //
    // Returned cached value for log stream id
    //
    LogStreamId = _LogStreamId;
}


std::uint32_t KtlLogStreamKernel::QueryReservedMetadataSize(
    )
{
    return(sizeof(KtlLogVerify::KtlMetadataHeader) + _CoreLoggerMetadataOverhead);
}

bool KtlLogStreamKernel::IsFunctional(
    )
{
    return(true);
}

//
// Query Record Range async
//
void
KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
}

void
KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    status = _LogStream->_BaseLogStream->QueryRecordRange(_LowestAsn,
                                                          _HighestAsn,
                                                          _LogTruncationAsn);
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }
    
    Complete(status);
}

void
KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::StartQueryRecordRange(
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
KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
}

KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::AsyncQueryRecordRangeContextKernel()
{
}

KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::~AsyncQueryRecordRangeContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncQueryRecordRangeContext(
    /* [out] */ AsyncQueryRecordRangeContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordRangeContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Query Record async
//
void
KtlLogStreamKernel::AsyncQueryRecordContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
}

void
KtlLogStreamKernel::AsyncQueryRecordContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    status = _LogStream->_BaseLogStream->QueryRecord(_RecordAsn,
                                                     _Version,
                                                     _Disposition,
                                                     _IoBufferSize,
                                                     _DebugInfo);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }

    Complete(status);
}

void
KtlLogStreamKernel::AsyncQueryRecordContextKernel::StartQueryRecord(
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
KtlLogStreamKernel::AsyncQueryRecordContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncQueryRecordContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
}

KtlLogStreamKernel::AsyncQueryRecordContextKernel::AsyncQueryRecordContextKernel()
{
}

KtlLogStreamKernel::AsyncQueryRecordContextKernel::~AsyncQueryRecordContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncQueryRecordContext(/* [out] */ AsyncQueryRecordContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncQueryRecordContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Query Records async
//
void
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
}

void
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    status = _LogStream->_BaseLogStream->QueryRecords(_LowestAsn,
                                                      _HighestAsn,
                                                      *_ResultsArray);

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
    }
    
    Complete(status);
}

void
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::StartQueryRecords(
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
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
}

KtlLogStreamKernel::AsyncQueryRecordsContextKernel::AsyncQueryRecordsContextKernel()
{
}

KtlLogStreamKernel::AsyncQueryRecordsContextKernel::~AsyncQueryRecordsContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncQueryRecordsContext(/* [out] */ AsyncQueryRecordsContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncQueryRecordsContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordsContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Write Record
//

void
KtlLogStreamKernel::AsyncWriteContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
    _BaseAsyncWrite = nullptr;
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::WriteCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    std::uint32_t size = _MetaDataBuffer->QuerySize() + (_IoBuffer ? _IoBuffer->QuerySize() : 0);
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);

        //
        // TODO: For now fire any truncation needed events, in the future we
        // will need to fire at the appropriate %
        //
        if (status == STATUS_LOG_FULL)
        {
            _LogStream->CheckThresholdContexts(100);
        }
    } else {
#ifdef UPASSTHROUGH
        _LogStream->AdjustReservationSpace(-1 * _ReservationSpace);
#endif
    }
    
    _WriteOperation.EndOperation(size);
    
    Complete(status);
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif  

#ifdef UPASSTHROUGH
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
#endif

#ifdef UPASSTHROUGH
    //
    // Create a new KIoBuffer that is used only on the "kernel" side
    //
    KIoBuffer::SPtr copyIoBuffer;

    status = KIoBuffer::CreateEmpty(copyIoBuffer, GetThisAllocator());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), _IoBuffer->QuerySize());
        Complete(status);
        return;     
    }

    status = copyIoBuffer->AddIoBufferReference(*_IoBuffer, 0, _IoBuffer->QuerySize());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), _IoBuffer->QuerySize());
        Complete(status);
        return;     
    }

    _IoBuffer = copyIoBuffer;
#endif
    
    //
    // Copy metadata from its KIoBuffer into a KBuffer as the
    // current RvdLogger wants a KBuffer.
    //
    KBuffer::SPtr metaDataKBuffer;
    KIoBufferElement::SPtr ioBufferElement;
    KIoBufferView::SPtr ioBufferView;
    std::uint32_t offset;
    std::uint8_t* buffer;
    std::uint32_t metaDataSize = _MetaDataBuffer->QuerySize();

    if (metaDataSize < _LogStream->QueryReservedMetadataSize())
    {
        //
        // Caller did not pass a metadata buffer large enough
        // for our header so fail this request
        //
        status = STATUS_BUFFER_TOO_SMALL;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    if (_MetaDataLength > metaDataSize)
    {
        //
        // Caller did not pass a value for the actual metadata size
        // that is less than or equal to the metadata buffer size
        //
        status = STATUS_INVALID_PARAMETER;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;     
    }

    std::uint32_t result;
    if (__builtin_sub_overflow(metaDataSize, _LogStream->_CoreLoggerMetadataOverhead, &result))
    {
        KInvariant(false);
        Complete(STATUS_INTEGER_OVERFLOW);
        return;
    }
    status = KBuffer::Create(result,
                             metaDataKBuffer, GetThisAllocator());
    if (! ktl::status::succeeded(status))
    {
        //
        // Error trying to allocate the KBuffer. Pass back to
        // the caller
        //
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    offset = 0;
    buffer = static_cast<std::uint8_t*>(metaDataKBuffer->GetBuffer());

    //
    // Although the core logger overhead is included in the KIoBuffer
    // created by the caller, the core logger will pre-pend its own
    // overhead so we do not want to provide space in the buffer we pass on to it.
    //
    std::uint32_t bytesToSkip = _LogStream->_CoreLoggerMetadataOverhead;
    
    for (ioBufferElement = _MetaDataBuffer->First();
         (ioBufferElement);
         ioBufferElement = _MetaDataBuffer->Next(*ioBufferElement))
    {
        std::uint32_t bytesToCopy = ioBufferElement->QuerySize() - bytesToSkip;

        KMemCpySafe(
            &buffer[offset],
            metaDataKBuffer->QuerySize() - offset,
            (std::uint8_t*)(ioBufferElement->GetBuffer()) + bytesToSkip,
            bytesToCopy);

        offset += bytesToCopy;

        //
        // Only skip bytes on the first io buffer element
        //
        bytesToSkip = 0;
    }           

    //
    // Set the actual metadata size
    //
    struct KtlLogVerify::KtlMetadataHeader* metaDataHeader =
                             static_cast<KtlLogVerify::KtlMetadataHeader*>(metaDataKBuffer->GetBuffer());
    
    metaDataHeader->ActualMetadataSize = _MetaDataLength;
    
    //
    // Add verification information to the metadata header
    //
    KtlLogVerify::ComputeRecordVerification(metaDataHeader->VerificationData,
                                                _RecordAsn,
                                                _Version,
                                                metaDataSize,
                                                _MetaDataBuffer,
                                                _IoBuffer);
    
    //
    // Finally call down to the logger to do the write
    //
    status = _LogStream->_BaseLogStream->CreateAsyncWriteContext(_BaseAsyncWrite);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncWriteContextKernel::WriteCompleted);

    if (_LogSize != nullptr)
    {
        KAssert(_LogSpaceRemaining != nullptr);

        _BaseAsyncWrite->StartReservedWrite(_ReservationSpace,
            _RecordAsn,
            _Version,
            metaDataKBuffer,
            _IoBuffer,
            *_LogSize,
            *_LogSpaceRemaining,
            this,
            completion);
    }
    else
    {
        _BaseAsyncWrite->StartReservedWrite(_ReservationSpace,
            _RecordAsn,
            _Version,
            metaDataKBuffer,
            _IoBuffer,
            this,
            completion);
    }
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::StartWrite(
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
    _WriteOperation.BeginOperation();
    
    _RecordAsn = RecordAsn;
    _Version = Version;
    _MetaDataLength = MetaDataLength;
    _MetaDataBuffer = MetaDataBuffer;
    _ReservationSpace = ReservationSpace;
    _IoBuffer = IoBuffer;
    _LogSize = nullptr;
    _LogSpaceRemaining = nullptr;

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::StartWrite(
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
    _WriteOperation.BeginOperation();

    _RecordAsn = RecordAsn;
    _Version = Version;
    _MetaDataLength = MetaDataLength;
    _MetaDataBuffer = MetaDataBuffer;
    _ReservationSpace = ReservationSpace;
    _IoBuffer = IoBuffer;
    _LogSize = &LogSize;
    _LogSpaceRemaining = &LogSpaceRemaining;

    Start(ParentAsyncContext, CallbackPtr);
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamKernel::AsyncWriteContextKernel::WriteAsync(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in] */ std::uint64_t Version,
    /* [in] */ std::uint32_t MetaDataLength,
    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
    /* [in] */ std::uint64_t ReservationSpace,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    _WriteOperation.BeginOperation();
    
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
KtlLogStreamKernel::AsyncWriteContextKernel::WriteAsync(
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
    _WriteOperation.BeginOperation();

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
KtlLogStreamKernel::AsyncWriteContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _BaseAsyncWrite->Cancel();
}


KtlLogStreamKernel::AsyncWriteContextKernel::AsyncWriteContextKernel()
{
}

KtlLogStreamKernel::AsyncWriteContextKernel::~AsyncWriteContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncWriteContext(/* [out] */ AsyncWriteContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncWriteContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncWriteContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;
    context->_WriteOperation.SetInstrumentedComponent(*_WriteIC);
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Allocate Reservation Context
//
void
KtlLogStreamKernel::AsyncReservationContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
    _BaseAsyncReservation = nullptr;
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::ReservationSizeChanged(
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
#ifdef UPASSTHROUGH
        _LogStream->AdjustReservationSpace(_ReservationDelta);      
#endif
    }

    Complete(status);
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif

#ifdef UPASSTHROUGH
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
#endif    
    status = _LogStream->_BaseLogStream->CreateUpdateReservationContext(_BaseAsyncReservation);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncReservationContextKernel::ReservationSizeChanged);
    _BaseAsyncReservation->StartUpdateReservation(_ReservationDelta,
                                                  this,
                                                  completion);
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::StartUpdateReservation(
    /* [in] */ std::int64_t ReservationDelta,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{   
    _ReservationDelta = ReservationDelta;
    
    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::StartExtendReservation(
    /* [in] */ std::uint64_t ReservationSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
#if defined(UDRIVER) || defined(KDRIVER)    
    //
    // All calls to extend or contract should go through
    // StartUpdateReservation()
    KInvariant(false);
#endif

    StartUpdateReservation((std::int64_t)ReservationSize, ParentAsyncContext, CallbackPtr);
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::StartContractReservation(
    /* [in] */ std::uint64_t ReservationSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
#if defined(UDRIVER) || defined(KDRIVER)    
    //
    // All calls to extend or contract should go through
    // StartUpdateReservation()
    KInvariant(false);
#endif
    std::int64_t reservationSize = -1 * ((std::int64_t)ReservationSize);
    StartUpdateReservation(reservationSize, ParentAsyncContext, CallbackPtr);   
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _BaseAsyncReservation->Cancel();
}


KtlLogStreamKernel::AsyncReservationContextKernel::AsyncReservationContextKernel()
{
}

KtlLogStreamKernel::AsyncReservationContextKernel::~AsyncReservationContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncReservationContext(/* [out] */ AsyncReservationContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncReservationContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncReservationContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

std::uint64_t
KtlLogStreamKernel::QueryReservationSpace()
{
    std::uint64_t reservationSpace = 0;
    
#if defined(KDRIVER) || defined(UDRIVER)
    //
    // This is implemented on the user mode side only
    //
    KInvariant(false);
#endif

#ifdef UPASSTHROUGH
    reservationSpace = _ReservationSpaceHeld;
#endif
    
    return(reservationSpace);
}



//
// Read Record
//
void
KtlLogStreamKernel::AsyncReadContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
    _BaseAsyncRead = nullptr;
}

void
KtlLogStreamKernel::AsyncReadContextKernel::ReadCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Copy output from KBuffer to KIoBuffer
    //
    KIoBuffer::SPtr metaDataKIoBuffer;
    void* metaDataBuffer;
    std::uint32_t metaDataSize = _MetaDataKBuffer->QuerySize();

    //
    // Allocate extra space for the presumed metadata overhead of the
    // core logger so that the caller will find its metadata at the
    // offset expected.
    //
    std::uint32_t bytesToSkip = _LogStream->_CoreLoggerMetadataOverhead;

    std::uint32_t result;
    if (__builtin_add_overflow(metaDataSize, bytesToSkip, &result))
    {
        KInvariant(false);
        Complete(STATUS_INTEGER_OVERFLOW);
        return;
    }
    status = KIoBuffer::CreateSimple(result,
                                     metaDataKIoBuffer,
                                     metaDataBuffer,
                                     GetThisAllocator(),
                                     GetThisAllocationTag());
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    KMemCpySafe(
        (std::uint8_t*)(metaDataBuffer) + bytesToSkip,
        metaDataKIoBuffer->QuerySize() - bytesToSkip,
        _MetaDataKBuffer->GetBuffer(), 
        metaDataSize);

    *_MetaDataBuffer = metaDataKIoBuffer;   

    //
    // Retrieve the actual metadata size
    //
    struct KtlLogVerify::KtlMetadataHeader* metadataHeader;
    metadataHeader = (struct KtlLogVerify::KtlMetadataHeader*)_MetaDataKBuffer->GetBuffer();
    *_MetaDataLength = metadataHeader->ActualMetadataSize;
    
    //
    // Validate data read
    //
    status = KtlLogVerify::VerifyRecordCallback((std::uint8_t const * const)_MetaDataKBuffer->GetBuffer(),
                                                    _MetaDataKBuffer->QuerySize(),
                                                    *_IoBuffer);

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    Complete(STATUS_SUCCESS);
}

void
KtlLogStreamKernel::AsyncReadContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
    KInvariant(_ReadType != RvdLogStream::AsyncReadContext::ReadTypeNotSpecified);

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif  
        
    status = _LogStream->_BaseLogStream->CreateAsyncReadContext(_BaseAsyncRead);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncReadContextKernel::ReadCompleted);
    _BaseAsyncRead->StartRead(_RecordAsn,
                                _ReadType,
                                _ActualReadAsnPtr,
                                _Version,
                                _MetaDataKBuffer,
                                *_IoBuffer,
                                this,
                                completion);
}

void
KtlLogStreamKernel::AsyncReadContextKernel::StartRead(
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
KtlLogStreamKernel::AsyncReadContextKernel::StartReadPrevious(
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
KtlLogStreamKernel::AsyncReadContextKernel::StartReadNext(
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
KtlLogStreamKernel::AsyncReadContextKernel::StartReadContaining(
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
KtlLogStreamKernel::AsyncReadContextKernel::ReadContainingAsync(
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
KtlLogStreamKernel::AsyncReadContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
    _ReadType = RvdLogStream::AsyncReadContext::ReadTypeNotSpecified;
}

void
KtlLogStreamKernel::AsyncReadContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _BaseAsyncRead->Cancel();
}

KtlLogStreamKernel::AsyncReadContextKernel::AsyncReadContextKernel()
{
}

KtlLogStreamKernel::AsyncReadContextKernel::~AsyncReadContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncReadContext(/* [out] */ AsyncReadContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncReadContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncReadContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Multi Record Read Record
// 
void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
    _BaseAsyncRead = nullptr;
}

void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::ReadCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status = Async.Status();
    
    if (! ktl::status::succeeded(status))
    {
        if (status == STATUS_NOT_FOUND)
        {
            KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_LogStream->_LogStreamId),
                                "AsyncMultiRecordReadContextUser", status, (std::uint64_t)this, _RecordAsn.Get(), 0, 0);
        } else {        
            KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), 0);
        }
                
        Complete(status);
        return;
    }

    Complete(STATUS_SUCCESS);
}

void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
    //
    // Ensure that passed KIoBuffers have only a single KIoBufferElement
    //
    if ((_MetaDataBuffer->QueryNumberOfIoBufferElements() != 1) ||
        (_IoBuffer->QueryNumberOfIoBufferElements() > 1))
    {
        status = STATUS_INVALID_PARAMETER;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
#endif
    
    status = _LogStream->_BaseLogStream->CreateAsyncMultiRecordReadContextOverlay(_BaseAsyncRead);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::ReadCompleted);
    _BaseAsyncRead->StartRead(_RecordAsn,
                                *_MetaDataBuffer,
                                *_IoBuffer,
                                this,
                                completion);
}

void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::StartRead(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in][out] */ KIoBuffer& MetaDataBuffer,
    /* [in][out] */ KIoBuffer& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    _RecordAsn = RecordAsn;
    _MetaDataBuffer = &MetaDataBuffer,
    _IoBuffer = &IoBuffer;  

    Start(ParentAsyncContext, CallbackPtr); 
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::ReadAsync(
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
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _BaseAsyncRead->Cancel();
}

KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::AsyncMultiRecordReadContextKernel()
{
}

KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::~AsyncMultiRecordReadContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncMultiRecordReadContext(/* [out] */ AsyncMultiRecordReadContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncMultiRecordReadContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Truncate
//
void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
}

void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnStart(
    )
{
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    _LogStream->_BaseLogStream->Truncate(_TruncationPoint,
                                         _PreferredTruncationPoint);
    
    Complete(STATUS_SUCCESS);
}

void
KtlLogStreamKernel::AsyncTruncateContextKernel::StartTruncate(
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
KtlLogStreamKernel::AsyncTruncateContextKernel::Truncate(
    /* [in] */ KtlLogAsn TruncationPoint,
    /* [in] */ KtlLogAsn PreferredTruncationPoint
    )
{
#if defined(UDRIVER) || defined(KDRIVER)
    KInvariant(false);
#endif

    StartTruncate(TruncationPoint, PreferredTruncationPoint, nullptr, nullptr);     
}

void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
}

KtlLogStreamKernel::AsyncTruncateContextKernel::AsyncTruncateContextKernel()
{
}

KtlLogStreamKernel::AsyncTruncateContextKernel::~AsyncTruncateContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncTruncateContext(
    /* [out] */ AsyncTruncateContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncTruncateContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncTruncateContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

//
// Metadata
//
ktl::StatusCode
KtlLogStreamKernel::GenerateMetadataFileName(
    /* [out] */ KWString& FileName
    )
{
    ktl::StatusCode status;
    KtlLogStreamId logStreamId;
    KGuid logStreamGuid;
    KString::SPtr guidString;
    bool b;

    //
    // Filename expected to be of the form:
    //    "\GLOBAL??\Volume{78572cc3-1981-11e2-be6c-806e6f6e6963}\RvdLog\Log{39a26fb9-eaf6-49d8-8432-cf6d9fb9b5e2}.log"


    guidString = KString::Create(GetThisAllocator(),
                                    40);                   // Guid length
    if (! guidString)
    {
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        return(STATUS_INSUFFICIENT_RESOURCES);
    }

    b = guidString->FromGUID(_DiskId);
    if (! b)
    {
        return(STATUS_UNSUCCESSFUL);
    }

    b = guidString->SetNullTerminator();
    if (! b)
    {
        return(STATUS_UNSUCCESSFUL);
    }   
        
    FileName = L"\\GLOBAL??\\Volume";
    FileName += static_cast<opensf::utf16::code_unit*>(*guidString);


    QueryLogStreamId(logStreamId);
    logStreamGuid = logStreamId.GetReference();
    
    b = guidString->FromGUID(logStreamGuid);
    if (! b)
    {
        return(STATUS_UNSUCCESSFUL);
    }

    b = guidString->SetNullTerminator();
    if (! b)
    {
        return(STATUS_UNSUCCESSFUL);
    }   
    
    FileName += L"\\RvdLog\\Stream";
    FileName += static_cast<opensf::utf16::code_unit*>(*guidString);
    FileName += L".Metadata";
    status = FileName.Status();
    
    return(status);
}

//
// Write Metadata
//
void
KtlLogStreamKernel::AsyncWriteMetadataContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif

#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
}

void
KtlLogStreamKernel::AsyncWriteMetadataContextKernel::WriteMetadataCompleted(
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
    }

    _MetadataBuffer = nullptr;

    Complete(status);
}

void
KtlLogStreamKernel::AsyncWriteMetadataContextKernel::OnStart(
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncWriteMetadataContextKernel::WriteMetadataCompleted);

#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    _AsyncWriteFileContext->StartWriteMetadata(_MetadataBuffer,
                                               this,
                                               completion);
}

void
KtlLogStreamKernel::AsyncWriteMetadataContextKernel::StartWriteMetadata(
    /* [in] */ const KIoBuffer::SPtr& MetadataBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{

    _MetadataBuffer = MetadataBuffer;

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamKernel::AsyncWriteMetadataContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
    _AsyncWriteFileContext->Reuse();
}

void
KtlLogStreamKernel::AsyncWriteMetadataContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _AsyncWriteFileContext->Cancel();
}


KtlLogStreamKernel::AsyncWriteMetadataContextKernel::AsyncWriteMetadataContextKernel()
{
}

KtlLogStreamKernel::AsyncWriteMetadataContextKernel::~AsyncWriteMetadataContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncWriteMetadataContext(
    /* [out] */ AsyncWriteMetadataContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncWriteMetadataContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncWriteMetadataContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());
    status = _BaseLogStream->CreateAsyncWriteMetadataContext(context->_AsyncWriteFileContext);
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
KtlLogStreamKernel::AsyncReadMetadataContextKernel::OnCompleted(
    )
{
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
}

void
KtlLogStreamKernel::AsyncReadMetadataContextKernel::ReadMetadataCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;

    status = Async.Status();
        
    Complete(status);
}

void
KtlLogStreamKernel::AsyncReadMetadataContextKernel::OnStart(
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncReadMetadataContextKernel::ReadMetadataCompleted);
        
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    _AsyncReadFileContext->StartReadMetadata(*_MetadataBuffer,
                                             this,
                                             completion);
}

void
KtlLogStreamKernel::AsyncReadMetadataContextKernel::StartReadMetadata(
    /* [out] */ KIoBuffer::SPtr& MetadataBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{

    _MetadataBuffer = &MetadataBuffer;

    Start(ParentAsyncContext, CallbackPtr); 
}

void
KtlLogStreamKernel::AsyncReadMetadataContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
    _AsyncReadFileContext->Reuse();
}

void
KtlLogStreamKernel::AsyncReadMetadataContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _AsyncReadFileContext->Cancel();
}

KtlLogStreamKernel::AsyncReadMetadataContextKernel::AsyncReadMetadataContextKernel()
{
}

KtlLogStreamKernel::AsyncReadMetadataContextKernel::~AsyncReadMetadataContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncReadMetadataContext(
    /* [out] */ AsyncReadMetadataContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncReadMetadataContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncReadMetadataContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_ActiveContext.SetParent(context.RawPtr());
    status = _BaseLogStream->CreateAsyncReadMetadataContext(context->_AsyncReadFileContext);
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
KtlLogStreamKernel::AsyncIoctlContextKernel::OnCompleted(
    )
{    
#ifdef UPASSTHROUGH
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        KInvariant(b);
    }
#endif
    
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
    
    _InBuffer = nullptr;
}

void
KtlLogStreamKernel::AsyncIoctlContextKernel::IoctlCompleted(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    
    ktl::StatusCode status;

    status = Async.Status();
        
    Complete(status);
}

void
KtlLogStreamKernel::AsyncIoctlContextKernel::OnStart(
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncIoctlContextKernel::IoctlCompleted);
        
#ifdef UPASSTHROUGH
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
#endif
    
    _AsyncIoctlContext->StartIoctl(_ControlCode,
                                      _InBuffer.RawPtr(),
                                      *_Result,
                                      *_OutBuffer,
                                      this,
                                      completion);
}

void
KtlLogStreamKernel::AsyncIoctlContextKernel::StartIoctl(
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
KtlLogStreamKernel::AsyncIoctlContextKernel::IoctlAsync(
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
KtlLogStreamKernel::AsyncIoctlContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
    _AsyncIoctlContext->Reuse();
}

void
KtlLogStreamKernel::AsyncIoctlContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    _AsyncIoctlContext->Cancel();
}

KtlLogStreamKernel::AsyncIoctlContextKernel::AsyncIoctlContextKernel()
{
}

KtlLogStreamKernel::AsyncIoctlContextKernel::~AsyncIoctlContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncIoctlContext(
    /* [out] */ AsyncIoctlContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncIoctlContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncIoctlContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_ActiveContext.SetParent(context.RawPtr());
    status = _BaseLogStream->CreateAsyncIoctlContext(context->_AsyncIoctlContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_LogStream = this;
    
    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

   

//
// Close Stream
//
void
KtlLogStreamKernel::AsyncCloseContextKernel::OnCompleted(
    )
{
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
    
    _BaseAsyncCloseStream = nullptr;
    
#ifdef UPASSTHROUGH
    if (_CloseCallbackPtr)
    {
        _CloseCallbackPtr(_ParentAsyncContext,
            *up_cast<KtlLogStream, KtlLogStreamKernel>(_LogStream),
            Status());
    }
    
    _LogStream->_LogContainer->RemoveActiveContext(_LogStream->_ActiveContext);
    _LogStream->_IsOnContainerActiveList = false;
#endif
}

void
KtlLogStreamKernel::AsyncCloseContextKernel::FSMContinue(
    /* [in] */ ktl::StatusCode Status
    )
{
    KAsyncContextBase::CompletionCallback completion(this, &KtlLogStreamKernel::AsyncCloseContextKernel::OperationCompletion);

    KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStream->_LogStreamId),
                        "KtlLogStreamKernel::AsyncCloseContextKernel", Status,
                        _State, (std::uint64_t)this, 0, 0);
    
    if (! ktl::status::succeeded(Status))
    {
        KTraceFailedAsyncRequest(Status, this, _State, 0);
        _State = CompletedWithError;
        Complete(Status);
        return;
    }

    switch (_State)
    {
        case Initial:
        {
            _State = StartOperationDrain;
            
            //
            // Take lock here to ensure that no new requests get added to the
            // stream after marking the stream as closed
            //
            K_LOCK_BLOCK(_LogStream->_ThisLock)
            {
                if (_LogStream->_IsClosed)
                {
                    //
                    // Since this shim object was already closed there
                    // is nothing to do
                    //
                    _State = Completed;
#if UPASSTHROUGH
                    Complete(STATUS_OBJECT_NO_LONGER_EXISTS);
#else
                    Complete(STATUS_SUCCESS);
#endif
                    return;
                }
                
                //
                // Indicate that the stream is closed and no new requests should be
                // added
                //
                _LogStream->_IsClosed = true;

#ifdef UPASSTHROUGH
                _LogStream->_ReservationSpaceHeld = 0;
#endif
                //
                // Set flag so that when list is empty the event is signalled.
                // Functionality for Close is to wait for all operations to be
                // drained.
                //
                _LogStream->_ContextList.SignalWhenEmpty();
            }

            //
            // Cancel all of the outstanding threshold contexts
            //
            _LogStream->CancelAllThresholdContexts();

#if 0
            if (_Abort)
            {
                // TODO: abort all other requests
            }
#endif

            _WaitContext->StartWaitUntilSet(this,
                                            completion);

            break;
        }   

        case StartOperationDrain:
        {
            //
            // Now close overlay stream downstream
            //
            _State = CloseOverlayStream;

            _LogStream->_BaseLogStream->RemoveKtlLogStream(*_LogStream);

            if (! _LogStream->_BaseLogStream->IsClosed())
            {
                Status = _LogStream->_BaseLogStream->GetOverlayLog()->CreateAsyncCloseLogStreamContext(_BaseAsyncCloseStream);
                if (! ktl::status::succeeded(Status))
                {
                    KTraceFailedAsyncRequest(Status, this, _State, 0);
                    _State = CompletedWithError;
                    Complete(Status);
                    return;
                }        
            
                _BaseAsyncCloseStream->StartCloseLogStream(_LogStream->_BaseLogStream,
                                                           this,
                                                           completion);
            } else {
                Status = STATUS_OBJECT_NO_LONGER_EXISTS;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }
            
            break;
        }

        case CloseOverlayStream:
        {
            Complete(STATUS_SUCCESS);
            break;
        }

        
        default:
        {
            KInvariant(false);
            
            KTraceFailedAsyncRequest(Status, this, _State, 0);
            
            _State = CompletedWithError;
            Complete(STATUS_UNSUCCESSFUL);
            return;
        }
    }           
}

void
KtlLogStreamKernel::AsyncCloseContextKernel::OnStart(
    )
{
    _State = Initial;
    
    FSMContinue(STATUS_SUCCESS);
}

void
KtlLogStreamKernel::AsyncCloseContextKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    Start(ParentAsyncContext, CallbackPtr); 
}

#ifdef UPASSTHROUGH
void
KtlLogStreamKernel::AsyncCloseContextKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
    )
{
    _CloseCallbackPtr = CloseCallbackPtr;
    _ParentAsyncContext = ParentAsyncContext;
    Start(ParentAsyncContext, nullptr); 
}
#endif

void
KtlLogStreamKernel::AsyncCloseContextKernel::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    FSMContinue(Async.Status());
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamKernel::AsyncCloseContextKernel::CloseAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*((KAsyncContextBase*)this), ParentAsyncContext, NULL);

    status = co_await awaiter;
    co_return status;
}
#endif

void
KtlLogStreamKernel::AsyncCloseContextKernel::OnReuse(
    )
{
    _WaitContext->Reuse();
}

void
KtlLogStreamKernel::AsyncCloseContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, 0);
}

KtlLogStreamKernel::AsyncCloseContextKernel::AsyncCloseContextKernel()
{
#ifdef UPASSTHROUGH
    _CloseCallbackPtr = NULL;
    _ParentAsyncContext = NULL;
#endif
}

KtlLogStreamKernel::AsyncCloseContextKernel::~AsyncCloseContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncCloseContext(/* [out] */ AsyncCloseContextKernel::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncCloseContextKernel::SPtr context;

    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncCloseContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    status = _ContextList.CreateWaitContext(GetThisAllocator(),
                                            GetThisAllocationTag(),
                                            context->_WaitContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    Context = std::move(context);
    
    return(STATUS_SUCCESS); 
}

ktl::StatusCode
KtlLogStreamKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
)
{
#ifdef UPASSTHROUGH
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncCloseContextKernel::SPtr closeContext;

    status = CreateAsyncCloseContext(closeContext);
    if (ktl::status::succeeded(status))
    {
        closeContext->_LogStream = this;
        closeContext->StartClose(ParentAsyncContext,
                                 CloseCallbackPtr);
    }
    
    return(status);
#endif
#if defined(UDRIVER) || defined(KDRIVER)
    static_cast<void>(ParentAsyncContext);
    static_cast<void>(CloseCallbackPtr);
    
    KInvariant(false);
    return(STATUS_SUCCESS);
#endif
}

#if defined(K_UseResumable)
ktl::Awaitable<ktl::StatusCode>
KtlLogStreamKernel::CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext)
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncCloseContextKernel::SPtr closeContext;

    status = CreateAsyncCloseContext(closeContext);
    if (!ktl::status::succeeded(status))
    {
        co_return status;
    }
    
    closeContext->_LogStream = this;
    co_return co_await closeContext->CloseAsync(ParentAsyncContext);
}
#endif

//
// StreamNotification
//
ktl::StatusCode
KtlLogStreamKernel::AddActiveContext(
    /* [in] */ ActiveContext& Context
)
{
    ktl::StatusCode status = STATUS_SUCCESS;
    
    K_LOCK_BLOCK(_ThisLock)
    {
        KInvariant(! _ContextList.IsOnList(&Context));
        
        //
        // Stream is already closed, we don't want to move forward here
        //
        if (_IsClosed)
        {
            status = STATUS_OBJECT_NO_LONGER_EXISTS;
#ifdef VERBOSE
            KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                                "Stream Already Closed", status,
                                (std::uint64_t)Context.GetMarshaller()->GetRequestId(),
                                (std::uint64_t)this,
                                (std::uint64_t)Context,
                                (std::uint64_t)Context.GetMarshaller());
#endif
            return(status);
        }

        if (Context.IsCancelled())
        {
#ifdef VERBOSE
            KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                                "Context Already Cancelled", status,
                                (std::uint64_t)Context.GetMarshaller()->GetRequestId(),
                                (std::uint64_t)this,
                                (std::uint64_t)Context,
                                (std::uint64_t)Context.GetMarshaller());
#endif
            return(STATUS_CANCELLED);
        }
        
        //
        // Put the request on the list
        //
        _ContextList.Add(&Context);
        status = STATUS_SUCCESS;
    }
    
    return(status);
}

bool
KtlLogStreamKernel::RemoveActiveContextNoSpinLock(
    /* [in] */ ActiveContext& Context
)
{
    bool b;

    //
    // NOTE: This routine assumes that the caller holds the spinlock
    //
    
    b = _ContextList.Remove(&Context);
    
    return(b);
}

bool
KtlLogStreamKernel::RemoveActiveContext(
    /* [in] */ ActiveContext& Context
)
{
    bool b = false;

    K_LOCK_BLOCK(_ThisLock)
    {
        b = _ContextList.Remove(&Context);
    }
    
    return(b);
}

void
KtlLogStreamKernel::SetCancelFlag(
    /* [in] */ ActiveContext& Context
)
{
    K_LOCK_BLOCK(_ThisLock)
    {
        Context.SetCancelFlag();
    }   
}


void
KtlLogStreamKernel::CheckThresholdContexts(
    /* [in] */ std::uint32_t Percentage,
    /* [in] */ ktl::StatusCode CompletionStatus
)
{
    static_cast<void>(Percentage);

    ActiveContext* context = NULL;
    ActiveContext* nextContext = NULL;
        
    K_LOCK_BLOCK(_ThisLock)
    {
        context = _ContextList.PeekHead();
        while (context)
        {
            nextContext = _ContextList.Next(context);
            
            if (context->GetMarshaller()->GetObjectMethod() == RequestMarshaller::StreamNotification)
            {
                AsyncStreamNotificationContextKernel::SPtr notificationContext;
                notificationContext = (AsyncStreamNotificationContextKernel*)context->GetParent();
                
                if (notificationContext->_ThresholdValue <= Percentage)
                {
                    bool b;
                    
                    b = RemoveActiveContextNoSpinLock(*context);
                    if (b)
                    {
#ifdef VERBOSE
                        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                                            "Threshold context completing", CompletionStatus,
                                            (std::uint64_t)context->GetMarshaller()->GetRequestId(),
                                            (std::uint64_t)this,
                                            (std::uint64_t)notificationContext->_ThresholdValue,
                                            (std::uint64_t)Percentage);
#endif
                        notificationContext->Complete(CompletionStatus);
                        //
                        // NOTE: context and notificationContext are no
                        //       longer valid.
                    } else {
                        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                                            "Threshold context not found", STATUS_NOT_FOUND,
                                            (std::uint64_t)context->GetMarshaller()->GetRequestId(),
                                            (std::uint64_t)this,
                                            (std::uint64_t)context,
                                            (std::uint64_t)context->GetMarshaller());
                    }
                }
            }
            
            context = nextContext;
        }
    }   
}

void
KtlLogStreamKernel::CancelAllThresholdContexts(
    )
{
    CheckThresholdContexts(100,                 // 100% - all get triggered
                           STATUS_CANCELLED);   // Complete with STATUS_CANCELLED
}

void
KtlLogStreamKernel::AsyncStreamNotificationContextKernel::OnCompleted(
    )
{
#if defined(UDRIVER) || defined(KDRIVER)
    //
    // Remove the ref to the log stream here so that destructor for
    // log stream will be run as part of the request completion
    // instead of when this context is destructed. This is needed so
    // that we can be sure that the log stream is cleaned up before
    // the request completes
    //
    _LogStream = nullptr;
#endif
}

void
KtlLogStreamKernel::AsyncStreamNotificationContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
    //
    // Verify parameters passed
    //
    if (_ThresholdType != KtlLogStream::AsyncStreamNotificationContext::LogSpaceUtilization)
    {
        status = STATUS_INVALID_PARAMETER;
        KTraceFailedAsyncRequest(status, this, _ThresholdType, _ThresholdValue);
        Complete(status);
        return;
    } else {
        if (_ThresholdValue > 100)
        {
            status = STATUS_INVALID_PARAMETER;
            KTraceFailedAsyncRequest(status, this, _ThresholdType, _ThresholdValue);
            Complete(status);
            return;
        }
    }

    //
    // Check for current utilitzation to see if async should
    // be completed right away.    
    std::uint32_t percentageUsed;
    status = _LogStream->_BaseLogStream->ComputeLogPercentageUsed(percentageUsed);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _ThresholdType, _ThresholdValue);
        Complete(status);
        return;
    }

    if (percentageUsed >= _ThresholdValue)
    {
        status = STATUS_SUCCESS;
#ifdef VERBOSE
        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                            "Complete Log Usage notification immediately", status, (std::uint64_t)this, _ThresholdValue, percentageUsed, 0);
#endif
        Complete(status);
        return;
    }

#ifdef UPASSTHROUGH
    _ActiveContext.GetMarshaller()->SetObjectMethod(RequestMarshaller::OBJECT_METHOD::StreamNotification);
#endif
    
    //
    // Add this to the list of contexts that are waiting
    //
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        //
        // Request must have been cancelled before we got here
        //
        KTraceFailedAsyncRequest(status, this, 0, 0);          
        Complete(status);
    }
}

void
KtlLogStreamKernel::AsyncStreamNotificationContextKernel::StartWaitForNotification(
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
KtlLogStreamKernel::AsyncStreamNotificationContextKernel::OnReuse(
    )
{
    KInvariant( ! _LogStream->_ContextList.IsOnList(&_ActiveContext));
}

void
KtlLogStreamKernel::AsyncStreamNotificationContextKernel::OnCancel(
    )
{
    ktl::StatusCode status = STATUS_CANCELLED;
    bool b;

    KTraceCancelCalled(this, false, false, _ActiveContext.GetMarshaller()->GetRequestId());
    
    // This sets the cancel flag associated with the active
    // context. If the context has not been added to the list then
    // AddActiveContext will see the flag and cancel the context.
    _LogStream->SetCancelFlag(_ActiveContext);

    b = _LogStream->RemoveActiveContext(_ActiveContext);
    if (b)
    {
#ifdef VERBOSE
        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStream->_LogStreamId),
                            "Threshold context cancelled", status,
                            (std::uint64_t)_ActiveContext.GetMarshaller()->GetRequestId(),
                            (std::uint64_t)this,
                            (std::uint64_t)_ActiveContext,
                            (std::uint64_t)_ActiveContext.GetMarshaller());
#endif
        Complete(status);
    } else {
        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStream->_LogStreamId),
                            "Threshold context not found at cancel", STATUS_NOT_FOUND,
                            (std::uint64_t)_ActiveContext.GetMarshaller()->GetRequestId(),
                            (std::uint64_t)this,
                            (std::uint64_t)&_ActiveContext,
                            (std::uint64_t)_ActiveContext.GetMarshaller());
    }
}

KtlLogStreamKernel::AsyncStreamNotificationContextKernel::AsyncStreamNotificationContextKernel()
{
}

KtlLogStreamKernel::AsyncStreamNotificationContextKernel::~AsyncStreamNotificationContextKernel()
{
}

ktl::StatusCode
KtlLogStreamKernel::CreateAsyncStreamNotificationContext(/* [out] */ AsyncStreamNotificationContext::SPtr& Context
    )
{
    ktl::StatusCode status;
    KtlLogStreamKernel::AsyncStreamNotificationContextKernel::SPtr context;

    KInvariant(_BaseLogStream != nullptr);
    
    context = _new(GetThisAllocationTag(), GetThisAllocator()) AsyncStreamNotificationContextKernel();
    if (context == nullptr)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_ActiveContext.SetParent(context.RawPtr());    
    context->_LogStream = this;

    Context = context.RawPtr();
    
    return(STATUS_SUCCESS); 
}

