// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module opensf.ktl.logger.shim;
import std;
import opensf.ktl.trace;

//************************************************************************************
//
// KtlLogStream Implementation
//
//************************************************************************************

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
    _ReservationSpaceHeld = 0;  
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
    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");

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
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }
    
}

void
KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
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
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncQueryRecordRangeContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordRangeContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Query Record async
//
void
KtlLogStreamKernel::AsyncQueryRecordContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }
    
}

void
KtlLogStreamKernel::AsyncQueryRecordContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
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
    /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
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
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncQueryRecordContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Query Records async
//
void
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }
    
}

void
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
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
    /* [in] */ KArray<RvdLogStream::RecordMetadata>& ResultsArray,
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
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncQueryRecordsContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncQueryRecordsContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Write Record
//

void
KtlLogStreamKernel::AsyncWriteContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }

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
        if (status == ktl::status::log_full)
        {
            _LogStream->CheckThresholdContexts(100);
        }
    } else {
        _LogStream->AdjustReservationSpace(-1 * _ReservationSpace);
    }
    
    _WriteOperation.EndOperation(size);
    
    Complete(status);
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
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
    // If write uses reservation space, verify that reservation space is available
    //
    if (! _LogStream->IsReservationSpaceAvailable(_ReservationSpace))
    {
        status = K_STATUS_LOG_RESERVE_TOO_SMALL;
        KTraceFailedAsyncRequest(status, this, _ReservationSpace, _LogStream->_ReservationSpaceHeld);
        Complete(status);
        return;
    }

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
    
    //
    // Copy metadata from its KIoBuffer into a KBuffer as the
    // current RvdLogger wants a KBuffer.
    //
    KBuffer::SPtr metaDataKBuffer;
    KIoBufferElement::SPtr ioBufferElement;
    KIoBufferView::SPtr ioBufferView;
    std::uint32_t offset;
    std::byte* buffer;
    std::uint32_t metaDataSize = _MetaDataBuffer->QuerySize();

    if (metaDataSize < _LogStream->QueryReservedMetadataSize())
    {
        //
        // Caller did not pass a metadata buffer large enough
        // for our header so fail this request
        //
        status = ktl::status::buffer_too_small;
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
        status = ktl::status::invalid_parameter;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;     
    }

    std::uint32_t bytesToSkip = _LogStream->_CoreLoggerMetadataOverhead;
    if (metaDataSize < bytesToSkip)
    {
        ktl::Invariant(false, "false");
        Complete(ktl::status::integer_overflow);
        return;
    }
    status = KBuffer::Create(metaDataSize - bytesToSkip,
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
    buffer = static_cast<std::byte*>(metaDataKBuffer->GetBuffer());

    //
    // Although the core logger overhead is included in the KIoBuffer
    // created by the caller, the core logger will pre-pend its own
    // overhead so we do not want to provide space in the buffer we pass on to it.
    //
    for (ioBufferElement = _MetaDataBuffer->First();
         (ioBufferElement);
         ioBufferElement = _MetaDataBuffer->Next(*ioBufferElement))
    {
        std::uint32_t bytesToCopy = ioBufferElement->QuerySize() - bytesToSkip;

        KMemCpySafe(
            &buffer[offset],
            metaDataKBuffer->QuerySize() - offset,
            (std::byte*)(ioBufferElement->GetBuffer()) + bytesToSkip,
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
        ktl::DebugAssert([&] { return _LogSpaceRemaining != nullptr; });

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
    ktl::kasync::InplaceStartAwaiter awaiter(*this, ParentAsyncContext, nullptr);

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
    ktl::kasync::InplaceStartAwaiter awaiter(*this, ParentAsyncContext, nullptr);

    status = co_await awaiter;
    co_return status;
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::OnReuse(
    )
{
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncWriteContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncWriteContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;
    context->_WriteOperation.SetInstrumentedComponent(*_WriteIC);
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Allocate Reservation Context
//
void
KtlLogStreamKernel::AsyncReservationContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }
    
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
        _LogStream->AdjustReservationSpace(_ReservationDelta);      
    }

    Complete(status);
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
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

    StartUpdateReservation((std::int64_t)ReservationSize, ParentAsyncContext, CallbackPtr);
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::StartContractReservation(
    /* [in] */ std::uint64_t ReservationSize,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    std::int64_t reservationSize = -1 * ((std::int64_t)ReservationSize);
    StartUpdateReservation(reservationSize, ParentAsyncContext, CallbackPtr);   
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::OnReuse(
    )
{
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncReservationContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncReservationContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_LogStream = this;
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

std::uint64_t
KtlLogStreamKernel::QueryReservationSpace()
{
    std::uint64_t reservationSpace = 0;

    reservationSpace = _ReservationSpaceHeld;
    
    return(reservationSpace);
}

//
// Read Record
//
void
KtlLogStreamKernel::AsyncReadContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }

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

    if (metaDataSize > std::numeric_limits<std::uint32_t>::max() - bytesToSkip)
    {
        ktl::Invariant(false, "false");
        Complete(ktl::status::integer_overflow);
        return;
    }
    status = KIoBuffer::CreateSimple(metaDataSize + bytesToSkip,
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
        (std::byte*)(metaDataBuffer) + bytesToSkip,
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
    status = KtlLogVerify::VerifyRecordCallback((std::byte const * const)_MetaDataKBuffer->GetBuffer(),
                                                    _MetaDataKBuffer->QuerySize(),
                                                    *_IoBuffer);

    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    Complete(ktl::status::success);
}

void
KtlLogStreamKernel::AsyncReadContextKernel::OnStart(
    )
{
    ktl::StatusCode status;
    
    ktl::Invariant(_ReadType != RvdLogStream::AsyncReadContext::ReadTypeNotSpecified,
        "_ReadType != RvdLogStream::AsyncReadContext::ReadTypeNotSpecified");

    _IsOnActiveList = false;
    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
        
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
    _ActualReadAsnPtr = nullptr;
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
    ktl::kasync::InplaceStartAwaiter awaiter(*this, ParentAsyncContext, nullptr);

    status = co_await awaiter;
    co_return status;
}

void
KtlLogStreamKernel::AsyncReadContextKernel::OnReuse(
    )
{
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
    _ReadType = RvdLogStream::AsyncReadContext::ReadTypeNotSpecified;
}

void
KtlLogStreamKernel::AsyncReadContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncReadContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Multi Record Read Record
// 
void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }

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
        if (status == ktl::status::not_found)
        {
            KDbgCheckpointWDataInformational(KLoggerUtilities::ActivityIdFromStreamId(_LogStream->_LogStreamId),
                                "AsyncMultiRecordReadContextUser", status, (std::uint64_t)this, _RecordAsn.Get(), 0, 0);
        } else {        
            KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), 0);
        }
                
        Complete(status);
        return;
    }

    Complete(ktl::status::success);
}

