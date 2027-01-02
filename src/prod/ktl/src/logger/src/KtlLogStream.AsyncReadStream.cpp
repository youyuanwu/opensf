/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogStream.AsyncReadStream.cpp

    Description:
      RvdLogStream::AsyncReadStream implementation.

    History:
      PengLi/Richhas        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;

// BUG, richhas, xxxxx, add detection for STATUS_DELETE_PENDING 



//** RvdLogStreamImp::AsyncReadStream imp
class RvdLogStreamImp::AsyncReadStream : public RvdLogStream::AsyncReadContext
{
    friend void ::_delete<AsyncReadStream>(AsyncReadStream*);
    ~AsyncReadStream() override;

public:
    using SPtr = KSharedPtr<AsyncReadStream>;
    using CSPtr = KSharedPtr<AsyncReadStream const>;

    void
    StartRead(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out] */ KBuffer::SPtr& MetaDataBuffer,
        /* [out] */ KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartRead(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ ReadType Type,
        /* [out][optional] */ RvdLogAsn* const ActualRecordAsn,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out] */ KBuffer::SPtr& MetaDataBuffer,
        /* [out] */ KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;
    
    AsyncReadStream(RvdLogStreamImp* const Owner);

private:
    void
    OnStart() override;

    void
    DoComplete(ktl::StatusCode Status);

    void
    HeaderReadCompletion(
        KAsyncContextBase* const Parent, 
        KAsyncContextBase& CompletingSubOp);

private:
    RvdLogStreamImp::SPtr                   _Stream;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _Log;           // The following reference validity is maintained
        LogStreamDescriptor&                _StreamDesc;    // because these are sub-structs of RvdOnDiskLog
    KAsyncContextBase::SPtr                 _ReadOp0;
    KAsyncContextBase::SPtr                 _ReadOp1;
    CompletionCallback                      _HeaderReadCompletion;


    // Per operation parameters:
    RvdLogAsn                           _RecordAsn;
    RvdLogAsn*                          _OptResultRecordAsn;
    std::uint64_t*                          _OptResultVersion;
    KBuffer::SPtr*                      _ResultMetaDataBuffer; 
    KIoBuffer::SPtr*                    _ResultIoBuffer;
    ReadType                            _Type;

    // Per operation working state:
    ReadType _ReadType; 
    KIoBuffer::SPtr                     _WorkingIoBuffer0;
    KIoBufferElement::SPtr              _HeaderBuffer;
        RvdLogUserRecordHeader*         _UserRecordHeader;
    KIoBuffer::SPtr                     _WorkingIoBuffer1;
    RvdLogLsn                           _RecordLsn;
    bool _DoingSplitRead;
    std::uint32_t                               _NumberOfReads;
    std::uint32_t                               _NumberOfReadFailures;
    ktl::StatusCode                            _FirstReadFailure;
};


RvdLogStreamImp::AsyncReadStream::AsyncReadStream(RvdLogStreamImp* const Owner)
    :   _Stream(Owner),
        _Log(Owner->_Log),
        _StreamDesc(Owner->_LogStreamDescriptor)
{
    _HeaderReadCompletion = KAsyncContextBase::CompletionCallback(this, &AsyncReadStream::HeaderReadCompletion);

    ktl::StatusCode status = _Log->_BlockDevice->AllocateReadContext(_ReadOp0, KTL_TAG_LOGGER);
    if (ktl::status::succeeded(status))
    {
        status = _Log->_BlockDevice->AllocateReadContext(_ReadOp1, KTL_TAG_LOGGER);
    }

    if (!ktl::status::succeeded(status))
    {
        SetConstructorStatus(status);
    }
}

RvdLogStreamImp::AsyncReadStream::~AsyncReadStream()
{
}

ktl::StatusCode
RvdLogStreamImp::CreateAsyncReadContext(/* [out] */ RvdLogStream::AsyncReadContext::SPtr& Context)
{
    Context = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncReadStream(this);
    if (!Context)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Context->Status();
    if (!ktl::status::succeeded(status))
    {
        Context.Reset();
    }
    return status;    
}

