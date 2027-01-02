/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    InternalRvdLogger.cpp

    Description:
      Internal misc implementations for the RvdLogger.

    History:
      PengLi, Richhas    12-Mar-2011         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;

//*** LogStreamDescriptor implementation
LogStreamDescriptor::LogStreamDescriptor(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ RvdLogStreamInformation& StreamInfo)
    :   State(OpenState::Closed),
        SerialNumber(0),
        TruncationPoint(RvdLogAsn::Null()),
        MaxAsnWritten(RvdLogAsn::Null()),
        HighestLsn(RvdLogLsn::Null()),
        LastCheckPointLsn(RvdLogLsn::Null()),
        Info(StreamInfo),
        LsnIndex(Allocator),
        AsnIndex(Allocator),
        StreamTruncateWriteOpsRequested(0)
{
    SetConstructorStatus(AsnIndex.Status());
}

ktl::StatusCode
LogStreamDescriptor::BuildStreamCheckPointRecordTables(
    /* [in] */ KAllocator& Allocator,
    /* [in] */ KIoBuffer& RecordBuffer,
    /* [in] */ RvdLogConfig& Config,
    /* [out] */ std::uint32_t& SizeWrittenInRecordBuffer)
//
//  Builds the RvdLogUserStreamCheckPointRecordHeader.AsnLsnMappingArray and LsnEntryArray
//  arrays in the passed KIoBuffer; also sets NumberOfAsnMappingEntries and NumberOfLsnEntries 
//  on successful exit. RecordBuffer is extended via Allocator as needed.
//
{
    std::uint32_t       numberOfSegments = 0;
    std::uint32_t       numberOfAsnEntries = 0;
    std::uint32_t       numberOfLsnEntries = 0;
    std::uint32_t       offsetIntoBuffer = 0;
    std::uint32_t       segmentSize = 0;
    std::uint32_t       maxAsnEntriesPerSegment = 0;
    std::uint32_t       maxSpaceAvailableInSegment = 0;
    bool doingMultiSegment = false;
    ktl::StatusCode    status = ktl::status::success;
    bool sharedAsnAndLsnSegment = true;
    
    SizeWrittenInRecordBuffer = 0;

    do
    {
        RvdLogUserStreamCheckPointRecordHeader::ComputeSizeOnDisk(
            Config,
            AsnIndex.GetNumberOfEntries(), 
            LsnIndex.QueryNumberOfRecords(), 
            numberOfSegments);

        // If numberOfSegments > 1, then we'll use the segmented record format where each segment is 1/2 the size of 
        // the max UserStreamCheckPointRecord - this is a guess in that no locks are held. If we guess wrong, which
        // almost never happens, we'll redo the work. The only risk is that two records could be generated in the
        // worst case where one is all that's needed.
        doingMultiSegment = (numberOfSegments > 1);
        segmentSize = (doingMultiSegment) 
                                ? RvdLogUserStreamCheckPointRecordHeader::GetMaxMultiPartRecordSize(Config) 
                                : RvdLogUserStreamCheckPointRecordHeader::GetMaxSinglePartRecordSize(Config);
        maxSpaceAvailableInSegment = segmentSize - sizeof(RvdLogUserStreamCheckPointRecordHeader);
        maxAsnEntriesPerSegment = maxSpaceAvailableInSegment / sizeof(AsnLsnMappingEntry);
        offsetIntoBuffer = sizeof(RvdLogUserStreamCheckPointRecordHeader);

        // Generate ASN table into record array
        status = AsnIndex.GetAllEntriesIntoIoBuffer(
            Allocator, 
            segmentSize,
            offsetIntoBuffer,       // Segment preamble size: header
            RecordBuffer,
            offsetIntoBuffer, 
            numberOfAsnEntries,
            numberOfSegments);
    
        if (!ktl::status::succeeded(status))
        {
            return status;
        }
        ktl::DebugAssert([&] { return numberOfSegments > 0; });

        // At this point: offsetIntoBuffer logically points to the next location in RecordBuffer that could have LsnIndex
        //                state stored. It is possible in a corner case that this could be the exact start of another
        //                segment in a multi-segment case. In this case we need to take note of this fact when computing
        //                the total number of segments below.

        if (doingMultiSegment && 
            ((offsetIntoBuffer % RvdLogUserStreamCheckPointRecordHeader::GetMaxMultiPartRecordSize(Config)) == 0))
        {
            // Advance the "cursor" into the buffer to the start of next segment
            offsetIntoBuffer += sizeof(RvdLogUserStreamCheckPointRecordHeader);
            sharedAsnAndLsnSegment = false;
        }

        // Snap the LSN entries
        std::uint32_t       numberOf1stSegEntries = 0;
        std::uint32_t       totalLsnIndexSegments = 0;

        status = LsnIndex.GetAllRecordLsnsIntoIoBuffer(
            segmentSize, 
            sizeof(RvdLogUserStreamCheckPointRecordHeader),
            RecordBuffer, 
            offsetIntoBuffer, 
            numberOfLsnEntries, 
            numberOf1stSegEntries, 
            totalLsnIndexSegments);

        if (!ktl::status::succeeded(status))
        {
            return status;
        }

        // Add in the number of additional segments beyond numberOfSegments needed for the AsnLsnMappingEntrys
        numberOfSegments += (numberOf1stSegEntries > 0) ? (totalLsnIndexSegments - 1) : totalLsnIndexSegments;
        if (! sharedAsnAndLsnSegment)
        {
            //
            // In the case where the ASN indexes completely fill a segment we need to add back that segment in
            // the total segment count
            //
            numberOfSegments++;
        }

    }                       /* Retry if single part buffer size exceeded */
    while (!doingMultiSegment && 
          (offsetIntoBuffer >= RvdLogUserStreamCheckPointRecordHeader::GetMaxSinglePartRecordSize(Config)));

    SizeWrittenInRecordBuffer = offsetIntoBuffer;       // Return size of overall space used in RecordBuffer
    
    //* Next all RvdLogUserStreamCheckPointRecordHeader(s) in RecordBuffer must have their NumberOfAsnMappingEntries, 
    //  NumberOfLsnEntries, NumberOfSegments, and SegmentNumber fields set.
    KIoBufferStream         stream(RecordBuffer, 0);

    for (std::uint32_t segment = 0; segment < numberOfSegments; segment++)
    {
        ktl::DebugAssert([&] { return stream.GetBufferPointerRange() >= sizeof(RvdLogUserStreamCheckPointRecordHeader); });
        RvdLogUserStreamCheckPointRecordHeader* const hdr = (RvdLogUserStreamCheckPointRecordHeader*)stream.GetBufferPointer();

        hdr->SegmentNumber = segment;
        hdr->NumberOfSegments = numberOfSegments;

        if (numberOfAsnEntries >= maxAsnEntriesPerSegment)
        {
            // AsnLsnMappingEntrys-only segment
            hdr->NumberOfAsnMappingEntries = maxAsnEntriesPerSegment;
            hdr->NumberOfLsnEntries = 0;
            numberOfAsnEntries -= maxAsnEntriesPerSegment;
        }
        else
        {
            // partial/empty AsnLsnMappingEntrys segment
            hdr->NumberOfAsnMappingEntries = numberOfAsnEntries;
            numberOfAsnEntries = 0;

            std::uint32_t const maxLsnEntriesInSegment =    (maxSpaceAvailableInSegment -
                                                        (hdr->NumberOfAsnMappingEntries * sizeof(AsnLsnMappingEntry))) / 
                                                    sizeof(RvdLogLsnEntry);

            if (numberOfLsnEntries >= maxLsnEntriesInSegment)
            {
                hdr->NumberOfLsnEntries = maxLsnEntriesInSegment;
                numberOfLsnEntries -= maxLsnEntriesInSegment;
            }
            else
            {
                hdr->NumberOfLsnEntries = numberOfLsnEntries;
                numberOfLsnEntries = 0;
            }
        }

        if ((numberOfLsnEntries + numberOfLsnEntries) > 0)
        {
            // There's another segment - skip to its beginning
            ktl::Invariant(stream.Skip(segmentSize), "stream.Skip(segmentSize)");
        }
    }

    return ktl::status::success;
}

