/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    RvdLog and RvdLogStream Recovery definitions

    History:
      PengLi/richhas        4-Sep-2011         Initial version.

--*/

export module opensf.ktl.physical_log.recovery;
import std;
export import opensf.ktl.physical_log.indexes;
export import opensf.ktl.blockdevice;

//** Common base class for both Log file-level and stream-level derivation classes
//
export class RvdLogRecoveryBase : public KAsyncContextBase
{
    // BUG, richhas, xxxxxx, Add Raw surface scan structure verify.
protected:
    friend void ::_delete<RvdLogRecoveryBase>(RvdLogRecoveryBase*);
    RvdLogRecoveryBase();
    ~RvdLogRecoveryBase() override;

public:
    using SPtr = KSharedPtr<RvdLogRecoveryBase>;
    using CSPtr = KSharedPtr<RvdLogRecoveryBase const>;

protected:
    // Derivation support interface

    // Initialize common state
    //
    // Returns: STATUS_SUCCESS if ok; else error state is traced thru failure notification interface
    ktl::StatusCode
    Init();

    void
    DoComplete(/* [in] */ ktl::StatusCode Status);

    // Derivation interface
    virtual ktl::StatusCode
    ValidateUserRecord(
        RvdLogAsn UserRecordAsn,
        std::uint64_t UserRecordAsnVersion,
        void* UserMetadata,
        std::uint32_t UserMetadataSize,
        RvdLogStreamType& LogStreamType,
        KIoBuffer::SPtr& UserIoBuffer) = 0;

    // Forward define a common log record reader utility class
    class RecordReader;

    //** Recovery/Validate failure notification interface
    virtual void
    MemoryAllocationFailed(std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
    }

    virtual void
    AllocateTransferContextFailed(ktl::StatusCode Status, KBlockDevice::SPtr& BlockDevice, std::uint32_t LineNumber)
    {
        static_cast<void>(Status);
        static_cast<void>(BlockDevice);
        static_cast<void>(LineNumber);
    }

    virtual void
    PhysicalStartReadFailed(
        ktl::StatusCode Status,
        KBlockDevice::SPtr& BlockDevice,
        std::uint64_t FileOffset,
        std::uint32_t ReadSize,
        std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(ReadSize);
        static_cast<void>(FileOffset);
        static_cast<void>(BlockDevice);
        static_cast<void>(Status);
    }

    virtual void
    PhysicalReadFailed(
        ktl::StatusCode Status,
        KBlockDevice::SPtr& BlockDevice,
        std::uint64_t FileOffset,
        std::uint32_t ReadSize,
        std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(ReadSize);
        static_cast<void>(FileOffset);
        static_cast<void>(BlockDevice);
        static_cast<void>(Status);
    }

    virtual void
    LogRecordReaderCreationFailed(ktl::StatusCode Status, std::uint32_t Line)
    {
        static_cast<void>(Status);
        static_cast<void>(Line);
    }

    virtual void
    RecordReaderFailed(ktl::StatusCode Status, RvdLogLsn ReadAt, std::uint32_t LineNumber)
    {
        static_cast<void>(Status);
        static_cast<void>(ReadAt);
        static_cast<void>(LineNumber);
    }

    virtual void
    RecordReaderFailed(ktl::StatusCode Status, std::uint64_t ReadAtOffset, std::uint32_t LineNumber)
    {
        static_cast<void>(Status);
        static_cast<void>(ReadAtOffset);
        static_cast<void>(LineNumber);
    }

    virtual void
    UserRecordHeaderFault(RvdLogUserStreamRecordHeader& UserStreamRecordHeader, std::uint32_t LineNumber)
    {
        static_cast<void>(UserStreamRecordHeader);
        static_cast<void>(LineNumber);
    }

protected:
    KBlockDevice::SPtr                  _BlockDevice;
        KAsyncContextBase::SPtr         _BlockDeviceNonContiguousReadOp;
        KAsyncContextBase::SPtr         _BlockDeviceReadOp0;
        KAsyncContextBase::SPtr         _BlockDeviceReadOp1;
    RvdLogId                            _LogId;
    KIoBufferView::SPtr                 _IoBufferView;
};