void
RvdLogStreamImp::AsyncReadStream::StartRead(
    /* [in] */ RvdLogAsn RecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ KBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _RecordAsn = RecordAsn;
    _OptResultRecordAsn = nullptr;
    _OptResultVersion = Version;
    _ResultMetaDataBuffer = &MetaDataBuffer;
    _ResultIoBuffer = &IoBuffer;
    _Type = ReadExactRecord;

    // Clear results
    MetaDataBuffer.Reset();
    IoBuffer.Reset();
    if (Version != nullptr)
    {
        *Version = 0;
    }

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogStreamImp::AsyncReadStream::StartRead(
    /* [in] */ RvdLogAsn RecordAsn,
    /* [in] */ ReadType Type,
    /* [out][optional] */ RvdLogAsn* ActualRecordAsn,
    /* [out][optional] */ std::uint64_t* const Version,
    /* [out] */ KBuffer::SPtr& MetaDataBuffer,
    /* [out] */ KIoBuffer::SPtr& IoBuffer,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _RecordAsn = RecordAsn;
    _OptResultVersion = Version;
    _OptResultRecordAsn = ActualRecordAsn;
    _ResultMetaDataBuffer = &MetaDataBuffer;
    _ResultIoBuffer = &IoBuffer;
    _Type = Type;

    // Clear results
    MetaDataBuffer.Reset();
    IoBuffer.Reset();
    if (Version != nullptr)
    {
        *Version = 0;
    }

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogStreamImp::AsyncReadStream::DoComplete(ktl::StatusCode Status)
{
    _WorkingIoBuffer0.Reset();
    _WorkingIoBuffer1.Reset();
    _HeaderBuffer.Reset();
    _UserRecordHeader = nullptr;

    Complete(Status);
}

void
RvdLogStreamImp::AsyncReadStream::OnStart()
//
// Continued from StartRead
{
    std::uint64_t version;
    RvdLogStream::RecordDisposition rd;
    std::uint32_t ioBufferSizeHint;

    switch(_Type)
    {
        case ReadExactRecord:
        {
            _StreamDesc.AsnIndex.GetAsnInformation(
                _RecordAsn,
                version,
                rd,
                _RecordLsn,
                ioBufferSizeHint);
            break;
        }

        case ReadPreviousRecord:
        {
            _StreamDesc.AsnIndex.GetPreviousAsnInformation(
                _RecordAsn,
                version,
                rd,
                _RecordLsn,
                ioBufferSizeHint);
            break;
        }

        case ReadNextRecord:
        {
            _StreamDesc.AsnIndex.GetNextAsnInformation(
                _RecordAsn,
                version,
                rd,
                _RecordLsn,
                ioBufferSizeHint);
            break;
        }

        case ReadContainingRecord:
        {
            _StreamDesc.AsnIndex.GetContainingAsnInformation(
                _RecordAsn,
                version,
                rd,
                _RecordLsn,
                ioBufferSizeHint);
            break;
        }

        case ReadNextFromSpecificAsn:
        {
            _StreamDesc.AsnIndex.GetNextFromSpecificAsnInformation(
                                                            _RecordAsn,
                                                            version,
                                                            rd,
                                                            _RecordLsn,
                                                            ioBufferSizeHint);
            break;

        }

        case ReadPreviousFromSpecificAsn:
        {
            _StreamDesc.AsnIndex.GetPreviousFromSpecificAsnInformation(
                _RecordAsn,
                version,
                rd,
                _RecordLsn,
                ioBufferSizeHint);
            break;
        }

        default:
        {
            DoComplete(ktl::status::invalid_parameter);
            return;         
        }
    }

    if ((rd != RvdLogStream::RecordDisposition::eDispositionPersisted) ||
        (_RecordAsn <= _StreamDesc.TruncationPoint))
    {
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordAsn.Get(), _StreamDesc.TruncationPoint.Get());
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordAsn.Get(), rd);
        DoComplete(ktl::status::not_found);
        return;
    }

    if ((_RecordLsn > _Log->_HighestCompletedLsn) 
        || (_RecordLsn < _StreamDesc.Info.LowestLsn) 
        || (_RecordLsn > _StreamDesc.Info.HighestLsn))
    {
        // record is out of current phy range of the log stream
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordLsn.Get(), _Log->_HighestCompletedLsn.Get());
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordLsn.Get(), _StreamDesc.Info.LowestLsn.Get());
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordLsn.Get(), _StreamDesc.Info.HighestLsn.Get());
        DoComplete(ktl::status::not_found);
        return;
    }

    //
    // Return ASN actually read
    //
    if (_OptResultRecordAsn != nullptr)
    {
        *_OptResultRecordAsn = _RecordAsn;
    }

    //** Record Id appears valid at this point, start the read of the header. Plan the overall read
    // which could require two reads if the record is split across EOF boundary.
    std::uint32_t firstSegmentLength;
    std::uint64_t firstSegmentOffset = _Log->ToFileAddress(_RecordLsn, ioBufferSizeHint, firstSegmentLength);
    std::uint64_t secondSegmentOffset = 0;

    _DoingSplitRead = (_NumberOfReads = ((firstSegmentLength == ioBufferSizeHint) ? 1 : 2)) == 2;
    if (_DoingSplitRead)
    {
        secondSegmentOffset = _Log->ToFileAddress(_RecordLsn + firstSegmentLength);
    }
    _NumberOfReadFailures = 0;
    _FirstReadFailure = ktl::status::success;

    ktl::StatusCode status = _Log->_BlockDevice->Read(
        firstSegmentOffset,
        firstSegmentLength,
        _WorkingIoBuffer0, 
        _HeaderReadCompletion, 
        this, 
        _ReadOp0);

    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordAsn.Get(), firstSegmentOffset);
        DoComplete(status);
        return;
    }

    if (_DoingSplitRead)
    {
        status = _Log->_BlockDevice->Read(
            secondSegmentOffset,
            ioBufferSizeHint - firstSegmentLength,
            _WorkingIoBuffer1, 
            _HeaderReadCompletion, 
            this, 
            _ReadOp1);

        if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordAsn.Get(), secondSegmentOffset);
            DoComplete(status);
            return;
        }
    }

    // Continued @ HeaderReadCompletion
}