void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnStart(
    )
{
    ktl::StatusCode status;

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
        status = ktl::status::invalid_parameter;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    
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

ktl::Awaitable<ktl::StatusCode>
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::ReadAsync(
    /* [in] */ KtlLogAsn RecordAsn,
    /* [in][out] */ KIoBuffer& MetaDataBuffer,
    /* [in][out] */ KIoBuffer& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*this, ParentAsyncContext, nullptr);

    _RecordAsn = RecordAsn;
    _MetaDataBuffer = &MetaDataBuffer;
    _IoBuffer = &IoBuffer;

    status = co_await awaiter;
    co_return status;
}

void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnReuse(
    )
{
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncMultiRecordReadContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncMultiRecordReadContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Truncate
//
void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }

}

void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnStart(
    )
{
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
    _LogStream->_BaseLogStream->Truncate(_TruncationPoint,
                                         _PreferredTruncationPoint);
    
    Complete(ktl::status::success);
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

    StartTruncate(TruncationPoint, PreferredTruncationPoint, nullptr, nullptr);
}

void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnReuse(
    )
{
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncTruncateContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncTruncateContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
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
        KTraceOutOfMemory( 0, ktl::status::insufficient_resources, 0, 0, 0);
        return(ktl::status::insufficient_resources);
    }

    b = guidString->FromGUID(_DiskId);
    if (! b)
    {
        return(ktl::status::unsuccessful);
    }

    b = guidString->SetNullTerminator();
    if (! b)
    {
        return(ktl::status::unsuccessful);
    }   
        
    FileName = L"\\GLOBAL??\\Volume";
    FileName += static_cast<opensf::utf16::code_unit*>(*guidString);

    QueryLogStreamId(logStreamId);
    logStreamGuid = logStreamId.GetReference();
    
    b = guidString->FromGUID(logStreamGuid);
    if (! b)
    {
        return(ktl::status::unsuccessful);
    }

    b = guidString->SetNullTerminator();
    if (! b)
    {
        return(ktl::status::unsuccessful);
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
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }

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

    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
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
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
    _AsyncWriteFileContext->Reuse();
}

