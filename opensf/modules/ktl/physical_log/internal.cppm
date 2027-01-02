/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    opensf.ktl.physical_log.internal

    Description:
      Physical log manager, container and stream implementation.

    History:
      PengLi, Richhas    22-Oct-2010         Initial version.

--*/

export module opensf.ktl.physical_log.internal;
import std;
import opensf.ktl.physical_log.indexes;
import opensf.ktl.blockdevice;
import opensf.ktl.instrumentation;
import opensf.ktl.queues;
import opensf.ktl.quota;
import opensf.ktl.trace;

// Common global (static) utility functions
class RvdLogUtility
{
public:
    static std::uint32_t const      AsciiGuidLength = 38;

    static void
    //* Convert a GUID to an array of ascii characters in the form of:
    //      {12345678-1234-1234-1234-123456789012} - 38 bytes
    //
    GuidToAcsii(/* [in] */ const opensf::guid& Guid, /* [out][byte_count(38)] */ char* ResultArray);

    class AsciiGuid
    {
    public:
        AsciiGuid();
        AsciiGuid(/* [in] */ const opensf::guid& Guid);

        const char*
        Get();

        void
        Set(/* [in] */ const opensf::guid& Guid);

    private:
        void
        Init();

    private:
        char _Value[RvdLogUtility::AsciiGuidLength + 1];
    };

    class AsciiTwinGuid
    {
    public:
        AsciiTwinGuid();
        AsciiTwinGuid(/* [in] */ const opensf::guid& Guid0, /* [in] */ const opensf::guid& Guid1);

        const char*
        Get();

        void
        Set(/* [in] */ const opensf::guid& Guid0, /* [in] */ const opensf::guid& Guid1);

    private:
        void
        Init();

    private:
        char _Value[(RvdLogUtility::AsciiGuidLength * 2) + 2];
    };
};

//** Convenient typedefs and forward defs
class RvdLogStreamImp;
class LogStreamDescriptor;
class AsyncDeleteLogStreamContextImp;
typedef KSharedPtr<KWeakRef<RvdLogStreamImp>> StreamWRef;

//** RvdLogManager implementation class
class RvdLogManagerImp : public RvdLogManager
{
    friend void ::_delete<RvdLogManagerImp>(RvdLogManagerImp*);
    ~RvdLogManagerImp() override;

public:
    using SPtr = KSharedPtr<RvdLogManagerImp>;
    using CSPtr = KSharedPtr<RvdLogManagerImp const>;