//* Helper for walking thru a KIoBuffer set (2 max)
struct KIoBuffersCursor
{
    KIoBuffersCursor(KIoBuffersCursor const&) = delete;
    KIoBuffersCursor& operator=(KIoBuffersCursor const&) = delete;

public:
    KIoBuffersCursor(KIoBuffer::SPtr* const First, KIoBuffer::SPtr* const Second = nullptr)
        :   _KIoBuffer0(First),
            _KIoBuffer1(Second)
    {
        Reset();
    }

    std::uint32_t
    QuerySize()
    {
        return (KIoBuffer1() != nullptr) ? (KIoBuffer1()->QuerySize() + KIoBuffer0()->QuerySize()) : 
                                            KIoBuffer0()->QuerySize();
    }

    void
    Reset()
    {
        _CurrentKIoBuffer = KIoBuffer0();
        _CurrentElement = _CurrentKIoBuffer->First();
        ktl::Invariant(_CurrentElement != nullptr, "_CurrentElement != nullptr");
        _CurrentElementSize = _CurrentElement->QuerySize();
        _CurrentOffset = 0;
        _CurrentElementRemainingSize = _CurrentElementSize;
    }

    bool
    SeekForward(std::uint32_t By)
    {
        while ((By > 0) && (_CurrentElement != nullptr))
        {
            std::uint32_t todo = std::min(By, _CurrentElementRemainingSize);
            By -= todo;
            _CurrentOffset += todo;
            _CurrentElementRemainingSize -= todo;
            if (_CurrentElementRemainingSize == 0)
            {
                _CurrentElement = _CurrentKIoBuffer->Next(*_CurrentElement);
                if (_CurrentElement == nullptr)
                {
                    if (_CurrentKIoBuffer != KIoBuffer1())
                    {
                        _CurrentKIoBuffer = KIoBuffer1();
                        _CurrentElement = (_CurrentKIoBuffer != nullptr) ? _CurrentKIoBuffer->First() : nullptr;
                    }
                }

                _CurrentElementSize = (_CurrentElement != nullptr) ? _CurrentElement->QuerySize() : 0;
                _CurrentElementRemainingSize = _CurrentElementSize;
            }
        }

        return (By == 0);
    }