//** Log file recovery class
//
// This class performs the verification and recovery on a physical log file. This process, if successful,
// results in capturing the state of the physical log contents (free space, lowest and highest LSNs...),
// including the extend of each resident stream up to the latest physical checkpoint written into the log.
// This recovered state provides enough information to re-open a log file and to support the stream-level
// recovery and verification logic provided the RvdLogStreamRecovery class.
//
// The process of recovery is started via the StartRecovery() method and once that async operation completes
// successfully, the SnapLogState() method can be used to retrieve the recovered physical log file state;
// support the stream-level of revovery, verification.
//
export class RvdLogRecovery : public RvdLogRecoveryBase
{
    // BUG, richhas, xxxxxx, Add Raw surface scan structure verify.
protected:
    friend void ::_delete<RvdLogRecovery>(RvdLogRecovery*);
    RvdLogRecovery();
    ~RvdLogRecovery() override;

public:
    using SPtr = KSharedPtr<RvdLogRecovery>;
    using CSPtr = KSharedPtr<RvdLogRecovery const>;

    static const std::uint32_t _MaxNonContiguousReadBuffers = 64;
    static const std::uint32_t _MinNonContiguousReadBufferLength = 256 * 1024;


    void
    //* Start the physical log recovery.
    //
    // Parameters:
    //      BlockDevice         -   Device I/O abstraction thru which the log file contents will be read.
    //      LogId               -   Unique ID of the log that is to be recovered.
    //
    StartRecovery(
        /* [in] */ KBlockDevice::SPtr BlockDevice,
        /* [in] */ RvdLogId& LogId,
        /* [in] */ std::uint32_t CreationFlags,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    ktl::StatusCode
    //* Return the recovered LogState from the latest StartRecovery() operation.
    //
    //  Returns:    !NT_SUCCESS     - LogState creation failure - see LogState::Create()
    //              Result          - The recovered state of the physical log file.
    //
    SnapLogState(/* [out] */ LogState::SPtr& Result);

protected:
    // Derivation interface

    //** Recovery/Validate failure notification interface
    virtual void
    AllocatedFileTooSmall(std::uint64_t FileSize, std::uint64_t MinFileSizeAllowed)
    {
        static_cast<void>(FileSize);
        static_cast<void>(MinFileSizeAllowed);
    }

    virtual void
    AllocatedFileLengthWrong(std::uint64_t FileSize, std::uint64_t ChunkSize)
    {
        static_cast<void>(FileSize);
        static_cast<void>(ChunkSize);
    }

    virtual void
    FirstMasterBlockValidationFailed(ktl::StatusCode Status, KBlockDevice::SPtr& BlockDevice, RvdLogMasterBlock& MasterBlk)
    {
        static_cast<void>(Status);
        static_cast<void>(BlockDevice);
        static_cast<void>(MasterBlk);
    }

    virtual void
    SecondMasterBlockValidationFailed(ktl::StatusCode Status, KBlockDevice::SPtr& BlockDevice, RvdLogMasterBlock& MasterBlk)
    {
        static_cast<void>(Status);
        static_cast<void>(BlockDevice);
        static_cast<void>(MasterBlk);
    }

    virtual void
    SplitReadFailed(ktl::StatusCode Status)
    {
        static_cast<void>(Status);
    }

    virtual void
    KIoBufferElementCreationFailed(ktl::StatusCode Status, std::uint32_t LineNumber)
    {
        static_cast<void>(Status);
        static_cast<void>(LineNumber);
    }

    virtual void
    MultipartReadFailed(ktl::StatusCode Status, std::uint32_t LineNumber)
    {
        static_cast<void>(Status);
        static_cast<void>(LineNumber);
    }

    virtual void
    LsnOrderingFailed(
        std::uint64_t RecordFileOffset,
        RvdLogLsn RecordLsn,
        RvdLogLsn RecordNextLsn,
        RvdLogLsn ExpectedNextLsn,
        std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(ExpectedNextLsn);
        static_cast<void>(RecordNextLsn);
        static_cast<void>(RecordLsn);
        static_cast<void>(RecordFileOffset);
    }

    virtual void
    HighestCompletedLsnNotCoherentWithHighestLsn(RvdLogLsn HighestCompletedLsn, RvdLogLsn HighestLsn)
    {
        static_cast<void>(HighestLsn);
        static_cast<void>(HighestCompletedLsn);
    }

    virtual void
    PhysicalCheckpointRecordIoBufferSizeNotZero(RvdLogLsn ReadAt, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(ReadAt);
    }

    virtual void
    ValidateUserRecordFailed(RvdLogRecordHeader& RecordHeader, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(RecordHeader);
    }

    virtual void
    HighestCheckpointLsnNotFound()
    {
    }

    virtual void
    PhysicalCheckpointRecordFault(RvdLogPhysicalCheckpointRecord& Record, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(Record);
    }

    virtual void
    InconsistentStreamInfoFound(RvdLogStreamInformation& CurrentInfo, RvdLogPhysicalCheckpointRecord& CpRecord)
    {
        static_cast<void>(CpRecord);
        static_cast<void>(CurrentInfo);
    }

    virtual void
    CheckpointStreamInfoMissingFromCheckpointRecord(RvdLogPhysicalCheckpointRecord& CpRecord)
    {
        static_cast<void>(CpRecord);
    }

    virtual void
    LowestLogLsnNotEstablishedInCheckpointRecord(RvdLogPhysicalCheckpointRecord& CpRecord)
    {
        static_cast<void>(CpRecord);
    }

    virtual void
    StreamMissingInValidRecord(RvdLogRecordHeader& RecordHeader)
    {
        static_cast<void>(RecordHeader);
    }

    virtual void
    InvalidStreamTypeInValidRecord(RvdLogRecordHeader& RecordHeader)
    {
        static_cast<void>(RecordHeader);
    }

    virtual void
    InvalidStreamLimitsInValidRecord(RvdLogRecordHeader& RecordHeader, RvdLogStreamInformation& StreamInfo)
    {
        static_cast<void>(StreamInfo);
        static_cast<void>(RecordHeader);
    }


    //** Recovery/Validate progress notification interface
    virtual void
    ReportFileSizeLayout(
        KBlockDevice& BlockDevice,
        std::uint64_t FileSize,
        std::uint32_t ChunkSize,
        std::uint64_t MaxFreeSpace,
        std::uint64_t MaxCheckPointLogRecordSize)
    {
        static_cast<void>(MaxCheckPointLogRecordSize);
        static_cast<void>(MaxFreeSpace);
        static_cast<void>(ChunkSize);
        static_cast<void>(FileSize);
        static_cast<void>(BlockDevice);
    }

    virtual void
    ReportFirstMasterBlockCorrect(RvdLogMasterBlock& MasterBlk)
    {
        static_cast<void>(MasterBlk);
    }

    virtual void
    ReportSecondMasterBlockCorrect(RvdLogMasterBlock& MasterBlk)
    {
        static_cast<void>(MasterBlk);
    }

    virtual void
    ReportSearchLowChunck(
        bool IsContinuedSplitRead,
        std::uint64_t LowSearchChunkNumber,
        std::uint32_t CurrentChunkOffset,
        std::uint32_t ChunkSizeRead,
        bool FoundValidRecord,
        bool FoundHole)
    {
        static_cast<void>(FoundHole);
        static_cast<void>(FoundValidRecord);
        static_cast<void>(ChunkSizeRead);
        static_cast<void>(CurrentChunkOffset);
        static_cast<void>(LowSearchChunkNumber);
        static_cast<void>(IsContinuedSplitRead);
    }

    virtual void
    ReportPhysicallyCorrectRecordHeader(std::uint64_t CurrentFileOffset, RvdLogRecordHeader& RecordHeader, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(RecordHeader);
        static_cast<void>(CurrentFileOffset);
    }

    virtual void
    ReportPhysicallyCorrectAndPlacedRecordHeader(
        std::uint64_t CurrentFileOffset,
        RvdLogRecordHeader& RecordHeader,
        std::uint32_t LineNumber,
        RvdLogLsn HighestCheckpointLsn)
    {
        static_cast<void>(HighestCheckpointLsn);
        static_cast<void>(LineNumber);
        static_cast<void>(RecordHeader);
        static_cast<void>(CurrentFileOffset);
    }

    virtual void
    ReportOldRecordHeader(std::uint64_t CurrentFileOffset, RvdLogRecordHeader& RecordHeader, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(RecordHeader);
        static_cast<void>(CurrentFileOffset);
    }

    virtual void
    ReportHoleFoundInChunk(std::uint64_t CurrentFileOffset, std::uint64_t LowSearchChunkNumber, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(LowSearchChunkNumber);
        static_cast<void>(CurrentFileOffset);
    }

    virtual void
    ReportEmptyLogFound(std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
    }

    virtual void
    ReportHighestLsnRecordHeaderChunkFound(
        std::uint64_t Chunk,
        std::uint64_t FileOffset,
        RvdLogLsn HighestLsn,
        std::uint64_t HighLsnRecordSize,
        std::int64_t SizeOfSpacePreceedingHighLsn)
    {
        static_cast<void>(SizeOfSpacePreceedingHighLsn);
        static_cast<void>(HighLsnRecordSize);
        static_cast<void>(HighestLsn);
        static_cast<void>(FileOffset);
        static_cast<void>(Chunk);
    }

    virtual void
    ReportSearchingForFinalHighLsn(std::uint64_t FileOffset, std::uint32_t RegionSize, bool IsWrappedSpace)
    {
        static_cast<void>(IsWrappedSpace);
        static_cast<void>(RegionSize);
        static_cast<void>(FileOffset);
    }

    virtual void
    ReportHoleFoundSearchingForFinalHighLsn(std::uint64_t CurrentFileOffset, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(CurrentFileOffset);
    }

    virtual void
    ReportLogHeadRegion(
        RvdLogLsn NextLsnToWrite,
        RvdLogLsn HighestLsn,
        RvdLogLsn HighestCompletedLsn,
        RvdLogLsn HighestCheckpointLsn)
    {
        static_cast<void>(HighestCheckpointLsn);
        static_cast<void>(HighestCompletedLsn);
        static_cast<void>(HighestLsn);
        static_cast<void>(NextLsnToWrite);
    }

    virtual void
    ReportLowestHeadLsnCrcError(RvdLogLsn LowestHeadLsn)
    {
        static_cast<void>(LowestHeadLsn);
    }

    virtual void
    ReportPhysicalCheckpointRecordFound(RvdLogLsn ReadAt, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(ReadAt);
    }

    virtual void
    ReportHighestLsnsEstablished(RvdLogLsn NextLsnToWrite, RvdLogLsn HighestCompletedLsn, RvdLogLsn HighestCheckpointLsn)
    {
        static_cast<void>(HighestCheckpointLsn);
        static_cast<void>(HighestCompletedLsn);
        static_cast<void>(NextLsnToWrite);
    }

    virtual void
    ReportHighestPhysicalCheckpoint(RvdLogPhysicalCheckpointRecord& Record)
    {
        static_cast<void>(Record);
    }

    virtual void
    ReportRecoveredStreamInfoInCheckpointRecord(std::uint32_t StreamIx, RvdLogStreamInformation& CurrentInfo)
    {
        static_cast<void>(CurrentInfo);
        static_cast<void>(StreamIx);
    }

    virtual void
    ReportPhysicalCheckpointStreamLimits(RvdLogLsn LowestLsn, RvdLogLsn HighestLsn, RvdLogLsn NextLsn)
    {
        static_cast<void>(NextLsn);
        static_cast<void>(HighestLsn);
        static_cast<void>(LowestLsn);
    }

    virtual void
    ReportLowestLogLsnFound(RvdLogLsn LowestLsn)
    {
        static_cast<void>(LowestLsn);
    }

    virtual void
    ReportAllStreamLimitsRecovered(std::uint32_t NumberOfStreams, RvdLogStreamInformation& StreamInfoArray)
    {
        static_cast<void>(StreamInfoArray);
        static_cast<void>(NumberOfStreams);
    }

    virtual void
    ReportPhysicalLogRecovered(
        std::uint64_t Freespace,
        RvdLogLsn LowestLsn,
        RvdLogLsn NextLsnToWrite,
        RvdLogLsn HighestCompletedLsn,
        RvdLogLsn HighestCheckpointLsn)
    {
        static_cast<void>(HighestCheckpointLsn);
        static_cast<void>(HighestCompletedLsn);
        static_cast<void>(NextLsnToWrite);
        static_cast<void>(LowestLsn);
        static_cast<void>(Freespace);
    }

    virtual void
    ReportRecordHeaderApprearsValid(RvdLogRecordHeader& RecordHeader, std::uint64_t CurrentFileOffset)
    {
        static_cast<void>(CurrentFileOffset);
        static_cast<void>(RecordHeader);
    }

    virtual void
    ReportRecordHeaderIsInvalid(RvdLogRecordHeader& RecordHeader, std::uint64_t CurrentFileOffset)
    {
        static_cast<void>(CurrentFileOffset);
        static_cast<void>(RecordHeader);
    }

private:
    void
    OnStart() override;

    void
    FirstMasterBlockReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    SecondMasterBlockReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    bool HasValidRecordHeader(
        /* [in] */ std::uint64_t ChunckNumber,
        /* [in] */ KIoBuffer& Chunck);

    void
    FirstChunckReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    LastChunckReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    GetAllocatedRangesComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    ChunckReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    ktl::StatusCode
    StartNextChunckRead();

    void
    DetermineChuncksComplete(
        /* [in] */ std::uint64_t LowSearchChunckNumber,
        /* [in] */ std::uint64_t LogFileNumberOfChuncks);

    void
    ReadLowChunck();

    void
    ReadLowChunckComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    SplitRecordReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    SearchLowChunckRead(/* [in] */ bool IsContinuedSplitRead);

    ktl::StatusCode GetCurrentChunkRecordAndMetadata(
        /* [in] */ KIoBuffer& ChunkIoBuffer,
        /* [in] */ KIoBufferElement& ChunkIoBufferElementHint,
        /* [in] */ std::uint32_t ChunkIoBufferPositionHint,
        /* [in] */ std::uint32_t ChunkOffset,
        /* [in][out] */ RvdLogRecordHeader*& RecordHeaderCopy,
        /* [out] */ KBuffer::SPtr& ChunkRecordHeaderAndMetadataBuffer,
        /* [out] */ std::uint32_t& ChunkRecordHeaderAndMetadataBufferSize
        );

    RvdLogRecordHeader* GetCurrentChunkRecordHeader(
        /* [in] */ KIoBuffer& ChunkIoBuffer,
        /* [in] */ std::uint32_t ChunkOffset,
        /* [in] */ std::uint32_t SkipOffset,
        /* [in][out] */ KIoBufferElement::SPtr& ChunkIoBufferElementHint,
        /* [in][out] */ std::uint32_t& ChunkIoBufferPositionHint,
        /* [in][out] */ std::uint32_t& ChunkIoBufferSize,
        /* [in][out] */ std::uint32_t& InElementOffset,
        /* [in][out] */ std::byte*& InElementPointer
        );

    void
    SearchFinalHighLsnReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    ValidateLogHeadRecords();

    void
    StartLowestHeadRecordRead();

    void
    LowestHeadRecordReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    ReadLastCheckpoint();

    void
    ReadLastCheckpointComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    ReadNextCompletedLsn();

    void
    ReadNextCompletedLsnCallback(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    AllStreamLimitsRecovered();

    //** Support functions
    void
    StartMultipartRead(/* [in] */ RvdLogLsn LsnToRead, /* [in] */ std::uint32_t SizeToRead, /* [in] */ KAsyncContextBase::CompletionCallback Callback);

    bool
    RecordHeaderAppearsValid(
        /* [in] */ RvdLogRecordHeader* const RecordHeader,
        /* [in] */ std::uint64_t const CurrentFileOffset,
        /* [in][optional] */ RvdLogLsn* const LsnToValidate = nullptr);

    void
    CompleteWithEmptyLogIndication();

    std::uint64_t inline
    ToFileOffsetFromChunk(std::uint64_t ChunkNumber)
    {
        return (ChunkNumber * _Config.GetMaxQueuedWriteDepth()) + RvdDiskLogConstants::BlockSize;
    }

private:
    KBlockDevice::DeviceAttributes      _DevAttrs;
    bool _FirstMasterBlockIsValid;
    std::uint32_t                               _LogSignature[RvdDiskLogConstants::SignatureULongs];
    KSharedPtr<RecordReader>            _RecordReader;
    std::atomic<ktl::StatusCode>                   _ValidationProcessStatus;
    KIoBuffer::SPtr                     _IoBuffer0;
    KIoBuffer::SPtr                     _IoBuffer1;
    KIoBufferElement::SPtr              _SplitReadBuffer;
    std::atomic<std::int32_t>                       _ReadOpCount;
    std::uint64_t                           _FileOffset;
    std::uint64_t                           _FileOffset1;
    std::uint32_t                               _MultipartReadSize;
    bool _DidMultipartRead;
    RvdLogLsn                           _MultipartReadLsn;
	bool _IsSparseFile;

    // State used to scan log head [_HighestCompletedLsn, _HighestLsn]
    RvdLogLsn                           _LowestHeadLsn;
    RvdLogLsn                           _HighestHeadLsn;

    // State used to save and continue SearchLowChunckRead() after a split read completes
    std::uint32_t                               _SavedCurrentChunkOffset;
    bool _SavedFoundValidRecord;
    bool _SavedFoundHole;
    std::uint64_t                           _LogFileNumberOfChuncks;
    std::uint64_t                           _LowSearchChunkNumber;
    std::uint64_t                           _MaxNumberOfSearchChunks;
    std::uint64_t                           _SearchSpaceStep;
    std::uint64_t                           _HighestLsnChunkNumber;

    // Recovered Log File State
    std::uint64_t                           _LogFileSize;
    std::uint64_t                           _LogFileLsnSpace;           // total available LSN-space within _LogFileSize
    std::uint64_t                           _MaxCheckPointLogRecordSize;
    std::uint64_t                           _LogFileFreeSpace;
    RvdLogLsn                           _LowestLsn;
    RvdLogLsn                           _HighestLsn;
    RvdLogLsn                           _NextLsnToWrite;
    RvdLogLsn                           _HighestCompletedLsn;
    RvdLogLsn                           _HighestCheckpointLsn;
    std::uint32_t                               _NumberOfStreams;
    RvdLogConfig                        _Config;
    std::vector<RvdLogStreamInformation>     _StreamInfos;
    wchar_t                               _CreationDirectory[RvdDiskLogConstants::MaxCreationPathSize];
    wchar_t                               _LogType[RvdLogManager::AsyncCreateLog::MaxLogTypeLength];

    //
    // Sparse file recovery
    //
    std::uint32_t                               _CreationFlags;
    std::vector<KBlockFile::AllocatedRange>  _AllocatedRanges;
    std::uint32_t                               _AllocatedRangeIndex;
    std::uint32_t                               _ChunckIndexInRange;
    std::uint32_t                               _CurrentChunckIndex;

    std::uint32_t                               _LowChunkIndex;
    std::uint32_t                               _HighChunkIndex;

    std::uint32_t                               _ReadLength;
    enum { DetermineLowChunck, DetermineHighChunck }   _DetermineChunckState;

};


//** Log file stream recovery class
//
// This class performs the verification and recovery on a stream in a log file. This process, if successful,
// results in capturing the state of the log stream contents (e.g. all records, truncation point, last cp...).
// This recovered state provides enough information to re-open a log stream.
//
// The process of recovery is started via the StartRecovery() method and once that async operation completes
// successfully, the UpdateSnappedLogState() method can be used to retrieve the recovered log stream state.
//
export class RvdLogStreamRecovery : public RvdLogRecoveryBase
{
protected:
    friend void ::_delete<RvdLogStreamRecovery>(RvdLogStreamRecovery*);
    RvdLogStreamRecovery();
    ~RvdLogStreamRecovery() override;

public:
    using SPtr = KSharedPtr<RvdLogStreamRecovery>;
    using CSPtr = KSharedPtr<RvdLogStreamRecovery const>;

    void
    //* Start the physical log recovery.
    //
    // Parameters:
    //      BlockDevice         -   Device I/O abstraction thru which the log file contents will be read.
    //      Config              -   The RvdLogConfig recovered from the containing log file.
    //      LogId               -   Unique ID of the log that is to be recovered.
    //      LogFileLsnSpace     -   Available LSN space in physical log.
    //      LogLowestLsn        -   Lowest LSN known to exits in the log file - no record can exist below this.
    //      LogNextLsnToWrite   -   Highest LSN+1 of the log file - no records can exist at or above this.
    //      LogSignature        -   Unique log file signature.
    //      ForStream           -   Initial stream extent information - typically recovered via RvdLogRecovery or
    //                              a previously opened stream in a running system.
    //
    StartRecovery(
        /* [in] */ KBlockDevice::SPtr BlockDevice,
        /* [in] */ RvdLogConfig& Config,
        /* [in] */ RvdLogId& LogId,
        /* [in] */ std::uint64_t LogFileLsnSpace,
        /* [in] */ RvdLogLsn LogLowestLsn,
        /* [in] */ RvdLogLsn LogNextLsnToWrite,
        /* [in][size_is(RvdDiskLogConstants::SignatureULongs)] */ std::uint32_t LogSignature[RvdDiskLogConstants::SignatureULongs],
        /* [in] */ RvdLogStreamInformation& ForStream,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    void
    //* Return recovered stream state
    //
    GetRecoveredStreamInformation(
        /* [out] */ RvdLogStreamInformation&  StreamInfo,
        /* [out] */ RvdAsnIndex*& AsnIndex,
        /* [out] */ RvdLogLsnEntryTracker*& LsnIndex,
        /* [out] */ RvdLogAsn& TruncationPoint,
        /* [out] */ RvdLogLsn& HighestCheckPointLsn);

protected:
    // Derivation interface
    //** Recovery/Validate failure notification interface
    virtual void
    InvalidMultiSegmentStreamCheckpointRecord(RvdLogUserStreamRecordHeader& RecordHeader, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(RecordHeader);
    }

    virtual void
    InvalidStreamIdInValidRecord(RvdLogUserStreamRecordHeader& RecordHeader)
    {
        static_cast<void>(RecordHeader);
    }

    virtual void
    AddLowerLsnRecordIndexEntryFailed(ktl::StatusCode Status, RvdLogUserStreamRecordHeader& RecordHeader, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(RecordHeader);
        static_cast<void>(Status);
    }

    virtual void
    AddAsnRecordIndexEntryFailed(ktl::StatusCode Status, RvdLogAsn RecordAsn, std::uint64_t RecordVersion, std::uint32_t LineNumber)
    {
        static_cast<void>(LineNumber);
        static_cast<void>(RecordVersion);
        static_cast<void>(RecordAsn);
        static_cast<void>(Status);
    }

    virtual void
    LsnIndexQueryRecordFailed(ktl::StatusCode Status)
    {
        static_cast<void>(Status);
    }

    virtual void
    LsnIndexRecordMissing(RvdLogLsn Lsn)
    {
        static_cast<void>(Lsn);
    }

    virtual void
    ReportLogStreamRecovered(
        RvdLogStreamId& StreamId,
        RvdLogStreamType& StreamType,
        std::uint32_t LsnCount,
        RvdLogLsn LowestLsn,
        RvdLogLsn HighestLsn,
        RvdLogLsn NextLsn,
        RvdLogLsn HighestStreamCheckPoint,
        std::uint32_t AsnCount,
        RvdLogAsn LowestAsn,
        RvdLogAsn HighestAsn,
        RvdLogAsn TruncationAsn,
        RvdLogLsn TruncationLsn)
    {
        static_cast<void>(TruncationLsn);
        static_cast<void>(TruncationAsn);
        static_cast<void>(HighestAsn);
        static_cast<void>(LowestAsn);
        static_cast<void>(AsnCount);
        static_cast<void>(HighestStreamCheckPoint);
        static_cast<void>(NextLsn);
        static_cast<void>(HighestLsn);
        static_cast<void>(LowestLsn);
        static_cast<void>(LsnCount);
        static_cast<void>(StreamType);
        static_cast<void>(StreamId);
    }

private:
    void
    OnStart() override;

    void
    ContinueRecoveryOfStream();

    void
    ReadStreamRecordComplete(KAsyncContextBase* const Parent, KAsyncContextBase& CompletedContext);

    void
    StreamRecoveryDone();

    ktl::StatusCode
    AddOrUpdateRvdAsnIndexEntry(
        RvdLogAsn Asn,
        std::uint64_t AsnVersion,
        std::uint32_t IoBufferSize,
        RvdLogLsn Lsn);

protected:
    RvdLogStreamId const& GetStreamId()
    {
        return _StreamInfo.LogStreamId;
    }

private:
    RvdLogConfig*                       _Config;
    std::uint64_t                           _LogFileLsnSpace;
    RvdLogLsn                           _LogLowestLsn;
    RvdLogLsn                           _LogNextLsnToWrite;
    RvdLogStreamInformation             _StreamInfo;
    RvdLogLsn                           _StreamHighestCheckPointLsn;
    std::uint32_t                               _LogSignature[RvdDiskLogConstants::SignatureULongs];
    KSharedPtr<RecordReader>            _RecordReader;
    KUniquePtr<RvdAsnIndex>             _AsnIndex;
    KUniquePtr<RvdLogLsnEntryTracker>    _LsnIndex;
    RvdLogAsn                           _TruncationPoint;
    RvdLogLsn                           _NextStreamLsn;
    KIoBuffer::SPtr                     _IoBuffer0;
    std::uint32_t                               _NumberOfCheckpointSegments;    // UINT32_MAX means 1st cp not read yet
    std::uint32_t                               _NextExpectedCheckpointSegment;
};

//** Support types for log file recovery

//** Log File Record Reader class
//
//  This class reads the entire record and fully validates the RVD Log record header and metadata.
//  A successful read returns a KIoBuffer with a single element in it containing the entire record.
//  This is accomplished by via memory copies and thus may not perform well enough for all use cases.
//
class RvdLogRecoveryBase::RecordReader : public KAsyncContextBase
{
    friend void ::_delete<RecordReader>(RecordReader*);
    ~RecordReader() override;

public:
    using SPtr = KSharedPtr<RecordReader>;
    using CSPtr = KSharedPtr<RecordReader const>;

    static ktl::StatusCode
    Create(
        /* [in] */ KBlockDevice::SPtr FromBlockDevice,
        /* [in] */ RvdLogConfig& Config,
        /* [in] */ std::uint64_t const LogSpace,
        /* [in] */ RvdLogId& LogId,
        /* [in] */ std::uint32_t (&LogSignature)[RvdDiskLogConstants::SignatureULongs],
        /* [out] */ RecordReader::SPtr& Result,
        /* [in] */ std::uint32_t const AllocationTag,
        /* [in] */ KAllocator& Allocator);

    void
    StartRead(
        /* [in] */ RvdLogLsn& AtLsn,
        /* [out] */ KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    void
    StartPhysicalRead(
        /* [in] */ std::uint64_t AtOffset,
        /* [out] */ KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

private:
    RecordReader(
        /* [in] */ KBlockDevice::SPtr FromBlockDevice,
        /* [in] */ RvdLogConfig&      Config,
        /* [in] */ std::uint64_t const    LogSpace,
        /* [in] */ RvdLogId&          LogId,
        /* [in] */ std::uint32_t(&            LogSignature)[RvdDiskLogConstants::SignatureULongs]);

    void
    DoComplete(ktl::StatusCode Status);

    void
    OnStart() override;

    void
    HeaderReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    RecordReadComplete(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletedContext);

    void
    FinishRecordRead();

private:
    RvdLogConfig&           _Config;
    KBlockDevice::SPtr      _BlockDevice;
    std::uint64_t const         _LogSpace;
    RvdLogId&               _LogId;
    std::uint32_t(&                 _LogSignature)[RvdDiskLogConstants::SignatureULongs];
    KAsyncContextBase::SPtr _ReadOp0;
    KAsyncContextBase::SPtr _ReadOp1;

    bool _IsDoingLsnRead;
    std::uint64_t               _FileOffet;
    RvdLogLsn               _Lsn;
    KIoBuffer::SPtr*        _ResultingIoBuffer;

    std::uint32_t                   _NumberOfReadsLeft;
    ktl::StatusCode                _StatusOfOtherOp;
    KIoBuffer::SPtr         _IoBuffer0;
    KIoBuffer::SPtr         _IoBuffer1;
    KIoBuffer::SPtr         _IoBuffer2;
    std::uint32_t                   _TotalSizeToRead;
};