bool
LogStreamDescriptor::Truncate(/* [in] */ RvdLogAsn UpToAsn)
{
    TruncationPoint.SetIfLarger(UpToAsn);
    RvdLogLsn minStreamLsnTruncationPoint = AsnIndex.Truncate(TruncationPoint.Get(), Info.NextLsn.Get());
    return LsnTruncationPointForStream.SetIfLarger(minStreamLsnTruncationPoint);
}

void
LogStreamDescriptor::GetAsnRange(/* [out] */ RvdLogAsn& LowestAsn, /* [out] */ RvdLogAsn& HighestAsn)
{
    AsnIndex.GetAsnRange(LowestAsn, HighestAsn, MaxAsnWritten);
}

// Common global utilities
void
RvdLogUtility::GuidToAcsii(/* [in] */ const opensf::guid& Guid, /* [out][byte_count(38)] */ char* ResultArray)
{
    auto text = opensf::guid_text::format<opensf::guid_text::layout::braced>(Guid);
    std::span<char, AsciiGuidLength> output(ResultArray, AsciiGuidLength);
    std::ranges::transform(text, output.begin(), [](char c) { return c >= 'a' && c <= 'f' ? c - 32 : c; });
}

RvdLogUtility::AsciiGuid::AsciiGuid()
{
    Init();
}