    void
    SeekTo(std::uint32_t Offset)
    {
        Reset();
        SeekForward(Offset);
    }

    void
    SeekToNextSegment()
    {
        SeekForward(_CurrentElementRemainingSize);
    }

    void*
    GetCurrentSegmentAddress(std::uint32_t& RemainingSize)
    {
        return ((std::byte*)_CurrentElement->GetBuffer()) +
                (_CurrentElementSize - (RemainingSize = _CurrentElementRemainingSize));
    }

    KIoBufferElement&
    GetCurrentSegmentElement(std::uint32_t& RemainingSize)
    {
        RemainingSize = _CurrentElementRemainingSize;
        return *_CurrentElement;
    }

    std::uint32_t
    CurrentOffset()
    {
        return _CurrentOffset;
    }

private:
    KIoBuffersCursor() 
    :   _KIoBuffer0(nullptr),
        _KIoBuffer1(nullptr)
    {}

    KIoBuffer* 
    KIoBuffer0()
    {
        return ((_KIoBuffer0 == nullptr) || (!_KIoBuffer0)) ? nullptr : (*_KIoBuffer0).RawPtr();
    }

    KIoBuffer* 
    KIoBuffer1()
    {
        return ((_KIoBuffer1 == nullptr) || (!_KIoBuffer1)) ? nullptr : (*_KIoBuffer1).RawPtr();
    }

private:
    KIoBuffer::SPtr* const  _KIoBuffer0;
    KIoBuffer::SPtr* const  _KIoBuffer1;
    KIoBuffer*              _CurrentKIoBuffer;
    KIoBufferElement*       _CurrentElement;
    std::uint32_t                   _CurrentElementSize;
    std::uint32_t                   _CurrentElementRemainingSize;
    std::uint32_t                   _CurrentOffset;
};

void
RvdLogStreamImp::AsyncReadStream::HeaderReadCompletion(
    KAsyncContextBase* const Parent, 
    KAsyncContextBase& CompletingSubOp)
