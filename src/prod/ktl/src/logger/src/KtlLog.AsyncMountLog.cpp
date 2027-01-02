/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.AsyncMountLog.cpp

    Description:
      RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;
import opensf.ktl.physical_log.recovery;

//** Concrete RvdLog file recovery state class
class RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::Recovery : public RvdLogRecovery
{
    friend void ::_delete<Recovery>(Recovery*);
    ~Recovery() override;

public:
    using SPtr = KSharedPtr<Recovery>;
    using CSPtr = KSharedPtr<Recovery const>;

    Recovery(RvdLogManagerImp::RvdOnDiskLog::SPtr Parent)
        :   _Parent(Parent)
    {
    }

private:
    // Derivation interface overrides - all forward to _Parent
    ktl::StatusCode
    ValidateUserRecord(
        RvdLogAsn UserRecordAsn,
        std::uint64_t UserRecordAsnVersion,
        void* UserMetadata,
        std::uint32_t UserMetadataSize,
        RvdLogStreamType& LogStreamType,
        KIoBuffer::SPtr& UserIoBuffer) override
    {
        static_cast<void>(UserRecordAsn);
        static_cast<void>(UserRecordAsnVersion);
        
        if (!_LastVerificationCallback)
        {
            // Resolve a VerificationCallback for the passed RvdLogStreamType - caching the results
            _LastVerificationCallback = _Parent->_LogManager->QueryVerificationCallback(LogStreamType);
            _LastLogStreamType = LogStreamType;
        }

        if (_LastVerificationCallback && (_LastLogStreamType == LogStreamType))
        {
            return _LastVerificationCallback((std::byte*)UserMetadata, UserMetadataSize, UserIoBuffer);
        }

        KDbgErrorWStatus(GetActivityId(), "Registered RvdLogManager::VerificationCallback Missing: ", ktl::status::not_found);
        return ktl::status::not_found;
    }

    //** Recovery/Validate failure notification interface
    void
    MemoryAllocationFailed(std::uint32_t LineNumber) override
    {
        KTraceOutOfMemory(GetActivityId(), ktl::status::insufficient_resources, this, LineNumber, 0);
    }