RvdLogUtility::AsciiGuid::AsciiGuid(/* [in] */ const opensf::guid& Guid)
{
    Init();
    Set(Guid);
}

const char*
RvdLogUtility::AsciiGuid::Get()
{
    return _Value;
}

void
RvdLogUtility::AsciiGuid::Set(/* [in] */ const opensf::guid& Guid)
{
    GuidToAcsii(Guid, &_Value[0]);
}

void
RvdLogUtility::AsciiGuid::Init()
{
    KMemCpySafe(&_Value[0], sizeof(_Value), "{12345678-1234-1234-1234-123456789012}", sizeof(_Value));
}


RvdLogUtility::AsciiTwinGuid::AsciiTwinGuid()
{
    Init();
}

RvdLogUtility::AsciiTwinGuid::AsciiTwinGuid(/* [in] */ const opensf::guid& Guid0, /* [in] */ const opensf::guid& Guid1)
{
    Init();
    Set(Guid0, Guid1);
}

const char*
RvdLogUtility::AsciiTwinGuid::Get()
{
    return _Value;
}

void
RvdLogUtility::AsciiTwinGuid::Set(/* [in] */ const opensf::guid& Guid0, /* [in] */ const opensf::guid& Guid1)
{
    GuidToAcsii(Guid0, &_Value[0]);
    GuidToAcsii(Guid1, &_Value[RvdLogUtility::AsciiGuidLength + 1]);
}

void
RvdLogUtility::AsciiTwinGuid::Init()
{
    KMemCpySafe(
        &_Value[0], 
        sizeof(_Value), 
        "{12345678-1234-1234-1234-123456789012}:{12345678-1234-1234-1234-123456789012}", 
        sizeof(_Value));
}


void AsyncParseLogFilename::StartParseFilename(
    /* [in] */ std::wstring_view Filename,
    /* [out] */ KGuid& DiskId,
    /* [out] */ RvdLogId& LogId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _Filename = Filename;
    _DiskId = &DiskId;
    _LogId = &LogId;

    Start(ParentAsyncContext, CallbackPtr);
    // continued at OnStart
}

void AsyncParseLogFilename::OnStart()
{
    // continued from StartParseFilename

    auto status = RvdDiskLogConstants::ValidatePath(_Filename);
    if (!ktl::status::succeeded(status)) { Complete(status); return; }
    *_DiskId = RvdDiskLogConstants::HardCodedVolumeGuid();
    OnStartContinue();
    // Continued @ OnStartContinue
}