//
// Continued from OnStart()
{
    static_cast<void>(Parent);

    ktl::DebugAssert([&] { return _NumberOfReads > 0; });
    _NumberOfReads--;

    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        _NumberOfReadFailures++;
        if (_FirstReadFailure == ktl::status::success)
        {
            _FirstReadFailure = status;
        }

        KTraceFailedAsyncRequest(status, &CompletingSubOp, 0, 0);
    }

    if (_NumberOfReads != 0)
    {
        return;
    }

    if (_NumberOfReadFailures > 0)
    {
        DoComplete(_FirstReadFailure);
        return;
    }

    // Do basic header validation
    ktl::DebugAssert([&] { return _WorkingIoBuffer0->QuerySize() >= RvdLogUserRecordHeader::ComputeSizeOnDisk(0); });
    _HeaderBuffer = _WorkingIoBuffer0->First();
    _UserRecordHeader = (RvdLogUserRecordHeader*)_HeaderBuffer->GetBuffer();

    if ((std::memcmp(_UserRecordHeader->LogSignature, _Log->_LogSignature,
            RvdLogUserRecordHeader::LogSignatureSize) != 0)                                        ||
        (_UserRecordHeader->Reserved1 != 0)                                                         ||
        (_UserRecordHeader->Lsn != _RecordLsn)                                                      ||
        (_UserRecordHeader->LogId != _Log->_LogId)                                                  ||
        (_UserRecordHeader->LogStreamId != _StreamDesc.Info.LogStreamId)                            ||
        (_UserRecordHeader->LogStreamType != _StreamDesc.Info.LogStreamType)                        ||
        (_UserRecordHeader->Asn != _RecordAsn)                                                      ||
        (_UserRecordHeader->RecordType != RvdLogUserRecordHeader::Type::UserRecord)                 ||
        ((_UserRecordHeader->ThisHeaderSize % RvdDiskLogConstants::BlockSize) != 0)                 ||
        (_UserRecordHeader->MetaDataSize > _Log->_Config.GetMaxMetadataSize())                      ||
        (_UserRecordHeader->IoBufferSize > _Log->_Config.GetMaxIoBufferSize()))
    {
        KTraceFailedAsyncRequest(K_STATUS_LOG_STRUCTURE_FAULT, this, _RecordAsn.Get(),  _UserRecordHeader->Asn.Get());
        DoComplete(K_STATUS_LOG_STRUCTURE_FAULT);
        return;
    }

    std::uint32_t totalRecordSizeOnDisk = RvdLogUserRecordHeader::ComputeSizeOnDisk(_UserRecordHeader->GetSizeOfUserMetaData())
                                  + _UserRecordHeader->IoBufferSize;
    if (totalRecordSizeOnDisk > _Log->_Config.GetMaxRecordSize())
    {
        KTraceFailedAsyncRequest(ktl::status::data_error, this, _RecordAsn.Get(), totalRecordSizeOnDisk);
        KTraceFailedAsyncRequest(ktl::status::data_error, this, _RecordAsn.Get(), _Log->_Config.GetMaxRecordSize());
        DoComplete(ktl::status::data_error);
        return;
    }

    std::uint64_t               savedHeaderChecksum = _UserRecordHeader->ThisBlockChecksum;
    std::uint64_t               partialMetadataAndHeaderChecksum = 0;
    KIoBuffersCursor        bufferCursor(&_WorkingIoBuffer0, &_WorkingIoBuffer1);
    std::uint32_t                   sizeToChksum = _UserRecordHeader->MetaDataSize
                                            + (sizeof(RvdLogRecordHeader) 
                                               - (sizeof _UserRecordHeader->LsnChksumBlock));

    if (sizeToChksum > (bufferCursor.QuerySize() - sizeof(_UserRecordHeader->LsnChksumBlock)))
    {
        KTraceFailedAsyncRequest(K_STATUS_LOG_STRUCTURE_FAULT, this, _RecordAsn.Get(), sizeToChksum);          
        DoComplete(K_STATUS_LOG_STRUCTURE_FAULT);
        return;     
    }

    
    // Checksum header and metadata
    bufferCursor.SeekForward(sizeof _UserRecordHeader->LsnChksumBlock);
    _UserRecordHeader->ThisBlockChecksum = 0;