    ktl::StatusCode
    Activate(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    Deactivate() override;

    ktl::StatusCode
    CreateAsyncEnumerateLogsContext(/* [out] */ AsyncEnumerateLogs::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncCreateLogContext(/* [out] */ AsyncCreateLog::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncOpenLogContext(/* [out] */ AsyncOpenLog::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncQueryLogIdContext(/* [out] */ AsyncQueryLogId::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncDeleteLogContext(/* [out] */ AsyncDeleteLog::SPtr& Context) override;

    ktl::StatusCode
    RegisterVerificationCallback(
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [in] */ VerificationCallback Callback) override;

    VerificationCallback
    UnRegisterVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) override;

    VerificationCallback
    QueryVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) override;

    // forward define strongly typed DiskLog derivation of RvdLog
    class RvdOnDiskLog;

private:
    // Forward define private async operation implementations
    class AsyncOpenLogImp;
    class AsyncQueryLogIdImp;
    class AsyncEnumerateLogsImp;
    class AsyncCreateLogImp;
    class AsyncDeleteLogImp;
    class DiskRecoveryOp;

    // Friendly relations
    friend ktl::StatusCode RvdLogManager::Create(
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator& Allocator,
        /* [out] */ RvdLogManager::SPtr& Result);

    RvdLogManagerImp(/* [in] */ std::uint32_t MaxNumberOfLogsHint);

    void
    OnStart() override;

    void
    OnCancel() override;

    bool inline
    TryAcquireActivity();

    void inline
    ReleaseActivity();

    ktl::StatusCode
    FindOrCreateLog(
        /* [in] */ bool const MustCreate,
        /* [in] */ KGuid& DiskId,
        /* [in] */ RvdLogId& LogId,
        /* [in] */ std::wstring_view OptionalLoggerPath,
        /* [out] */ KSharedPtr<RvdOnDiskLog>& ResultRvdLog);

    ktl::StatusCode                // Returns STATUS_PENDING iif async recovery is taking place
    TryDiskRecovery(
        /* [in] */ KGuid DiskId,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    void
    DiskLogDestructed();

    enum ActiveState : std::uint32_t
    {
        Inactive,
        Active,
        Deactivating
    };

    // RvdOnDiskLog weak ref index entry
    typedef KSharedPtr<KWeakRef<RvdOnDiskLog>> DiskLogWRef;
    struct KeyedDiskLogWRef
    {
        RvdLogId Key;
        DiskLogWRef WRef;
    };

private:
    // This count control the overall life time of an RvdLogManagerImp. It MUST be 0 when Activate() is called;
    // Activate() increments it to reflect there is a activity - the instance being active. Deactivate causes
    // this value to be decremented. Any operations being performed on a RvdLogManagerImp will cause this value
    // to be incremented by one for the duration of the activity. All RvdLog making reference to an RvdLogManagerImp
    // also are reflected in this count; which is decremented when such and RvdLog instance destructs. At any point
    // when this value is dec'd to zero, Complete() is called.
    std::atomic<std::int32_t>                       _ActivityCount;
    std::atomic<bool>                    _IsActive;

    std::mutex                          _Lock;      // Protects:
        std::vector<KeyedDiskLogWRef>                _OnDiskLogObjectArray;
        struct StreamTypeHash
        {
            std::size_t operator()(opensf::guid const& id) const { return K_DefaultHashFunction(id); }
        };
        std::unordered_map<opensf::guid, VerificationCallback, StreamTypeHash> _callbacks;
};

bool inline
RvdLogManagerImp::TryAcquireActivity()
//
// Try and acquire the right to use this instance. Once _ActivityCount reaches zero, no
// such right will be granted as the instance is in a deactivating state.
//
// Returns: FALSE - iif _ActivityCount has been latched at zero - only another Activate()
//                  will allow TRUE to be returned beyond that point.
//          TRUE  - _ActivityCount has been incremented safely and zero was not touched
{
    auto value = _ActivityCount.load();
    while (value > 0 && _IsActive)
    {
        std::int32_t newValue = value + 1;
        if (_ActivityCount.compare_exchange_strong(value, newValue))
        {
            // We did a safe interlocked inc of _ActivityCount
            return true;
        }
    }

    return false;
}

void inline
RvdLogManagerImp::ReleaseActivity()
//
// Release the right of usage acquired via TryAcquireActivity().
//
// Completes operation cycle when _ActivityCount goes to zero.
//
{
    ktl::DebugAssert([&] { return _ActivityCount > 0; });
    if (--_ActivityCount == 0)
    {
        // API is locked and there is no other activity in this instance - complete the
        // operation cycle started with Activate()
        ktl::Invariant(Complete(ktl::status::success), "Complete(ktl::status::success)");
    }
}

//** RvdLogStreamImp class
class RvdLogStreamImp : public RvdLogStream, public KWeakRefType<RvdLogStreamImp>
{
    friend void ::_delete<RvdLogStreamImp>(RvdLogStreamImp*);
    ~RvdLogStreamImp() override;

public:
    using SPtr = KSharedPtr<RvdLogStreamImp>;
    using CSPtr = KSharedPtr<RvdLogStreamImp const>;

    std::int64_t
    QueryLogStreamUsage() override ;

    void
    QueryLogStreamType(/* [out] */ RvdLogStreamType& LogStreamType) override;

    void
    QueryLogStreamId(/* [out] */ RvdLogStreamId& LogStreamId) override;

    ktl::StatusCode
    QueryRecordRange(
        /* [out][optional] */ RvdLogAsn* const LowestAsn,
        /* [out][optional] */ RvdLogAsn* const HighestAsn,
        /* [out][optional] */ RvdLogAsn* const LogTruncationAsn) override;

    std::uint64_t
    QueryCurrentReservation() override
    {
        return _ReservationHeld;
    }

    ktl::StatusCode
    CreateAsyncWriteContext(/* [out] */ RvdLogStream::AsyncWriteContext::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncReadContext(/* [out] */ RvdLogStream::AsyncReadContext::SPtr& Context) override;

    ktl::StatusCode
    CreateUpdateReservationContext(/* [out] */ RvdLogStream::AsyncReservationContext::SPtr& Context) override;

    ktl::StatusCode
    QueryRecord(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out][optional] */ RecordDisposition* const Disposition,
        /* [out][optional] */ std::uint32_t* const IoBufferSize,
        /* [out][optional] */ std::uint64_t* const DebugInfo1) override;

    ktl::StatusCode
    QueryRecord(
        /* [in][out] */ RvdLogAsn& RecordAsn,
        /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out][optional] */ RecordDisposition* const Disposition,
        /* [out][optional] */ std::uint32_t* const IoBufferSize,
        /* [out][optional] */ std::uint64_t* const DebugInfo1) override;

    ktl::StatusCode
    QueryRecords(
        /* [in] */ RvdLogAsn LowestAsn,
        /* [in] */ RvdLogAsn HighestAsn,
        /* [in] */ KArray<RecordMetadata>& ResultsArray) override;

    ktl::StatusCode
    DeleteRecord(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version) override;

    void
    Truncate(/* [in] */ RvdLogAsn TruncationPoint, /* [in] */ RvdLogAsn PreferredTruncationPoint) override;

    void
    TruncateBelowVersion(/* [in] */ RvdLogAsn TruncationPoint, std::uint64_t Version) override;

    ktl::StatusCode
    SetTruncationCompletionEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) override;

    //** Test support API

    void
    GetPhysicalExtent(/* [out] */ RvdLogLsn& Lowest, /* [out] */ RvdLogLsn& Highest);

    LogStreamDescriptor&
    UnsafeGetLogStreamDescriptor()
    {
        return _LogStreamDescriptor;
    }

    //** API supporting RvdLogManagerImp::RvdOnDiskLog
    RvdLogStreamImp(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& StreamDesc,
        /* [in] */ std::uint32_t UniqueInstanceId);

    LogStreamDescriptor& GetLogStreamDescriptor() { return _LogStreamDescriptor; };

    // Forward define the private imp classes for RvdLogStream::AsyncWriteContext
    // and RvdLogStream::AsyncReadContext abstractions
    class AsyncWriteStream;
    class AsyncReadStream;
    class AsyncReserveStream;

    // Both queues use the same standard-layout hook, never the polymorphic write context.
    struct WriteQueueEntry
    {
        KListEntry Links;
        AsyncWriteStream* Owner;

        RvdLogLsn GetAsyncOrderedGateKey();
        RvdLogLsn GetNextAsyncOrderedGateKey();
    };

    typedef KDelegate<void()> StreamDestructionCallback;

    void
    SetStreamDestructionCallback(/* [in][optional] */ const StreamDestructionCallback& Callback)
    {
        if (Callback)
        {
            ktl::DebugAssert([&] { return !_DestructionCallback; });
        }

        _DestructionCallback = Callback;
    }

private:

    void
        InitiateTruncationWrite(
        );

    void
    OnTruncationComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase&       CompletingSubOp);

private:
    // BUG, richhas, xxxxx, revisit what state needs to be carried here - e.g. does _StreamId need to be here given
    //                      _StreamInfo is here? Fix this once the deletion logic/approach is reworked.
    KSharedPtr<RvdLogManagerImp::RvdOnDiskLog>  _Log;
    LogStreamDescriptor&                        _LogStreamDescriptor;
    std::uint32_t const                                 _ThisInstanceId;
    StreamDestructionCallback                   _DestructionCallback;   // !null means there is a pending delete or create
                                                                        // to be continued by the dtor - _State MUST == Deleted
    std::uint64_t                                   _ReservationHeld;
    KSharedPtr<AsyncWriteStream>                _AutoCloseReserveOp;

    KAsyncContextBase::CompletionCallback       _TruncationCompletion;
    std::mutex                                   _ThisLock;
    KAsyncEvent*                                _TruncationCompletionEvent;
};

//** LogStreamDescriptor - all streams carried within a log are represented by an
//   instance of this class - no matter if that stream is open for access by the
//   log user or not.
class LogStreamDescriptor : public KObject<LogStreamDescriptor>
{
public:
    KListEntry                  Links;
    KAsyncLock                  OpenCloseDeleteLock;
    // BUG, richhas, xxxxx, consider only tracking Deleting here and move the opened indication
    //                      into the underlying RvdLogStreamImp. Background thinking: if Deleting
    //                      is indicated here, that is a one way state in that the Stream marked
    //                      as such WILL be deleted at some point from _Streams and all open/create
    //                      /delete ops finding such a mark will fail. This means that an Opened
    //                      indication will be carried in the related RvdLogStreamImp and that will
    //                      protected by the OpenCloseDeleteLock here.
    //                          - Pull SerialNumber
    //                          - Pull StreamClosed()
    //
    enum OpenState
    {
        Closed,
        Opened,
        Deleting
    };