void
KtlLogStreamKernel::AsyncWriteMetadataContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncWriteMetadataContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    status = _BaseLogStream->CreateAsyncWriteMetadataContext(context->_AsyncWriteFileContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_LogStream = this;
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Read Metadata
//
void
KtlLogStreamKernel::AsyncReadMetadataContextKernel::OnCompleted(
    )
{
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }
    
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
        
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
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
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
    _AsyncReadFileContext->Reuse();
}

void
KtlLogStreamKernel::AsyncReadMetadataContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncReadMetadataContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    status = _BaseLogStream->CreateAsyncReadMetadataContext(context->_AsyncReadFileContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_LogStream = this;
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Read Metadata
//
void
KtlLogStreamKernel::AsyncIoctlContextKernel::OnCompleted(
    )
{    
    if (_IsOnActiveList)
    {
        bool b = _LogStream->RemoveActiveContext(_ActiveContext);
        ktl::Invariant(b, "b");
    }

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
        
    _IsOnActiveList = false;
    ktl::StatusCode status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    _IsOnActiveList = true;
    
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
    ktl::kasync::InplaceStartAwaiter awaiter(*this, ParentAsyncContext, nullptr);
    
    status = co_await awaiter;
    co_return status;
}

void
KtlLogStreamKernel::AsyncIoctlContextKernel::OnReuse(
    )
{
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
    _AsyncIoctlContext->Reuse();
}

void
KtlLogStreamKernel::AsyncIoctlContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncIoctlContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }
    
    status = _BaseLogStream->CreateAsyncIoctlContext(context->_AsyncIoctlContext);
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }
    
    context->_LogStream = this;
    
    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}

//
// Close Stream
//
void
KtlLogStreamKernel::AsyncCloseContextKernel::OnCompleted(
    )
{
    
    _BaseAsyncCloseStream = nullptr;
    
    if (_CloseCallbackPtr)
    {
        _CloseCallbackPtr(_ParentAsyncContext,
            *up_cast<KtlLogStream, KtlLogStreamKernel>(_LogStream),
            Status());
    }
    
    _LogStream->_LogContainer->RemoveActiveContext(_LogStream->_ActiveContext);
    _LogStream->_IsOnContainerActiveList = false;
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
            {
                std::lock_guard guard(_LogStream->_ThisLock);
                if (_LogStream->_IsClosed)
                {
                    //
                    // Since this shim object was already closed there
                    // is nothing to do
                    //
                    _State = Completed;
                    Complete(ktl::status::object_no_longer_exists);
                    return;
                }
                
                //
                // Indicate that the stream is closed and no new requests should be
                // added
                //
                _LogStream->_IsClosed = true;

                _LogStream->_ReservationSpaceHeld = 0;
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
                Status = ktl::status::object_no_longer_exists;
                KTraceFailedAsyncRequest(Status, this, _State, 0);
                _State = CompletedWithError;
                Complete(Status);
                return;
            }
            
            break;
        }

        case CloseOverlayStream:
        {
            Complete(ktl::status::success);
            break;
        }

        default:
        {
            ktl::Invariant(false, "false");
            
            KTraceFailedAsyncRequest(Status, this, _State, 0);
            
            _State = CompletedWithError;
            Complete(ktl::status::unsuccessful);
            return;
        }
    }           
}

void
KtlLogStreamKernel::AsyncCloseContextKernel::OnStart(
    )
{
    _State = Initial;
    
    FSMContinue(ktl::status::success);
}

void
KtlLogStreamKernel::AsyncCloseContextKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
    )
{
    Start(ParentAsyncContext, CallbackPtr); 
}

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

void
KtlLogStreamKernel::AsyncCloseContextKernel::OperationCompletion(
    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
    /* [in] */ KAsyncContextBase& Async
    )
{
    static_cast<void>(ParentAsync);
    FSMContinue(Async.Status());
}

ktl::Awaitable<ktl::StatusCode>
KtlLogStreamKernel::AsyncCloseContextKernel::CloseAsync(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
    )
{
    ktl::StatusCode status;
    ktl::kasync::InplaceStartAwaiter awaiter(*this, ParentAsyncContext, nullptr);

    status = co_await awaiter;
    co_return status;
}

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
    _CloseCallbackPtr = nullptr;
    _ParentAsyncContext = nullptr;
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

    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncCloseContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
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
    
    return(ktl::status::success);
}