#pragma warning(disable:4127)   // C4127: conditional expression is constant
    while (true)
    {
        std::uint32_t todo;
        void* nextSrcPtr = bufferCursor.GetCurrentSegmentAddress(todo);
        todo = std::min(todo, sizeToChksum);

        partialMetadataAndHeaderChecksum = KChecksum::Crc64(nextSrcPtr, todo, partialMetadataAndHeaderChecksum);
        sizeToChksum -= todo;
        if (sizeToChksum > 0)
        {
            if (!bufferCursor.SeekForward(todo))
            {
                ktl::Invariant(false, "false");
            }
        }
        else
        {
            break;
        }
    }
    _UserRecordHeader->ThisBlockChecksum = savedHeaderChecksum;

    partialMetadataAndHeaderChecksum = KChecksum::Crc64(
        _UserRecordHeader, 
        (sizeof(_UserRecordHeader->LsnChksumBlock)), 
        partialMetadataAndHeaderChecksum);

    if (partialMetadataAndHeaderChecksum != savedHeaderChecksum)
    {
        DoComplete(ktl::status::crc_error);
        return;
    }

    if (totalRecordSizeOnDisk > bufferCursor.QuerySize())
    {
        DoComplete(ktl::status::buffer_too_small);
        return;
    };

    //** Record (physical) requested has been read... 
    if (_RecordAsn <= _StreamDesc.TruncationPoint)
    {
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordAsn.Get(), _StreamDesc.TruncationPoint.Get());
        DoComplete(ktl::status::not_found);
        return;
    }

    if ((_RecordLsn > _Log->_HighestCompletedLsn) 
        || (_RecordLsn < _StreamDesc.Info.LowestLsn) 
        || (_RecordLsn > _StreamDesc.Info.HighestLsn))
    {
        // record is out of current phy range of the log stream
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _RecordAsn.Get(), _RecordLsn.Get());
        KTraceFailedAsyncRequest(ktl::status::not_found, this, _StreamDesc.Info.LowestLsn.Get(), _StreamDesc.Info.HighestLsn.Get());
        DoComplete(ktl::status::not_found);
        return;
    }


    //** Return user metadata
    std::uint32_t sizeOfUserMetaData = _UserRecordHeader->GetSizeOfUserMetaData();
    status = KBuffer::Create(
        sizeOfUserMetaData, 
        *_ResultMetaDataBuffer, 
        GetThisAllocator(),
        KTL_TAG_LOGGER);

    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), sizeOfUserMetaData);        
        DoComplete(status);
        return;
    }

    bufferCursor.SeekTo(sizeof(RvdLogUserRecordHeader));
    std::byte* destUserMetaDataPtr = (std::byte*)(*_ResultMetaDataBuffer)->GetBuffer();
    
    while (sizeOfUserMetaData > 0)
    {
        std::uint32_t todo;
        void* srcUserMetaDataPtr = bufferCursor.GetCurrentSegmentAddress(todo);
        todo = std::min(todo, sizeOfUserMetaData);

        if (todo > 0)
        {
            KMemCpySafe(destUserMetaDataPtr, sizeOfUserMetaData, srcUserMetaDataPtr, todo);
        }

        destUserMetaDataPtr += todo;
        sizeOfUserMetaData -= todo;
        if (!bufferCursor.SeekForward(todo))
        {
            ktl::Invariant(false, "false");
        }
    }

    // return iobuffer payload to user
    status = KIoBuffer::CreateEmpty(*_ResultIoBuffer, GetThisAllocator(), KTL_TAG_LOGGER);
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), 0);     
        (*_ResultMetaDataBuffer).Reset();
        DoComplete(status);
        return;
    }

    std::uint32_t ioBufferSize = _UserRecordHeader->IoBufferSize;
    bufferCursor.SeekForward(_UserRecordHeader->ThisHeaderSize - bufferCursor.CurrentOffset());
    while (ioBufferSize > 0)
    {
        std::uint32_t               currentSegmentSize;
        KIoBufferElement*   currentElement = &(bufferCursor.GetCurrentSegmentElement(currentSegmentSize));
        currentSegmentSize = std::min(currentSegmentSize, ioBufferSize);

        KIoBufferElement::SPtr nextElementToAdd;
        status = KIoBufferElement::CreateReference(
            *currentElement,
            currentElement->QuerySize() - currentSegmentSize, 
            currentSegmentSize, 
            nextElementToAdd,
            GetThisAllocator(),
            KTL_TAG_LOGGER);

        if (!ktl::status::succeeded(status))
        {
            (*_ResultMetaDataBuffer).Reset();
            (*_ResultIoBuffer).Reset();
            KTraceFailedAsyncRequest(status, this, _RecordAsn.Get(), 0);     
            DoComplete(status);
            return;
        }

        (*_ResultIoBuffer)->AddIoBufferElement(*nextElementToAdd);
        if (!bufferCursor.SeekForward(currentSegmentSize))
        {
            ktl::Invariant(false, "false");
        }
        ioBufferSize -= currentSegmentSize;
    }

    if (_OptResultVersion != nullptr)
    {
        (*_OptResultVersion) = _UserRecordHeader->AsnVersion;
    }

    DoComplete(ktl::status::success);
}