    OpenState                       State;
    std::uint32_t                           SerialNumber;       // Incremented everytime a new StreamImp
                                                        // is created for a given Stream obj
    RvdLogStreamInformation&        Info;
    RvdAsnIndex                     AsnIndex;
    RvdLogLsnEntryTracker           LsnIndex;
    StreamWRef                      WRef;               // WeakRef to (optional) API stream component if this stream is
                                                        // in use by a user

    KSharedPtr<RvdLogStreamImp::AsyncWriteStream> CheckPointRecordWriteOp;      // Each Stream can have 1 outstanding CP write op

    std::atomic<std::int32_t>                   StreamTruncateWriteOpsRequested;            // > 0 means StreamTruncateWriteOp is active
        KSharedPtr<RvdLogStreamImp::AsyncWriteStream> StreamTruncateWriteOp;    // Each Stream can have 1 outstanding truncate op

    // Logical Stream Level Asn and Lsn Cursors - NOTE: Physical Log file stream related limits are carried in Info and are
    // tightly maintained by the physical stream write path logic - see RvdLofStreamImp::AsyncWriteStream
    RvdLogAsn                       MaxAsnWritten;
    RvdLogAsn                       TruncationPoint;
    RvdLogLsn                       HighestLsn;
    RvdLogLsn                       LastCheckPointLsn;
    RvdLogLsn                       LsnTruncationPointForStream;

    KInstrumentedComponent::SPtr    _InstrumentedComponent;
public:
    LogStreamDescriptor(/* [in] */ KAllocator& Allocator, /* [in] */ RvdLogStreamInformation& StreamInfo);

    ktl::StatusCode
    BuildStreamCheckPointRecordTables(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ KIoBuffer& RecordBuffer,
        /* [in] */ RvdLogConfig& Config,
        /* [out] */ std::uint32_t& SizeWrittenInRecordBuffer);

    bool
    Truncate(/* [in] */ RvdLogAsn UpToAsn);    // returns TRUE if UpToAsn caused LsnTruncationPointForStream to advance

    void
    GetAsnRange(/* [out] */ RvdLogAsn& LowestAsn, /* [out] */ RvdLogAsn& HighestAsn);

private:
    LogStreamDescriptor();
};


//** Disk-based Log derivation of the RvdLog abstraction
class RvdLogManagerImp::RvdOnDiskLog : public RvdLog, public KWeakRefType<RvdOnDiskLog>
{
    friend void ::_delete<RvdOnDiskLog>(RvdOnDiskLog*);
    ~RvdOnDiskLog() override;

public:
    using SPtr = KSharedPtr<RvdOnDiskLog>;
    using CSPtr = KSharedPtr<RvdOnDiskLog const>;

    const wchar_t* LogContainerText = L"LogContainer";

    ktl::StatusCode
    QueryLogType(/* [out] */ std::wstring& LogType) override;

    void
    QueryLogId(/* [out] */ KGuid& DiskId, /* [out] */ RvdLogId& LogId) override;

    void
    QuerySpaceInformation(/* [out][optional] */ std::uint64_t* const TotalSpace, /* [out][optional] */ std::uint64_t* const FreeSpace) override;

    std::uint64_t QueryReservedSpace() override ;

    void
    QueryCacheSize(/* [out][optional] */ std::int64_t* const ReadCacheSizeLimit, /* [out][optional] */ std::int64_t* const ReadCacheUsage) override;

    std::uint64_t
    QueryCurrentReservation() override
    {
        return _LogFileReservedSpace;
    }

    std::uint32_t
    QueryMaxAllowedStreams() override
    {
        return _Config.GetMaxNumberOfStreams();
    }

    std::uint32_t
    QueryMaxRecordSize() override
    {
        return _Config.GetMaxRecordSize();
    }

    std::uint32_t
    QueryMaxUserRecordSize() override
    {
        return _Config.GetMaxUserMetadataSize();
    }

    std::uint32_t
    QueryUserRecordSystemMetadataOverhead() override
    {
        return sizeof(RvdLogUserRecordHeader);
    }

    void
    QueryLsnRangeInformation(
        /* [out] */ std::int64_t& LowestLsn,
        /* [out] */ std::int64_t& HighestLsn,
        /* [out] */ RvdLogStreamId& LowestLsnStreamId
        ) override ;

    void
    SetCacheSize(/* [in] */ std::int64_t CacheSizeLimit) override;

    ktl::StatusCode
    CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) override;