    void
    AllocateTransferContextFailed(ktl::StatusCode Status, KBlockDevice::SPtr& BlockDevice, std::uint32_t LineNumber) override
    {
        static_cast<void>(BlockDevice);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, 0, 0, 0);
    }

    void
    PhysicalStartReadFailed(
        ktl::StatusCode Status,
        KBlockDevice::SPtr& BlockDevice, 
        std::uint64_t FileOffset,
        std::uint32_t ReadSize,
        std::uint32_t LineNumber) override
    {
        static_cast<void>(BlockDevice);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, FileOffset, ReadSize, 0);
    }

    void
    PhysicalReadFailed(
        ktl::StatusCode Status,
        KBlockDevice::SPtr& BlockDevice, 
        std::uint64_t FileOffset,
        std::uint32_t ReadSize,
        std::uint32_t LineNumber) override
    {
        static_cast<void>(BlockDevice);
        
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, FileOffset, ReadSize, 0);
    }

    void
    LogRecordReaderCreationFailed(ktl::StatusCode Status, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, 0, 0, 0);
    }

    void
    RecordReaderFailed(ktl::StatusCode Status, RvdLogLsn ReadAt, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, ReadAt.Get(), 0, 0);
    }

    void
    RecordReaderFailed(ktl::StatusCode Status, std::uint64_t ReadAtOffset, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, ReadAtOffset, 0, 0);
    }

    void
    UserRecordHeaderFault(RvdLogUserStreamRecordHeader& UserStreamRecordHeader, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(
            GetActivityId(), 
            logId.Get(), 
            K_STATUS_LOG_STRUCTURE_FAULT, 
            LineNumber, 
            UserStreamRecordHeader.Lsn.Get(), 0, 0);
    }

    void
    AllocatedFileTooSmall(std::uint64_t FileSize, std::uint64_t MinFileSizeAllowed) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, 0, FileSize, MinFileSizeAllowed, 0);
    }

    void
    AllocatedFileLengthWrong(std::uint64_t FileSize, std::uint64_t ChunkSize) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, 0, FileSize, ChunkSize, 0);
    }

    void
    FirstMasterBlockValidationFailed(ktl::StatusCode Status, KBlockDevice::SPtr& BlockDevice, RvdLogMasterBlock& MasterBlk) override
    {
        static_cast<void>(MasterBlk);
        static_cast<void>(BlockDevice);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWStatus(GetActivityId(), logId.Get(), Status);
    }

    void
    SecondMasterBlockValidationFailed(ktl::StatusCode Status, KBlockDevice::SPtr& BlockDevice, RvdLogMasterBlock& MasterBlk) override
    {
        static_cast<void>(MasterBlk);
        static_cast<void>(BlockDevice);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWStatus(GetActivityId(), logId.Get(), Status);
    }

    void
    SplitReadFailed(ktl::StatusCode Status) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWStatus(GetActivityId(), logId.Get(), Status);
    }

    void
    KIoBufferElementCreationFailed(ktl::StatusCode Status, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, 0, 0, 0);
    }

    void
    MultipartReadFailed(ktl::StatusCode Status, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), Status, LineNumber, 0, 0, 0);
    }

    void
    LsnOrderingFailed(
        std::uint64_t RecordFileOffset,
        RvdLogLsn RecordLsn, 
        RvdLogLsn RecordNextLsn, 
        RvdLogLsn ExpectedNextLsn, 
        std::uint32_t LineNumber) override
    {
        static_cast<void>(RecordLsn);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(
            GetActivityId(), 
            logId.Get(), 
            K_STATUS_LOG_STRUCTURE_FAULT, 
            LineNumber, 
            RecordFileOffset, 
            RecordNextLsn.Get(), 
            ExpectedNextLsn.Get());
    }

    void
    HighestCompletedLsnNotCoherentWithHighestLsn(RvdLogLsn HighestCompletedLsn, RvdLogLsn HighestLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(
            GetActivityId(), 
            logId.Get(), 
            K_STATUS_LOG_STRUCTURE_FAULT, 
            0, 
            HighestCompletedLsn.Get(), 
            HighestLsn.Get(), 
            0);
    }

    void
    PhysicalCheckpointRecordIoBufferSizeNotZero(RvdLogLsn ReadAt, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, LineNumber, ReadAt.Get(), 0, 0);
    }

    void
    ValidateUserRecordFailed(RvdLogRecordHeader& RecordHeader, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, LineNumber, RecordHeader.Lsn.Get(), 0, 0);
    }

    void
    HighestCheckpointLsnNotFound() override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWStatus(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT);
    }

    void
    PhysicalCheckpointRecordFault(RvdLogPhysicalCheckpointRecord& Record, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, LineNumber, Record.Lsn.Get(), 0, 0);
    }

    void
    InconsistentStreamInfoFound(RvdLogStreamInformation& CurrentInfo, RvdLogPhysicalCheckpointRecord& CpRecord) override
    {
        RvdLogUtility::AsciiTwinGuid    logAndStreamId(_LogId.Get(), CurrentInfo.LogStreamId.Get());
        KDbgErrorWData(GetActivityId(), logAndStreamId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, 0, CpRecord.Lsn.Get(), 0, 0);
    }

    void
    CheckpointStreamInfoMissingFromCheckpointRecord(RvdLogPhysicalCheckpointRecord& CpRecord) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, 0, CpRecord.Lsn.Get(), 0, 0);
    }

    void
    LowestLogLsnNotEstablishedInCheckpointRecord(RvdLogPhysicalCheckpointRecord& CpRecord) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, 0, CpRecord.Lsn.Get(), 0, 0);
    }

    void
    StreamMissingInValidRecord(RvdLogRecordHeader& RecordHeader) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, 0, RecordHeader.Lsn.Get(), 0, 0);
    }

    void
    InvalidStreamTypeInValidRecord(RvdLogRecordHeader& RecordHeader) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgErrorWData(GetActivityId(), logId.Get(), K_STATUS_LOG_STRUCTURE_FAULT, 0, RecordHeader.Lsn.Get(), 0, 0);
    }

    void
    InvalidStreamLimitsInValidRecord(RvdLogRecordHeader& RecordHeader, RvdLogStreamInformation& StreamInfo) override
    {
        static_cast<void>(RecordHeader);

        RvdLogUtility::AsciiTwinGuid    logAndStreamId(_LogId.Get(), StreamInfo.LogStreamId.Get());
        KDbgErrorWData(
            GetActivityId(), 
            logAndStreamId.Get(), 
            K_STATUS_LOG_STRUCTURE_FAULT, 
            0, StreamInfo.HighestLsn.Get(), 
            StreamInfo.LowestLsn.Get(), 
            StreamInfo.NextLsn.Get());
    }


    //** Recovery/Validate progress notification interface
    void
    ReportFileSizeLayout(
        KBlockDevice& BlockDevice,
        std::uint64_t FileSize,
        std::uint32_t ChunkSize,
        std::uint64_t MaxFreeSpace,
        std::uint64_t MaxCheckPointLogRecordSize) override
    {
        static_cast<void>(BlockDevice);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportFileSizeLayout: %s: FileSize: %I64u; "
            "ChunkSize: %u; MaxFreeSpace: %I64u; MaxCheckPointLogRecordSize: %I64u",
            logId.Get(),
            FileSize,
            ChunkSize,
            MaxFreeSpace,
            MaxCheckPointLogRecordSize);
    }

    void
    ReportFirstMasterBlockCorrect(RvdLogMasterBlock& MasterBlk) override
    {
        static_cast<void>(MasterBlk);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf("AsyncMountLog::ReportFirstMasterBlockCorrect: %s", logId.Get());
    }

    void
    ReportSecondMasterBlockCorrect(RvdLogMasterBlock& MasterBlk) override
    {
        static_cast<void>(MasterBlk);

        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf("AsyncMountLog::ReportSecondMasterBlockCorrect: %s", logId.Get());
    }

    void
    ReportSearchLowChunck(
        bool IsContinuedSplitRead,
        std::uint64_t LowSearchChunkNumber,
        std::uint32_t CurrentChunkOffset,
        std::uint32_t ChunkSizeRead,
        bool FoundValidRecord,
        bool FoundHole) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportSearchLowChunck: %s: IsContinued: %u; "
            "CurrChunk{Number: %I64u; Offset: %u; SizeRead: %u}; FoundValidRecord: %u; FoundHole: %u",
            logId.Get(),
            IsContinuedSplitRead,
            LowSearchChunkNumber,
            CurrentChunkOffset,
            ChunkSizeRead,
            FoundValidRecord,
            FoundHole);
    }

    void
    ReportEmptyLogFound(std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportEmptyLogFound: %s: Line: %u",
            logId.Get(),
            LineNumber);
    }

    void
    ReportHighestLsnRecordHeaderChunkFound(
        std::uint64_t Chunk,
        std::uint64_t FileOffset,
        RvdLogLsn HighestLsn,
        std::uint64_t HighLsnRecordSize,
        std::int64_t SizeOfSpacePreceedingHighLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportHighestLsnRecordHeaderChunkFound: %s: AtChunk: %I64u; FileOffset: %I64u; "
            "HighestLsn: %I64u; HighestLsnSize: %I64u; SizeOfSpacePreceedingHighLsn: %I64u",
            logId.Get(),
            Chunk,
            FileOffset,
            HighestLsn.Get(),
            HighLsnRecordSize,
            SizeOfSpacePreceedingHighLsn);
    }

    void
    ReportSearchingForFinalHighLsn(std::uint64_t FileOffset, std::uint32_t RegionSize, bool IsWrappedSpace) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportSearchingForFinalHighLsn: %s: FileOffset: %I64u; RegionSize: %u; IsWrappedSpace: %u",
            logId.Get(),
            FileOffset,
            RegionSize,
            IsWrappedSpace);
    }

    void
    ReportHoleFoundSearchingForFinalHighLsn(std::uint64_t CurrentFileOffset, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportHoleFoundSearchingForFinalHighLsn: %s: Line: %u: FileOffset: %I64u",
            logId.Get(),
            LineNumber,
            CurrentFileOffset);
    }

    void
    ReportLogHeadRegion(
        RvdLogLsn NextLsnToWrite,
        RvdLogLsn HighestLsn,
        RvdLogLsn HighestCompletedLsn,
        RvdLogLsn HighestCheckpointLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportLogHeadRegion: %s: NextLsnToWrite: %I64u; HighestLsn: %I64u; "
            "HighestCompletedLsn: %I64u; HighestCheckpointLsn: %I64u",
            logId.Get(),
            NextLsnToWrite.Get(),
            HighestLsn.Get(),
            HighestCompletedLsn.Get(),
            HighestCheckpointLsn.Get());
    }

    void
    ReportLowestHeadLsnCrcError(RvdLogLsn LowestHeadLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportLowestHeadLsnCrcError: %s: LowestHeadLsn: %I64u",
            logId.Get(),
            LowestHeadLsn.Get());
    }

    void
    ReportPhysicalCheckpointRecordFound(RvdLogLsn ReadAt, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportPhysicalCheckpointRecordFound: %s Line: %u: ReadAtLsn: %I64u",
            logId.Get(),
            LineNumber,
            ReadAt.Get());
    }

    void
    ReportHighestLsnsEstablished(RvdLogLsn NextLsnToWrite, RvdLogLsn HighestCompletedLsn, RvdLogLsn HighestCheckpointLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportHighestLsnsEstablished: %s: NextLsnToWrite: %I64u; "
            "HighestCompletedLsn: %I64u; HighestCheckpointLsn: %I64u",
            logId.Get(),
            NextLsnToWrite.Get(),
            HighestCompletedLsn.Get(),
            HighestCheckpointLsn.Get());
    }

    void
    ReportHighestPhysicalCheckpoint(RvdLogPhysicalCheckpointRecord& Record) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportHighestPhysicalCheckpoint: %s: AtLsn: %I64u; NumberOfStreams: %u",
            logId.Get(),
            Record.Lsn.Get(),
            Record.NumberOfLogStreams);
    }

    void
    ReportRecoveredStreamInfoInCheckpointRecord(std::uint32_t StreamIx, RvdLogStreamInformation& CurrentInfo) override
    {
        static_cast<void>(StreamIx);
        
        RvdLogUtility::AsciiGuid    streamId(CurrentInfo.LogStreamId.Get());
        RvdLogUtility::AsciiGuid    streamType(CurrentInfo.LogStreamType.Get());
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());

        KDbgPrintf(
            "AsyncMountLog::ReportRecoveredStreamInfoInCheckpointRecord: %s\n"
            "\tStreamId: %s; \n"
            "\tStreamType: %s; LowestLsn: %I64u; HighestLsn: %I64u; NextLsn: %I64u",
            logId.Get(),
            streamId.Get(),
            streamType.Get(),
            CurrentInfo.LowestLsn.Get(),
            CurrentInfo.HighestLsn.Get(),
            CurrentInfo.NextLsn.Get());
    }

    void
    ReportPhysicalCheckpointStreamLimits(RvdLogLsn LowestLsn, RvdLogLsn HighestLsn, RvdLogLsn NextLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportPhysicalCheckpointStreamLimits: %s: LowestLsn: %I64u; HighestLsn: %I64u; NextLsn: %I64u",
            logId.Get(),
            LowestLsn.Get(),
            HighestLsn.Get(),
            NextLsn.Get());
    }

    void
    ReportLowestLogLsnFound(RvdLogLsn LowestLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());
        KDbgPrintf(
            "AsyncMountLog::ReportLowestLogLsnFound: %s: LowestLsn: %I64u",
            logId.Get(),
            LowestLsn.Get());
    }

    void
    ReportAllStreamLimitsRecovered(std::uint32_t NumberOfStreams, RvdLogStreamInformation& StreamInfoArray) override
    {
        RvdLogStreamInformation* StreamInfos = &StreamInfoArray;
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());

        KDbgPrintf(
            "AsyncMountLog::ReportAllStreamLimitsRecovered: %s: NumberOfStreams: %u", 
            logId.Get(),
            NumberOfStreams);

        for(std::uint32_t ix = 0; ix < NumberOfStreams; ix++)
        {
            RvdLogStreamInformation& streamInfo = StreamInfos[ix];
            RvdLogUtility::AsciiGuid    streamId(streamInfo.LogStreamId.Get());
            
            KDbgPrintf(
                "\t%s: StreamId: %s; LowestLsn: %I64u; HighestLsn: %I64u; NextLsn: %I64u",
                logId.Get(),
                streamId.Get(),
                streamInfo.LowestLsn.Get(),
                streamInfo.HighestLsn.Get(),
                streamInfo.NextLsn.Get());
        }
    }

    void
    ReportPhysicalLogRecovered(
        std::uint64_t Freespace,
        RvdLogLsn LowestLsn,
        RvdLogLsn NextLsnToWrite,
        RvdLogLsn HighestCompletedLsn,
        RvdLogLsn HighestCheckpointLsn) override
    {
        RvdLogUtility::AsciiGuid    logId(_LogId.Get());

        KDbgPrintf(
            "AsyncMountLog::ReportPhysicalLogRecovered: %s:\n"
            "\tFreespace: %I64u; LowestLsn: %I64u; NextLsnToWrite: %I64u; HighestCompletedLsn: %I64u; HighestCheckpointLsn: %I64u;",
            logId.Get(),
            Freespace,
            LowestLsn.Get(),
            NextLsnToWrite.Get(),
            HighestCompletedLsn.Get(),
            HighestCheckpointLsn.Get());
    }