// Continued from OnStartOpenByPath
void
AsyncParseLogFilename::OnStartContinue()
{
    ktl::StatusCode status;
    //
    // Open the log file to validate the header and also to extract the log id
    //
    status = KIoBuffer::CreateSimple(
                        RvdDiskLogConstants::MasterBlockSize, 
                        _LogFileHeaderBuffer, 
                        (void*&)_LogFileHeader, 
                        GetThisAllocator());

    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Open the logfile so that we can read the log id for it
    //
    std::uint32_t createOptions = static_cast<std::uint32_t>(KBlockFile::CreateOptions::eShareRead) +
                          static_cast<std::uint32_t>(KBlockFile::CreateOptions::eShareWrite) +
                          static_cast<std::uint32_t>(KBlockFile::CreateOptions::eShareDelete) +
                          static_cast<std::uint32_t>(KBlockFile::CreateOptions::eReadOnly);
    
    status = KBlockFile::Create(
        _Filename,
        false,
        KBlockFile::CreateDisposition::eOpenExisting,
        static_cast<KBlockFile::CreateOptions>(createOptions),
        _LogFileHandle,
        KAsyncContextBase::CompletionCallback(this, &AsyncParseLogFilename::OnLogFileAliasOpenComplete),
        this,
        GetThisAllocator());

    if (!K_ASYNC_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    // Continued @ OnLogFileAliasOpenComplete
}

 
// Continued from StartContinue()
void
AsyncParseLogFilename::OnLogFileAliasOpenComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
{
    static_cast<void>(Parent);

    ktl::StatusCode        status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    //
    // File opened - try and read the header
    //
    status = _LogFileHandle->Transfer(
        KBlockFile::IoPriority::eForeground,
        KBlockFile::TransferType::eRead,
        0,
        *_LogFileHeaderBuffer,
        KAsyncContextBase::CompletionCallback(this, &AsyncParseLogFilename::OnLogFileHeaderReadComplete),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        _LogFileHandle->Close();
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    // Continued @ OnLogFileHeaderReadComplete
}


// Continued from OnLogFileAliasOpenComplete()
void
AsyncParseLogFilename::OnLogFileHeaderReadComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
{
    static_cast<void>(Parent);

    _LogFileHandle->Close();

    ktl::StatusCode        status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    //
    // Validate the header and extract the LogId and continued the normal open
    //
    ktl::DebugAssert([&] { return _LogFileHeaderBuffer->First()->GetBuffer() == _LogFileHeader; });
    std::uint64_t savedChksum = _LogFileHeader->ThisBlockChecksum;
    _LogFileHeader->ThisBlockChecksum = 0;
    if (KChecksum::Crc64(_LogFileHeader, RvdDiskLogConstants::MasterBlockSize, 0) != savedChksum)
    {
        //
        // CONSIDER: Should we try to read the trailer to see if its checksum is ok ?
        //
        KDbgErrorWData(0, "Incorrect header checksum for log container file", K_STATUS_LOG_STRUCTURE_FAULT, 0, 0, 0, 0);
        Complete(K_STATUS_LOG_STRUCTURE_FAULT);
        return;
    }
    
    //
    // We have what appears to be a good log file - get the LogId and complete
    //
    *_LogId = _LogFileHeader->LogId;
    Complete(ktl::status::success);
}

void
AsyncParseLogFilename::OnCompleted()
{
    _LogFileHandle = nullptr;
    _LogFileHeaderBuffer = nullptr;
}

ktl::StatusCode
AsyncParseLogFilename::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ AsyncParseLogFilename::SPtr& Result
    )
{
    ktl::StatusCode status;
    AsyncParseLogFilename::SPtr result;

    result = new (AllocationTag, Allocator) AsyncParseLogFilename();
    if (result == nullptr)
    {
        status = ktl::status::insufficient_resources;
        KTraceOutOfMemory(0, status, 0, 0, 0);
        return(status);
    }

    status = result->Status();
    if (! ktl::status::succeeded(status))
    {
        KDbgErrorWStatus(0, "AsyncParseLogFilename failed constructor", status);
        return(status);
    }

    Result = std::move(result);
    return(ktl::status::success);
}

AsyncParseLogFilename::AsyncParseLogFilename() = default;

AsyncParseLogFilename::~AsyncParseLogFilename()
{
}