    ktl::StatusCode
    CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) override;

    ktl::StatusCode
    UnsafeSnapLogState(/* [out] */ LogState::SPtr& Result, /* [in] */ std::uint32_t const AllocationTag, /* [in] */ KAllocator& Allocator);

    ktl::StatusCode
    PopulateLogState(/* [in] */ LogState::SPtr& State);

    //** Test support API
    bool
    IsStreamIdValid(/* [in] */ RvdLogStreamId StreamId) override;

    bool
    GetStreamState(
        /* [in] */ RvdLogStreamId StreamId,
        /* [out][optional] */ bool * const IsOpen = nullptr,
        /* [out][optional] */ bool * const IsClosed = nullptr,
        /* [out][optional] */ bool * const IsDeleted = nullptr) override;

    bool
    IsLogFlushed() override;

    void
    GetPhysicalExtent(/* [out] */ std::int64_t& Lowest, /* [out] */ std::int64_t& NextLsn);

    std::uint64_t
    GetAvailableLsnSpace()
    {
        return _LogFileLsnSpace;
    }

    std::uint64_t
    RemainingLsnSpaceToEOF();

    std::uint32_t
    GetNumberOfStreams() override;

    std::uint32_t
    GetStreams(/* [in] */ std::uint32_t MaxResults, /* [in] */ RvdLogStreamId* Streams) override;

    std::uint64_t
    GetQuotaGateState();

    KBlockDevice::SPtr
    GetBlockDevice()
    {
        return _BlockDevice;
    }

    void
    SetBlockDevice(/* [in] */ KBlockDevice& BlockDevice)
    {
        _BlockDevice = &BlockDevice;
    }

    RvdLogConfig&
    GetConfig()
    {
        return _Config;
    }

    //** API supporting RvdLogManagerImp
    class AsyncMountLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncMountLog>(AsyncMountLog*);
        ~AsyncMountLog() override;

    public:
        using SPtr = KSharedPtr<AsyncMountLog>;
        using CSPtr = KSharedPtr<AsyncMountLog const>;

        AsyncMountLog(/* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

        //
        // This method asynchronously mounts a log.
        //
        // Mounting a log involves building any neccessary in-memory data structures,
        // and running crash recovery. It should only be invoked by the owning RvdLogManager.
        //
        // Parameters:
        //  ParentAsyncContext  - Supplies an optional parent async context.
        //  CallbackPtr         - Supplies an optional callback delegate to be notified
        //                        when the physical log is mounted.
        //
        // Completion status:
        //  STATUS_SUCCESS                  - The operation completed successfully.
        //  STATUS_NOT_FOUND                - The speficied log does not exist.
        //  STATUS_CRC_ERROR                - The log file failed CRC verification.
        //  K_STATUS_LOG_STRUCTURE_FAULT    - The log file's structure is incorrect
        //  K_STATUS_LOG_INVALID_LOGID      - The log file's structure's log id is incorrect
        //
        void
        StartMount(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart() override;

        void
        DoComplete(/* [in] */ ktl::StatusCode Status);

        void
        GateAcquireComplete(/* [in] */ std::uint8_t IsAcquired, /* [in] */ KAsyncLock& LockAttempted);

        void
        LogFileCheckCreationFlags(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        LogFileReadMasterBlock(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        LogFileOpenComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        RecoveryComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

    private:
        class Recovery;

    private:
        KIoBuffer::SPtr             _IoBuffer;
        RvdOnDiskLog::SPtr          _Owner;
        KSharedPtr<Recovery>        _RecoveryState;
    };

    ktl::StatusCode
    CreateAsyncMountLog(/* [out] */ AsyncMountLog::SPtr& Context);

    class AsyncCreateLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncCreateLog>(AsyncCreateLog*);
        ~AsyncCreateLog() override;

    public:
        using SPtr = KSharedPtr<AsyncCreateLog>;
        using CSPtr = KSharedPtr<AsyncCreateLog const>;

        AsyncCreateLog(RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

        // This method asynchronously creates and mounts a log.
        //
        // This involves creation of an empty log structure on disk, building any
        // neccessary in-memory data structures. It should only be invoked by the
        // owning RvdLogManager.
        //
        // Parameters:
        //  ParentAsyncContext  - Supplies an optional parent async context.
        //  CallbackPtr         - Supplies an optional callback delegate to be notified
        //                        when the physical log is mounted.
        //
        // Completion status:
        //  STATUS_SUCCESS      - The operation completed successfully.
        //  STATUS_NOT_FOUND    - The speficied log does not exist.
        //  STATUS_CRC_ERROR    - The log file failed CRC verification.
        //
        void
        StartCreateLog(
            /* [in] */ RvdLogConfig& Config,
            /* [in] */ std::wstring_view LogType,
            /* [in] */ std::int64_t const LogSize,
            /* [in] */ bool hasCustomPath,
            /* [in] */ std::uint32_t CreationFlags,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart() override;

        void
        GateAcquireComplete(/* [in] */ std::uint8_t IsAcquired, /* [in] */ KAsyncLock& LockAttempted);

        void
        DoComplete(/* [in] */ ktl::StatusCode Status);

        void
        DoCompleteWithDelete(/* [in] */ ktl::StatusCode Status);

        void
        LogDirCreateComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        OnLogDirCreateComplete();

        void
        LogFileCreateComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        HeaderWriteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        TrailerWriteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

        void
        LogFileDeleteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

    private:
        RvdOnDiskLog::SPtr  _Owner;
        ktl::log::LogType _LogType;
        std::int64_t            _LogSize;
        RvdLogConfig        _ConfigParams;
        bool                _HasCustomPath;
        KIoBuffer::SPtr     _MasterBlkIoBuffer;
        ktl::StatusCode            _DoCompleteWithDeleteStatus;
        std::uint32_t               _CreationFlags;
    };

    ktl::StatusCode
    CreateAsyncCreateLog(/* [out] */ AsyncCreateLog::SPtr& Context);

    class AsyncDeleteLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncDeleteLog>(AsyncDeleteLog*);
        ~AsyncDeleteLog() override;

    public:
        using SPtr = KSharedPtr<AsyncDeleteLog>;
        using CSPtr = KSharedPtr<AsyncDeleteLog const>;

        AsyncDeleteLog(/* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr Owner);

        //
        // This method asynchronously deletes a log.
        //
        // Parameters:
        //  ParentAsyncContext  - Supplies an optional parent async context.
        //  CallbackPtr         - Supplies an optional callback delegate to be notified
        //                        when the physical log is mounted.
        //
        // Completion status:
        //  STATUS_SUCCESS      - The operation completed successfully.
        //  STATUS_NOT_FOUND    - The speficied log does not exist.
        //  K_STATUS_FILE_BUSY  - The log file is already opened.
        //
        void
        StartDelete(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    private:
        void
        OnStart() override;

        void
        DoComplete(/* [in] */ ktl::StatusCode Status);

        void
        GateAcquireComplete(/* [in] */ std::uint8_t IsAcquired, /* [in] */ KAsyncLock& LockAttempted);

        void
        LogFileDeleteComplete(
            /* [in][optional] */ KAsyncContextBase* const Parent,
            /* [in] */ KAsyncContextBase& CompletingSubOp);

    private:
        RvdOnDiskLog::SPtr          _Owner;
    };

    ktl::StatusCode
    CreateAsyncDeleteLog(/* [out] */ AsyncDeleteLog::SPtr& Context);

    ktl::StatusCode
    SetShutdownEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) override;

    RvdOnDiskLog(
        /* [in] */ RvdLogManagerImp* const LogManager,
        /* [in] */ KGuid& DiskId,
        /* [in] */ RvdLogId& LogId,
        /* [in] */ std::wstring&& FullyQualifiedLogName);