private:
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _Parent;
    RvdLogManager::VerificationCallback     _LastVerificationCallback;
    RvdLogStreamType                        _LastLogStreamType;
};

RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::Recovery::~Recovery()
{
}


//** Mount Implementation
ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::CreateAsyncMountLog(/* [out] */ AsyncMountLog::SPtr& Context)
{
    Context = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncMountLog(this);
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

RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::AsyncMountLog(/* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr Owner)
    :   _Owner(std::move(Owner))
{
}

RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::~AsyncMountLog()
{
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::StartMount(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::DoComplete(/* [in] */ ktl::StatusCode Status)
{
    if (!_Owner->_IsOpen)
    {
        // Only perserve an underlying open _BlockDevice if we achieved "mounted"
        _Owner->_BlockDevice.Reset();
    }

    ReleaseLock(_Owner->_CreateOpenDeleteGate);
    _IoBuffer = nullptr;
    Complete(Status);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::OnStart()
//
// Continued from StartMount()
{
    AcquireLock(
        _Owner->_CreateOpenDeleteGate, 
        LockAcquiredCallback(this, &AsyncMountLog::GateAcquireComplete));
    // Continued @GateAcquireComplete
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::GateAcquireComplete(
    /* [in] */ std::uint8_t IsAcquired,
    /* [in] */ KAsyncLock& LockAttempted)
//
// Continues from OnStart()
{
    static_cast<void>(LockAttempted);

    ktl::StatusCode status;

    if (!IsAcquired)
    {
        // Reacquire attempt
        // BUG, richhas, xxxxx, add trace output
        AcquireLock(
            _Owner->_CreateOpenDeleteGate, 
            LockAcquiredCallback(this, &AsyncMountLog::GateAcquireComplete));

        return;
    }

    // NOTE: From this point on DoComplete() MUST be used to finish the op
    if (_Owner->_IsOpen)
    {
        // Underlying RvdLogOnDisk has been opened already - just succeed
        DoComplete(ktl::status::success);
        return;
    }

    //
    // First open as a non-sparse file and check the masterblock to see if it is sparse and if so
    // then reopen it.
    //
    ktl::DebugAssert([&] { return _Owner->_Streams.IsEmpty(); });
    ktl::DebugAssert([&] { return !_Owner->_IsOpen; });

    status = KBlockDevice::CreateDiskBlockDevice(
        _Owner->_DiskId,
        0,
        true,
        false,                              // ~CreateNew
        _Owner->_FullyQualifiedLogName,
        _Owner->_BlockDevice,
        CompletionCallback(this, &RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::LogFileCheckCreationFlags),
        this,
        GetThisAllocator(),
        KTL_TAG_LOGGER,
        false,
        KBlockFile::CreateOptions::eShareRead);

    if (!K_ASYNC_SUCCESS(status))
    {
        DoComplete(status);
        return;
    }
    // Continued @LogFileCheckCreationFlags
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::LogFileCheckCreationFlags(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
{
    static_cast<void>(Parent);

    ktl::DebugAssert([&] { return !_Owner->_IsOpen; });
    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        // CreateDiskBlockDevice() failed
        DoComplete(status);
        return;
    }

    //
    // Read the master block to extract the creation flags
    //
    status = _Owner->_BlockDevice->Read(
        0,
        RvdDiskLogConstants::MasterBlockSize,
        _IoBuffer,
        KAsyncContextBase::CompletionCallback(this, &RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::LogFileReadMasterBlock),
        nullptr,
        nullptr);

    if (!K_ASYNC_SUCCESS(status))
    {
        KDbgCheckpointWData(0, "Failed Masterblock read", status, (std::uint64_t)this, 0, RvdDiskLogConstants::MasterBlockSize, 0);
        DoComplete(status);
        return;
    }

    // Continued @ LogFileReadMasterBlock
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::LogFileReadMasterBlock(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
{
    static_cast<void>(Parent);

    ktl::DebugAssert([&] { return !_Owner->_IsOpen; });
    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        // CreateDiskBlockDevice() failed
        DoComplete(status);
        return;
    }

    // CONSIDER: Validating this master block and reading second if first is bad
    RvdLogMasterBlock* masterBlk = (RvdLogMasterBlock*)_IoBuffer->First()->GetBuffer();

    _Owner->_CreationFlags = 0;
    if ((masterBlk->MajorVersion > 1) ||
        (masterBlk->MajorVersion == 1) && (masterBlk->MinorVersion >= 1))
    {
        //
        // Remember creation flags if they are present
        //
        _Owner->_CreationFlags = masterBlk->CreationFlags;
    }
    
    bool useSparseFile = ((_Owner->_CreationFlags & RvdLogManager::AsyncCreateLog::FlagSparseFile) == RvdLogManager::AsyncCreateLog::FlagSparseFile) ? true : false;
    if (useSparseFile)
    {
        std::uint32_t createOptions = static_cast<std::uint32_t>(KBlockFile::eNoIntermediateBuffering) |
                              static_cast<std::uint32_t>(KBlockFile::CreateOptions::eShareRead);
        
        //
        // File is sparse, reopen this as sparse
        //
        _Owner->_BlockDevice = nullptr;
        status = KBlockDevice::CreateDiskBlockDevice(
            _Owner->_DiskId,
            0,
            true,
            false,                              // ~CreateNew
            _Owner->_FullyQualifiedLogName,
            _Owner->_BlockDevice,
            CompletionCallback(this, &AsyncMountLog::LogFileOpenComplete),
            this,
            GetThisAllocator(),
            KTL_TAG_LOGGER,
            true,
            static_cast<KBlockFile::CreateOptions>(createOptions));

        if (!K_ASYNC_SUCCESS(status))
        {
            DoComplete(status);
            return;
        }
        // Continued @LogFileOpenComplete
    }
    else 
    {
        //
        // File is not sparse, continue on to LogFileOpenComplete
        LogFileOpenComplete(Parent, CompletingSubOp);
    }
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::LogFileOpenComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
// Continues from GateAcquiredComplete()
{
    static_cast<void>(Parent);
    
    ktl::DebugAssert([&] { return !_Owner->_IsOpen; });
    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        // CreateDiskBlockDevice() failed
        DoComplete(status);
        return;
    }

    ktl::DebugAssert([&] { return _Owner->_BlockDevice != nullptr; });

    _RecoveryState = new (KTL_TAG_LOGGER, GetThisAllocator()) Recovery(_Owner);
    if (_RecoveryState == nullptr)
    {
        DoComplete(ktl::status::insufficient_resources);
        return;
    }

    status = _RecoveryState->Status();
    if (!ktl::status::succeeded(status))
    {
        _RecoveryState.Reset();
        DoComplete(status);
        return;
    }

    // Start the log file level recovery process
    _RecoveryState->StartRecovery(
        _Owner->_BlockDevice, 
        _Owner->_LogId, 
        _Owner->_CreationFlags,
        this, 
        CompletionCallback(this, &AsyncMountLog::RecoveryComplete));
    // Continued @LogFileOpenComplete
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::RecoveryComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
// Continues from LogFileOpenComplete()
{
    static_cast<void>(Parent);
    
    if (!ktl::status::succeeded(CompletingSubOp.Status()))
    {
        // Recovery failed
        DoComplete(CompletingSubOp.Status());
        return;
    }

    // Recovered the log - get the recovered state and populate _Owner (log desc)
    LogState::SPtr      recoveredFileState;
    ktl::StatusCode            status = _RecoveryState->SnapLogState(recoveredFileState);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    status = _Owner->PopulateLogState(recoveredFileState);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    // Allocate the async op instance used to write physical log record into _CheckPointStream
    status = RvdLogStreamImp::AsyncWriteStream::CreateCheckpointStreamAsyncWriteContext(
        GetThisAllocator(),
        *(_Owner.RawPtr()),
        _Owner->_PhysicalCheckPointWriteOp);

    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }
    
    _Owner->_IsOpen = true;
    DoComplete(ktl::status::success);
}