ktl::StatusCode
KtlLogStreamKernel::StartClose(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
)
{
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
}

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

//
// StreamNotification
//
ktl::StatusCode
KtlLogStreamKernel::AddActiveContext(
    /* [in] */ ActiveContext& Context
)
{
    std::lock_guard guard(_ThisLock);
    ktl::Invariant(!_ContextList.IsOnList(&Context), "!_ContextList.IsOnList(&Context)");
    if (_IsClosed)
    {
#ifdef VERBOSE
        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                            "Stream Already Closed", ktl::status::object_no_longer_exists,
                            Context.GetRequestId(), (std::uint64_t)this, (std::uint64_t)&Context, 0);
#endif
        return ktl::status::object_no_longer_exists;
    }
    return _ContextList.Add(&Context);
}

bool
KtlLogStreamKernel::RemoveActiveContext(
    /* [in] */ ActiveContext& Context
)
{
    std::lock_guard guard(_ThisLock);
    return _ContextList.Remove(&Context);
}

void
KtlLogStreamKernel::CheckThresholdContexts(
    /* [in] */ std::uint32_t Percentage,
    /* [in] */ ktl::StatusCode CompletionStatus
)
{
    std::lock_guard guard(_ThisLock);
    for (auto* context = _ContextList.PeekHead(); context;)
    {
        auto* next = _ContextList.Next(context);
        auto* notification = static_cast<AsyncStreamNotificationContextKernel*>(context->Notification());
        if (notification && notification->_ThresholdValue <= Percentage)
        {
            AsyncStreamNotificationContextKernel::SPtr pending = notification;
            bool removed = _ContextList.Remove(context);
            ktl::Invariant(removed, "removed");
#ifdef VERBOSE
            KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                                "Threshold context completing", CompletionStatus,
                                context->GetRequestId(), (std::uint64_t)this, pending->_ThresholdValue, Percentage);
#endif
            pending->Complete(CompletionStatus);
        }
        context = next;
    }
}

void
KtlLogStreamKernel::CancelAllThresholdContexts(
    )
{
    CheckThresholdContexts(100,                 // 100% - all get triggered
                           ktl::status::cancelled);   // Complete with STATUS_CANCELLED
}

void
KtlLogStreamKernel::AsyncStreamNotificationContextKernel::OnCompleted(
    )
{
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
        status = ktl::status::invalid_parameter;
        KTraceFailedAsyncRequest(status, this, _ThresholdType, _ThresholdValue);
        Complete(status);
        return;
    } else {
        if (_ThresholdValue > 100)
        {
            status = ktl::status::invalid_parameter;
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
        status = ktl::status::success;
#ifdef VERBOSE
        KDbgCheckpointWData(KLoggerUtilities::ActivityIdFromStreamId(_LogStreamId),
                            "Complete Log Usage notification immediately", status, (std::uint64_t)this, _ThresholdValue, percentageUsed, 0);
#endif
        Complete(status);
        return;
    }

    status = _LogStream->AddActiveContext(_ActiveContext);
    if (! ktl::status::succeeded(status))
    {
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
    ktl::Invariant(! _LogStream->_ContextList.IsOnList(&_ActiveContext),
        "! _LogStream->_ContextList.IsOnList(&_ActiveContext)");
}

void
KtlLogStreamKernel::AsyncStreamNotificationContextKernel::OnCancel(
    )
{
    KTraceCancelCalled(this, false, false, _ActiveContext.GetRequestId());

    // KTL dispatches OnCancel after OnStart. Only the list removal winner completes the wait.
    if (_LogStream->RemoveActiveContext(_ActiveContext))
    {
        Complete(ktl::status::cancelled);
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

    ktl::Invariant(_BaseLogStream != nullptr, "_BaseLogStream != nullptr");
    
    context = new (GetThisAllocationTag(), GetThisAllocator()) AsyncStreamNotificationContextKernel();
    if (context == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory( 0, status, _BaseLogStream.RawPtr(), GetThisAllocationTag(), 0);
        return(status);
    }

    status = context->Status();
    if (!ktl::status::succeeded(status))
    {
        return(status);
    }

    context->_LogStream = this;

    Context.Attach(context.Detach());
    
    return(ktl::status::success);
}