private:
    friend class RvdLogStreamImp;

    // Private API supporting the friend Async*LogStreamContextImps:
    friend class AsyncCreateLogStreamContextImp;
    friend class AsyncOpenLogStreamContextImp;
    friend class AsyncDeleteLogStreamContextImp;

    ktl::StatusCode
    CompleteActivation(/* [in] */ RvdLogConfig& Config);

    ktl::StatusCode
    FindOrCreateStream(
        /* [in] */ bool const MustCreate,
        /* [in] */ const RvdLogStreamId& LogStreamId,
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [out] */ KSharedPtr<RvdLogStreamImp>& ResultStream,
        /* [out] */ LogStreamDescriptor*& ResultStreamDesc);

    std::uint32_t
    UnsafeAllocateStreamInfo();

    void
    UnsafeDeallocateStreamInfo(/* [in][out] */ RvdLogStreamInformation& EntryToFree);

    ktl::StatusCode
    UnsafeAllocateLogStreamDescriptor(
        /* [in] */ const RvdLogStreamId& LogStreamId,
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [out] */ LogStreamDescriptor*& Result);

    std::uint32_t
    SnapSafeCopyOfStreamsTable(/* [out] */ RvdLogStreamInformation* DestLocation);

    ktl::StatusCode
    StartDeleteStream(
        /* [in] */ RvdLogStreamId& LogStreamId,
        /* [out] */ KSharedPtr<RvdLogStreamImp>& ResultStreamSPtr,
        /* [out] */ LogStreamDescriptor*& ResultStream);

    void
    FinishDeleteStream(/* [in] */ LogStreamDescriptor* const LogStreamDescriptor);

    void
    StreamClosed(/* [in] */ LogStreamDescriptor& LogStreamDescriptor, /* [in] */ std::uint32_t StreamImpInstanceId);

    RvdLogLsn
    ComputeLowestUsedLsn();

    void
        ComputeUnusedFileRanges(
        /* [out] */ std::uint64_t& FromRange1,
        /* [out] */ std::uint64_t& ToRange1,
        /* [out] */ std::uint64_t& FromRange2,
        /* [out] */ std::uint64_t& ToRange2
        );

    ktl::StatusCode
    EnqueueStreamWriteOp(/* [in] */ RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue);

    void
    IncomingStreamWriteDequeueCallback(
        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    SuspendIncomingStreamWriteDequeuing();

    void
    ResumeIncomingStreamWriteDequeuing();

    ktl::StatusCode
    EnqueueCompletedStreamWriteOp(/* [in] */ RvdLogStreamImp::AsyncWriteStream& WriteOpToEnqueue);

    bool
    IsIncomingStreamWriteOpQueueDispatched()
    {
        return _IncomingStreamWriteOpQueueRefCount > 0;
    }

    void
    CompletingStreamWriteLsnOrderedGateCallback(
        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    // LSN/File Space Related Utility Functions
    std::uint64_t
    ToFileAddress(/* [in] */ RvdLogLsn Lsn)
    {
        return RvdLogRecordHeader::ToFileAddress(Lsn, _LogFileLsnSpace);
    }

    std::uint64_t
    ToFileAddress(
        /* [in] */ RvdLogLsn Lsn,
        /* [in] */ std::uint32_t const SizeToMap,
        /* [out] */ std::uint32_t& FirstSegmentSize)
    //
    // Map an LSN and length (from that LSN) -> file offset and length of a first segment
    //
    // Parameters:
    //      Lsn         - Starting location in LSN-space
    //      SizeToMap   - Length of the LSN-space
    //
    // Returns:              - File Offset of a first segment of the LSN-space [Lsn, Lsn + SizeToMap)
    //      FirstSegmentSize - size of the returned File Offset of the first segment of the LSN-space [Lsn, Lsn + SizeToMap).
    //                         NOTE: if this value is < SizeToMap; then the file space is wrapped
    //
    //
    {
        return RvdLogRecordHeader::ToFileAddress(Lsn, _LogFileLsnSpace, SizeToMap, FirstSegmentSize);
    }

private:
    KSharedPtr<RvdLogManagerImp>    _LogManager;
    KGuid                           _DiskId;
    RvdLogId                        _LogId;
    std::wstring                    _FullyQualifiedLogName;
    std::uint32_t                           _CreationFlags;
    bool _IsLogFailed;
    RvdLogConfig                    _Config;
    KAsyncEvent*                    _ShutdownEvent;
    wchar_t                           _LogType[RvdLogManager::AsyncCreateLog::MaxLogTypeLength];

    KAsyncLock                      _CreateOpenDeleteGate;      // Used to serialize all log open/close/del ops
    bool _IsOpen;
        KBlockDevice::SPtr                  _BlockDevice;               // must be !nullptr if _IsOpen
        std::uint32_t                               _LogSignature[RvdDiskLogConstants::SignatureULongs];
        alignas(8) std::uint64_t      _LogFileSize;
        alignas(8) std::uint64_t      _LogFileLsnSpace;           // total available LSN-space within _LogFileSize
        std::uint64_t                           _LogFileMinFreeSpace;
        std::uint64_t                           _MaxCheckPointLogRecordSize;
        LogStreamDescriptor*                _CheckPointStream;

        KSharedPtr<RvdLogStreamImp::AsyncWriteStream>
                                            _PhysicalCheckPointWriteOp;   // Should only exist iif there is at least 1 user stream opened

    std::mutex                           _ThisLock;      // Protects:
        KNodeList<LogStreamDescriptor>  _Streams;       // BUG, richhas, xxxxx, consider a better data structure aimed at
                                                        //                      1000's of streams per log
                                                        // BUG, richhas, xxxxx, consider using KSharedNodeList
        std::vector<RvdLogStreamInformation> _LogStreamInfoArray;
        std::uint32_t                           _FreeLogStreamInfoCount;
        std::uint32_t                           _LastUsedLogStreamInfoIx;       // Only valid iif _FreeLogStreamInfoCount < MaxNumberOfStreams

    KBuffer::SPtr                       _EmptyBuffer;
    KIoBuffer::SPtr                     _EmptyIoBuffer;

    typedef KAsyncQueue<RvdLogStreamImp::WriteQueueEntry> AsyncWriteStreamQueue;
    typedef KAsyncOrderedGate<RvdLogStreamImp::WriteQueueEntry, RvdLogLsn> AsyncWriteStreamGate;

    KSharedPtr<KQuotaGate>                  _StreamWriteQuotaGate;

    KSharedPtr<AsyncWriteStreamQueue>       _IncomingStreamWriteOpQueue;
    // The following are protected by _IncomingStreamWriteOpQueue:
        alignas(8) std::uint64_t      _LogFileFreeSpace;          // Current available free space in the LOG
        alignas(8) std::uint64_t      _LogFileReservedSpace;      // Current reserve (against free space) in the LOG
        alignas(8) RvdLogLsn          _LowestLsn;                 // All physical space mapped below this may be reclaimed
        alignas(8) RvdLogLsn          _NextLsnToWrite;            // aka HighestLsn; active space = [_LowestLsn, _NextLsnToWrite)
                             std::atomic<std::int32_t>  _IncomingStreamWriteOpQueueRefCount;    // FALSE or > FALSE

    KSharedPtr<AsyncWriteStreamQueue::DequeueOperation> _IncomingStreamWriteDequeueOp;

    KSharedPtr<AsyncWriteStreamGate>        _CompletingStreamWriteLsnOrderedGate;
        // The following is protected by _CompletingStreamWriteLsnOrderedGate:
        alignas(8) RvdLogLsn          _HighestCompletedLsn;       // _HighestCompletedLsn < _NextLsnToWrite
        bool _CompletingStreamWriteLsnOrderedGateDispatched;

    KAsyncContextBase::CompletionCallback   _CompletingStreamWriteLsnOrderedGateCallback;
    KAsyncContextBase::CompletionCallback   _IncomingStreamWriteDequeueCallback;

public:
    // State supporting debugging
    std::atomic<std::int32_t>                           _CountOfOutstandingWrites;
    bool _DebugDisableAutoCheckpointing;
    bool _DebugDisableTruncateCheckpointing;
    bool _DebugDisableAssertOnLogFull;
    bool _DebugDisableHighestCompletedLsnUpdates;
};


//** RvdLogStreamImp::AsyncWriteStream class.
//   This class is used for four different kinds of "writes" (really log mutation):
//      1) Normal user initiated LogStream writes
//      2) Generation of internal writes to the dedicated CheckPoint Stream,
//      3) Writes of logical checkpoint records into a user log stream,
//      4) Log truncation operations
//      5) Log reservations
//
// BUG, richhas, xxxxxx, todo: refactor this class once the QuotaGate
//                             has been put into place.
//
class RvdLogStreamImp::AsyncWriteStream : public RvdLogStream::AsyncWriteContext
{
    friend void ::_delete<AsyncWriteStream>(AsyncWriteStream*);
    ~AsyncWriteStream() override;

public:
    using SPtr = KSharedPtr<AsyncWriteStream>;
    using CSPtr = KSharedPtr<AsyncWriteStream const>;

    //** UserWriteOp specific API
    void
    StartWrite(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartWrite(
        /* [in] */ bool LowPriorityIO,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartReservedWrite(
        /* [in] */ std::uint64_t ReserveToUse,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartReservedWrite(
        /* [in] */ std::uint64_t ReserveToUse,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [out] */ std::uint64_t& LogSize,
        /* [out] */ std::uint64_t& LogSpaceRemaining,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
        StartReservedWrite(
        /* [in] */ bool LowPriorityIO,
        /* [in] */ std::uint64_t ReserveToUse,
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version,
        /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
        /* [in] */ const KIoBuffer::SPtr& IoBuffer,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;


    void
    StartForcedCheckpointWrite(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** TruncateWriteOp specific API
    void
    StartTruncation(
        /* [in] */ bool ForceTruncation,
        /* [in] */ RvdLogLsn LsnTruncationPointForStream,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr& Log,             // This is passed because TruncateWriteOps don't keep
        /* [in][optional] */ KAsyncContextBase *const ParentAsyncContext,       // a sptr ref to its Log while its ts not an active operation.
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** UpdateReservationOp specific API
    void
    StartUpdateReservation(
        /* [in] */ std::int64_t DeltaReserve,                                 // Amount to adjust the current reserve by
        /* [in][optional] */ KAsyncContextBase *const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** Test support methods
    bool
    IoWrappedEOF()
    {
        return _WriteWrappedEOF;
    }

private:
    friend class RvdLogManagerImp::RvdOnDiskLog;
    friend class RvdLogStreamImp;
    friend struct RvdLogStreamImp::WriteQueueEntry;
    friend class AsyncCreateLogStreamContextImp;
    friend class AsyncDeleteLogStreamContextImp;
    friend ktl::StatusCode RvdLogStreamImp::CreateAsyncWriteContext(/* [out] */ RvdLogStream::AsyncWriteContext::SPtr&);

    //*** Extended API to support special write forms
    enum Type
    {
        UserWriteOp,
        LogicalCheckPointWriteOp,
        LogicalCheckPointSegmentWriteOp,
        PhysicalCheckPointWriteOp,
        TruncateWriteOp,
        UpdateReservationOp
    };

    //** UpdateReservationOp specific API
    static ktl::StatusCode CreateUpdateReservationAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogStreamImp& Owner,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    static ktl::StatusCode CreateUpdateReservationAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& LogStreamDescriptor,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    void
    OnStartUpdateReservation();

    ktl::StatusCode
    OnContinueUpdateReservation();

    //** UserWriteOp specific API
    AsyncWriteStream(/* [in] */ RvdLogStreamImp* const Owner);
    AsyncWriteStream(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log, /* [in] */ LogStreamDescriptor& ForStreamDesc);

    void
    UserWriteOpCtorInit(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log);

    //** TruncateWriteOp specific API
    static ktl::StatusCode CreateTruncationAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& ForStreamDesc,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    //** PhysicalCheckPointWriteOp specific API
    static ktl::StatusCode CreateCheckpointStreamAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    AsyncWriteStream(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log);

    void
    PrepareForPhysicalCheckPointWrite(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ RvdLogLsn WriteAt,
        /* [in] */ RvdLogLsn HighestCompletedLsn,
        /* [in] */ RvdLogLsn LastCheckPointStreamLsn,
        /* [in] */ RvdLogLsn PreviousLsnInStream,
        /* [out] */ std::uint64_t& ResultingLsnSpace,
        /* [out] */ RvdLogLsn& HighestLsnGenerated);

    void
    CancelPrepareForPhysicalCheckPointWrite();

    void
    StartPhysicalCheckPointWrite(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** LogicalCheckPointWriteOp specific API
    static ktl::StatusCode CreateCheckpointRecordAsyncWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& ForStreamDesc,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    ktl::StatusCode
    PrepareForCheckPointRecordWrite(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ RvdLogLsn WriteAt,
        /* [in] */ RvdLogLsn HighestCompletedLsn,
        /* [in] */ RvdLogLsn LastCheckPointStreamLsn,
        /* [in] */ RvdLogLsn PreviousLsnInStream,
        /* [out] */ std::uint32_t& ResultingLsnSpace,
        /* [out] */ RvdLogLsn& HighestRecordLsnGenerated);

    void
    CancelPrepareForCheckPointRecordWrite();

    void
    StartCheckPointRecordWrite(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** LogicalCheckPointSegmentWriteOp specific API
    static ktl::StatusCode CreateCheckpointAsyncSegmentWriteContext(
        /* [in] */ KAllocator& Allocator,
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& ForStreamDesc,
        /* [out] */ KSharedPtr<AsyncWriteStream>& Context);

    void
    StartCheckPointRecordSegmentWrite(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ RvdLogLsn WriteAt,
        /* [in] */ KIoBuffer::SPtr BaseIoBuffer,
        /* [in] */ std::uint32_t BaseIoBufferOffset,
        /* [in] */ std::uint32_t SizeToWrite,
        /* [in] */ RvdLogLsn HighestCompletedLsn,
        /* [in] */ RvdLogLsn LastCheckPointStreamLsn,
        /* [in] */ RvdLogLsn PreviousLsnInStream,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

    //** Common imp methods
    AsyncWriteStream(
        /* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log,
        /* [in] */ LogStreamDescriptor& StreamDesc,
        /* [in] */ AsyncWriteStream::Type InstanceType);

    ktl::StatusCode
    CommonCtorInit(/* [in] */ RvdLogManagerImp::RvdOnDiskLog& Log);

    void
    OnStart() override;

    void
    OnCompleted() override;

    void
    DoCommonComplete(/* [in] */ ktl::StatusCode Status);

    void
    RelieveAsyncActivity();

    void
    QuantaAcquiredCompletion(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletingSubOp);

    ktl::StatusCode
    ContinueRecordWrite();

    ktl::StatusCode
    ComputePhysicalWritePlan(
        /* [in] */ KIoBuffer& CompleteRecordBuffer,
        /* [out] */ std::uint64_t& FirstSegmentFileOffset,
        /* [out] */ std::uint64_t& SecondSegmentFileOffset);

    void
    LogFileWriteCompletion(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& CompletingSubOp);

    ktl::StatusCode
    ContinueRecordWriteCompletion();

    void
    CommonRecordWriteCompletion();

    //** AsyncWriteStream::Type specific imp
    //*     UserWriteOp specific
    void
    OnStartUserRecordWrite();

    void
    OnCompletedUserRecordWrite();

    void
    DoUserRecordWriteComplete(/* [in] */ ktl::StatusCode Status);

    void
    OnUserRecordWriteQuantaAcquired();

    ktl::StatusCode
    OnContinueUserRecordWrite();

    ktl::StatusCode
    OnUserRecordWriteCompletion();

    static void
    SubCheckpointWriteCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    ForcedCheckpointWriteCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    //*     TruncateWriteOp specific
    void
    OnStartTruncation();

    void
    OnCompletedTruncation();

    void
    OnTruncationQuantaAcquired();

    void
    DoTruncationComplete(/* [in] */ ktl::StatusCode Status);

    ktl::StatusCode
    OnContinueTruncation();

    void
    TruncateTrimComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    ReleaseTruncateActivity();

    void
    TruncateCheckPointWriteComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    TruncationCompleted();

    //*     LogicalCheckPointWriteOp specific
    void
    OnCheckPointRecordWriteStart();

    void
    DoCheckPointRecordWriteComplete(/* [in] */ ktl::StatusCode Status);

    void
    OnCheckpointSegmentWriteCompletion(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    ScheduleNextSegmentWrite(/* [in] */ AsyncWriteStream& SegWriteOp);

    //*     LogicalCheckPointSegmentWriteOp specific
    void
    OnCheckPointRecordSegmentWriteStart();

    void
    DoCheckPointRecordSegmentWriteComplete(/* [in] */ ktl::StatusCode Status);

    ktl::StatusCode
    OnCheckPointRecordSegmentWriteCompletion();

    //*     PhysicalCheckPointWriteOp specific
    void
    OnStartPhysicalCheckPointWrite();

    void
    DoPhysicalCheckPointWriteComplete(/* [in] */ ktl::StatusCode Status);

    ktl::StatusCode
    OnPhysicalCheckPointWriteCompletion();


    //** Common checkpoint-related imp methods
    ktl::StatusCode
    CommonCheckpointCtorInit();

    void
    CompleteHeaderAndStartWrites(/* [in][out] */ KIoBuffer& FullRecordBuffer, /* [in] */ std::uint32_t FullRecordSize);

private:
    WriteQueueEntry                         _WriteQueueEntry{{}, this};

    KInstrumentedOperation                  _InstrumentedOperation;

    // Common "const" state
    AsyncWriteStream::Type const            _Type;
    KAsyncContextBase::SPtr                 _WriteOp0;              // Two are needed when log wrapping occurs
    KAsyncContextBase::SPtr                 _WriteOp1;
    KIoBuffer::SPtr                         _WorkingIoBuffer0;      // Two are needed when log wrapping occurs
    KIoBuffer::SPtr                         _WorkingIoBuffer1;
    CompletionCallback                      _WriteCompletion;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _Log;                   // The following reference validity is maintained
        LogStreamDescriptor&                _StreamDesc;            // because these are sub-structs of RvdOnDiskLog
        RvdLogStreamInformation&            _StreamInfo;
    KQuotaGate::AcquireContext::SPtr        _QuantaAcquireOp;
    CompletionCallback                      _QuantaAcquiredCompletion;
    std::uint64_t                               _QuantaAcquired;

    // UserWriteOp and UpdateReservationOp specific "const" state:
    RvdLogStreamImp::SPtr                   _OwningStream;  // can be null - used only to keep alive a parent Stream
                                                            // API object - not used for internal delete stream related
                                                            // write ops

    // UserWriteOp specific "const" state:
    RvdAsnIndex* const                      _AsnIndex;      // Protected by _Log
    KIoBuffer::SPtr                         _CombinedUserRecordIoBuffer;
    CompletionCallback                      _SubCheckpointWriteCompletion;
    CompletionCallback                      _ForcedCheckpointWriteCompletion;
    bool _WriteWrappedEOF;

    // Common "const" state for PhysicalCheckPointWriteOp and LogicalCheckPointWriteOp:
    KIoBuffer::SPtr                         _CommonCheckpointRecordIoBuffer;

    // PhysicalCheckPointWriteOp specific "const" state:
    KIoBufferElement::SPtr                  _PhysicalCheckpointRecordBuffer;
        RvdLogPhysicalCheckpointRecord*     _PhysicalCheckpointRecord;

    // LogicalCheckPointWriteOp specific "const" state:
    AsyncWriteStream::SPtr                  _CheckpointSegmentWriteOp0;
    AsyncWriteStream::SPtr                  _CheckpointSegmentWriteOp1;
    bool _IsInputOpQueueSuspended;
    CompletionCallback                      _OnCheckpointSegmentWriteCompletion;


    // LogicalCheckPointSegmentWriteOp specific "const" state:
    KIoBufferView::SPtr                     _SegmentView;

    // TruncateWriteOp specific "const" state:
    AsyncWriteStream::SPtr                  _TruncateCheckPointOp;
    CompletionCallback                      _TruncateCheckPointWriteCompletion;

    CompletionCallback                      _TruncateTrimCompletion;


    // Per operation parameters - UpdateReservationOp:
    std::int64_t                                _ReservationDelta;

    // Per operation parameters - UserWriteOp:
    bool _ForcedCheckpointWrite;
        AsyncWriteStream::SPtr              _DedicatedForcedCheckpointWriteOp;

    RvdLogAsn                               _RecordAsn;
    std::uint64_t                               _Version;
    KBuffer::SPtr                           _MetaDataBuffer;
    KIoBuffer::SPtr                         _IoBuffer;
    std::uint64_t                               _ReserveToUse;
    bool _LowPriorityIO;
    std::uint32_t                                   _WriteSize;
    std::uint64_t*                              _CurrentLogSize;
    std::uint64_t*                              _CurrentLogSpaceRemaining;

    // Per operation parameters - TruncateWriteOp:
    RvdLogLsn                               _LsnTruncationPointForStream;
    bool _ForceTruncation;

    std::uint64_t                               _TrimFrom1;
    std::uint64_t                               _TrimTo1;
    std::uint64_t                               _TrimFrom2;
    std::uint64_t                               _TrimTo2;

    // Per operation parameters - Common to LogicalCheckPointWriteOp, LogicalCheckPointSegmentWriteOp,
    //                            and PhysicalCheckPointWriteOp:
    RvdLogLsn                               _CheckPointHighestCompletedLsn;
    RvdLogLsn                               _CheckPointLastCheckPointStreamLsn;
    RvdLogLsn                               _CheckPointPreviousLsnInStream;

    // Per operation parameters - LogicalCheckPointSegmentWriteOp:
    KIoBuffer::SPtr                         _CheckpointSegmentWriteIoBuffer;
    std::uint32_t                                   _CheckpointSegmentWriteOffset;

    // Common per operation working state
    RvdLogLsn                               _AssignedLsn;
    std::uint32_t                                   _SizeToWrite;
    std::atomic<std::int32_t>                           _AsyncActivitiesLeft;
    std::atomic<std::int32_t>                           _WriteOpFailureCount;

    // UserWriteOp per operation working state
    RvdAsnIndexEntry::SPtr                  _AsnIndexEntry;
    RvdAsnIndexEntry::SavedState            _SavedAsnIndexEntry;
    bool _IsSavedAsnIndexEntryValid;
    bool _TryDeleteAsnIndexEntryOnCompletion;

    // LogicalCheckPointWriteOp per operation working state
    std::uint32_t                                   _SegmentsToWrite;
    std::uint32_t                                   _SegmentsWritten;
    std::uint32_t                                   _NextSegmentToWrite;

public:
    // Test support
    bool _WroteMultiSegmentStreamCheckpoint;

    bool _ForceStreamCheckpoint;

    // TEMP
    std::uint64_t                               _DebugFileWriteOffset0;
    std::uint32_t                                   _DebugFileWriteLength0;
    std::uint64_t                               _DebugFileWriteOffset1;
    std::uint32_t                                   _DebugFileWriteLength1;
};

//** RvdLogStreamImp::AsyncReserveStream imp
class RvdLogStreamImp::AsyncReserveStream : public RvdLogStream::AsyncReservationContext
{
    friend void ::_delete<AsyncReserveStream>(AsyncReserveStream*);
    AsyncReserveStream();
    ~AsyncReserveStream() override;

public:
    using SPtr = KSharedPtr<AsyncReserveStream>;
    using CSPtr = KSharedPtr<AsyncReserveStream const>;

    void
    StartUpdateReservation(
        /* [in] */ std::int64_t Delta,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    AsyncReserveStream(/* [in] */ RvdLogStreamImp& Owner);

private:
    void OnReserveUpdated(/* [in][optional] */ KAsyncContextBase* const Parent, /* [in] */ KAsyncContextBase& SubOp);
    void OnStart() override;

private:
    RvdLogStreamImp::SPtr                   _Owner;
    RvdLogStreamImp::AsyncWriteStream::SPtr _BackingOp;
    std::int64_t                                _Delta;
};


//** AsyncParseLogFilename
class AsyncParseLogFilename : public KAsyncContextBase
{
    friend void ::_delete<AsyncParseLogFilename>(AsyncParseLogFilename*);
    AsyncParseLogFilename();
    ~AsyncParseLogFilename() override;

public:
    using SPtr = KSharedPtr<AsyncParseLogFilename>;
    using CSPtr = KSharedPtr<AsyncParseLogFilename const>;

    static ktl::StatusCode
    Create(
        /* [in] */ std::uint32_t AllocationTag,
        /* [in] */ KAllocator& Allocator,
        /* [out] */ AsyncParseLogFilename::SPtr& Result);

    void
    StartParseFilename(
        /* [in] */ std::wstring_view Filename,
        /* [out] */ KGuid& DiskId,
        /* [out] */ RvdLogId& LogId,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

private:
    void OnStart() override;
    void OnCompleted() override;

    void
    OnStartContinue();

    void
    OnLogFileAliasOpenComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    void
    OnLogFileHeaderReadComplete(
        /* [in][optional] */ KAsyncContextBase* const Parent,
        /* [in] */ KAsyncContextBase& CompletingSubOp);

    //
    // Parameters
    //
    std::wstring_view _Filename; // Owned by the parent operation.
    KGuid* _DiskId;
    RvdLogId* _LogId;

    //
    // Work variables
    //
    KBlockFile::SPtr                        _LogFileHandle;
    KIoBuffer::SPtr                         _LogFileHeaderBuffer;
    RvdLogMasterBlock*                      _LogFileHeader;
};
