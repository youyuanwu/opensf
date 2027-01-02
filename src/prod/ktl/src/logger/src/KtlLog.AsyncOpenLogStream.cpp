/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.AsyncOpenLogStream.cpp

    Description:
      RvdLogManagerImp::RvdOnDiskLog::AsyncOpenLogStreamContext implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;
import opensf.ktl.physical_log.recovery;

//*** AsyncOpenLogStreamContext
class AsyncOpenLogStreamContextImp : public RvdLog::AsyncOpenLogStreamContext
{
    friend void ::_delete<AsyncOpenLogStreamContextImp>(AsyncOpenLogStreamContextImp*);
    ~AsyncOpenLogStreamContextImp() override;

public:
    using SPtr = KSharedPtr<AsyncOpenLogStreamContextImp>;
    using CSPtr = KSharedPtr<AsyncOpenLogStreamContextImp const>;

    
    void
    StartOpenLogStream(
        /* [in] */ const RvdLogStreamId& LogStreamId,
        /* [out] */ RvdLogStream::SPtr& LogStream,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    AsyncOpenLogStreamContextImp(RvdLogManagerImp::RvdOnDiskLog* const Log);

private:
    void
    OnStart() override;

    void
    DoComplete(ktl::StatusCode Status);

    void
    GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& Lock);

    void
    RecoveryComplete(KAsyncContextBase* const Parent, KAsyncContextBase& CompletingSubOp);

private:
    class Recovery;

private:
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _Log;

    // Per operation state:
    RvdLogStreamId                          _LogStreamId;
    RvdLogStream::SPtr*                     _ResultLogStream;
    RvdLogStreamImp::SPtr                   _LogStream;
    LogStreamDescriptor*                    _StreamInfoPtr;
    KSharedPtr<Recovery>                    _RecoveryState;
};


//*** Concreate RvdLogStreamRecovery imp supporting stream open
class AsyncOpenLogStreamContextImp::Recovery : public RvdLogStreamRecovery
{
    friend void ::_delete<Recovery>(Recovery*);
    ~Recovery() override;

public:
    using SPtr = KSharedPtr<Recovery>;
    using CSPtr = KSharedPtr<Recovery const>;

    Recovery(RvdLogManagerImp::RvdOnDiskLog::SPtr Parent)
        :	_Parent(Parent)
    {
    }

private:
    //*** Derivation interface overrides
    ktl::StatusCode
    ValidateUserRecord(
        RvdLogAsn UserRecordAsn,
        std::uint64_t UserRecordAsnVersion,
        void* UserMetadata,
        std::uint32_t UserMetadataSize,
        RvdLogStreamType& LogStreamType,
        KIoBuffer::SPtr& UserIoBuffer) override
    {
       static_cast<void>(UserRecordAsnVersion);
       static_cast<void>(UserRecordAsn);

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

        KDbgErrorWStatus(GetActivityId(), "Registered RvdLogManager::VerificationCallback Missing", ktl::status::not_found);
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

        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(GetActivityId(), logAndStreamId.Get(), Status, LineNumber, 0, 0, 0);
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

        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(GetActivityId(), logAndStreamId.Get(), Status, LineNumber, FileOffset, ReadSize, 0);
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

        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(GetActivityId(), logAndStreamId.Get(), Status, LineNumber, FileOffset, ReadSize, 0);
    }

    void
    LogRecordReaderCreationFailed(ktl::StatusCode Status, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(GetActivityId(), logAndStreamId.Get(), Status, LineNumber, 0, 0, 0);
    }

    void
    RecordReaderFailed(ktl::StatusCode Status, RvdLogLsn ReadAt, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(GetActivityId(), logAndStreamId.Get(), Status, LineNumber, ReadAt.Get(), 0, 0);
    }

    void
    RecordReaderFailed(ktl::StatusCode Status, std::uint64_t ReadAtOffset, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(GetActivityId(), logAndStreamId.Get(), Status, LineNumber, ReadAtOffset, 0, 0);
    }

    void
    UserRecordHeaderFault(RvdLogUserStreamRecordHeader& UserStreamRecordHeader, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), UserStreamRecordHeader.LogStreamId.Get());

        KDbgErrorWData(
            GetActivityId(), 
            logAndStreamId.Get(), 
            K_STATUS_LOG_STRUCTURE_FAULT, 
            LineNumber, 
            UserStreamRecordHeader.Lsn.Get(), 
            0, 
            0);
    }

    void
    InvalidMultiSegmentStreamCheckpointRecord(RvdLogUserStreamRecordHeader& RecordHeader, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(
            GetActivityId(), 
            logAndStreamId.Get(), 
            K_STATUS_LOG_STRUCTURE_FAULT, 
            LineNumber, 
            RecordHeader.Lsn.Get(), 
            RecordHeader.RecordType, 
            RecordHeader.TruncationPoint.Get());
    }

    void
    InvalidStreamIdInValidRecord(RvdLogUserStreamRecordHeader& RecordHeader) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), RecordHeader.LogStreamId.Get());

        KDbgErrorWStatus(GetActivityId(), logAndStreamId.Get(), K_STATUS_LOG_STRUCTURE_FAULT);
    }

    void
    AddLowerLsnRecordIndexEntryFailed(ktl::StatusCode Status, RvdLogUserStreamRecordHeader& RecordHeader, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), RecordHeader.LogStreamId.Get());

        KDbgErrorWData(
            GetActivityId(), 
            logAndStreamId.Get(), 
            Status, 
            LineNumber, 
            RecordHeader.Lsn.Get(), 
            0, 
            0);
    }

    void
    AddAsnRecordIndexEntryFailed(ktl::StatusCode Status, RvdLogAsn RecordAsn, std::uint64_t RecordVersion, std::uint32_t LineNumber) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(
            GetActivityId(), 
            logAndStreamId.Get(), 
            Status, 
            LineNumber, 
            RecordAsn.Get(), 
            RecordVersion, 
            0);
    }

    void
    LsnIndexQueryRecordFailed(ktl::StatusCode Status) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWStatus(GetActivityId(), logAndStreamId.Get(), Status);
    }

    void
    LsnIndexRecordMissing(RvdLogLsn Lsn) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), GetStreamId().Get());

        KDbgErrorWData(
            GetActivityId(), 
            logAndStreamId.Get(), 
            K_STATUS_LOG_STRUCTURE_FAULT, 
            0, 
            Lsn.Get(), 
            0, 
            0);
    }

    void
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
        RvdLogLsn TruncationLsn) override
    {
        RvdLogUtility::AsciiTwinGuid	logAndStreamId(_LogId.Get(), StreamId.Get());
        RvdLogUtility::AsciiGuid        streamTypeId(StreamType.Get());

        KDbgPrintf(
            "AsyncOpenLogStream::ReportLogStreamRecovered: %s: Type: %s\n"
                "\tLSNs: Count: %u; Low: %I64i; High: %I64i; Next: %I64i; HighStrCP: %I64i; Trunc: %I64i;\n"
                "\tASNs: Count: %u; Low: %I64u; High: %I64u; Trunc: %I64u",
            logAndStreamId.Get(),
            streamTypeId.Get(),
            LsnCount,
            LowestLsn.Get(),
            HighestLsn.Get(),
            NextLsn.Get(),
            HighestStreamCheckPoint.Get(),
            TruncationLsn.Get(),
            AsnCount,
            LowestAsn.Get(),
            HighestAsn.Get(),
            TruncationAsn.Get());
    }

private:
    RvdLogManagerImp::RvdOnDiskLog::SPtr	_Parent;
    RvdLogManager::VerificationCallback		_LastVerificationCallback;
    RvdLogStreamType						_LastLogStreamType;
};

AsyncOpenLogStreamContextImp::Recovery::~Recovery()
{
}


//** AsyncOpenLogStreamContext Implementation
ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Result)
{
    Result = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncOpenLogStreamContextImp(this);
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result.Reset();
    }

    return status;    
}

AsyncOpenLogStreamContextImp::AsyncOpenLogStreamContextImp(RvdLogManagerImp::RvdOnDiskLog* const Log)
    : _Log(Log)
{
}

AsyncOpenLogStreamContextImp::~AsyncOpenLogStreamContextImp()
{
}

void
AsyncOpenLogStreamContextImp::StartOpenLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [out] */ RvdLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;
    _ResultLogStream = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

void
AsyncOpenLogStreamContextImp::DoComplete(ktl::StatusCode Status)
{
    ReleaseLock(_StreamInfoPtr->OpenCloseDeleteLock);
    _StreamInfoPtr = nullptr;
    _LogStream.Reset();

    Complete(Status);
}

void
AsyncOpenLogStreamContextImp::OnStart()
//
// Continued from StartOpenLogStream
{
    if (_LogStreamId == RvdDiskLogConstants::CheckpointStreamId()) 
    {
        // Disallow use of reserved streams
        Complete(ktl::status::not_found);
        return;
    }

    ktl::StatusCode status = _Log->FindOrCreateStream(false, _LogStreamId, RvdLogStreamType(), _LogStream, _StreamInfoPtr);
    if (!ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    // NOTE: From this point on: becasue we hold a ref in _LogStream, _StreamInfoPtr will stay valid as long as
    //       we hold that ref

    // At this point access to _LogStream access is guaranteed - take a 
    // lock and check for State == Opened/Deleted on the other side of the acquire
    AcquireLock(
        _StreamInfoPtr->OpenCloseDeleteLock, 
        KAsyncContextBase::LockAcquiredCallback(this, &AsyncOpenLogStreamContextImp::GateAcquireComplete));

    // Continued @GateAcquireComplete
}

void
AsyncOpenLogStreamContextImp::GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& Lock)
{
    static_cast<void>(Lock);

    if (!IsAcquired)
    {
        AcquireLock(
            _StreamInfoPtr->OpenCloseDeleteLock, 
            KAsyncContextBase::LockAcquiredCallback(this, &AsyncOpenLogStreamContextImp::GateAcquireComplete));

        return;
    }

    // CreateOpenDeleteGate has been acquired - we may have lost the race to do the open however
    if (_StreamInfoPtr->State == LogStreamDescriptor::OpenState::Opened)
    {
        // Lost the race to open - we are done (successfully) as we are just a secondary opener
        _ResultLogStream->Attach(_LogStream.Detach());
        DoComplete(ktl::status::success);
        return;
    }

    if (_StreamInfoPtr->State == LogStreamDescriptor::OpenState::Deleting)
    {
        // Lost the race - deleted from under us
        DoComplete(ktl::status::delete_pending);
        return;
    }

    // We can continue with the opening of the stream
    ktl::DebugAssert([&] { return _StreamInfoPtr->State == LogStreamDescriptor::OpenState::Closed; });

    _RecoveryState = new (KTL_TAG_LOGGER, GetThisAllocator()) Recovery(_Log.RawPtr());
    if (_RecoveryState == nullptr)
    {
        DoComplete(ktl::status::insufficient_resources);
        return;
    }

    ktl::StatusCode status = _RecoveryState->Status();
    if (!ktl::status::succeeded(status))
    {
        _RecoveryState.Reset();
        DoComplete(status);
        return;
    }

    _RecoveryState->StartRecovery(
        _Log->_BlockDevice,
        _Log->_Config,
        _Log->_LogId,
        _Log->_LogFileLsnSpace,
        _Log->_LowestLsn,
        _Log->_NextLsnToWrite,
        _Log->_LogSignature,
        _StreamInfoPtr->Info,
        this,
        CompletionCallback(this, &AsyncOpenLogStreamContextImp::RecoveryComplete));

    // Continued @ RecoveryComplete()
}

void
AsyncOpenLogStreamContextImp::RecoveryComplete(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
//
// Continues from GateAcquireComplete()
{
    static_cast<void>(Parent);

    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        // RecoveryComplete() failed
        DoComplete(status);
        return;
    }

    RvdLogStreamInformation	    recoveredInfo;
    RvdAsnIndex*                recoveredAsnIndex;
    RvdLogLsnEntryTracker*      recoveredLsnIndex;
    RvdLogAsn                   truncationPoint;
    RvdLogLsn                   highestCheckPointLsn;

    _RecoveryState->GetRecoveredStreamInformation(
        recoveredInfo, recoveredAsnIndex, recoveredLsnIndex, truncationPoint, highestCheckPointLsn);
    KUniquePtr<RvdLogLsnEntryTracker> lsnIndex(recoveredLsnIndex);
    KUniquePtr<RvdAsnIndex> asnIndex(recoveredAsnIndex);

    ktl::DebugAssert([&] { return _StreamInfoPtr->Info.LogStreamId == recoveredInfo.LogStreamId; });
    ktl::DebugAssert([&] { return _StreamInfoPtr->Info.LogStreamType == recoveredInfo.LogStreamType; });

    _StreamInfoPtr->Info.LowestLsn = recoveredInfo.LowestLsn;
    _StreamInfoPtr->Info.HighestLsn = recoveredInfo.HighestLsn;
    _StreamInfoPtr->Info.NextLsn = recoveredInfo.NextLsn;

    _StreamInfoPtr->TruncationPoint = truncationPoint;
    _StreamInfoPtr->LastCheckPointLsn = highestCheckPointLsn;

    ktl::DebugAssert([&] { return _StreamInfoPtr->LsnTruncationPointForStream.IsNull(); });
    if (recoveredInfo.LowestLsn >= RvdLogLsn::Min())
    {
        _StreamInfoPtr->LsnTruncationPointForStream = recoveredInfo.LowestLsn.Get() - 1;
    }

    status = _StreamInfoPtr->LsnIndex.Load(*lsnIndex, nullptr, &_StreamInfoPtr->HighestLsn);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }
    ktl::DebugAssert([&] {
        return ((_StreamInfoPtr->LsnIndex.QueryNumberOfRecords() == 0) && _StreamInfoPtr->HighestLsn.IsNull()) ||
            (_StreamInfoPtr->HighestLsn == recoveredInfo.HighestLsn);
    });

    status = _StreamInfoPtr->AsnIndex.Load(*asnIndex);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    ktl::DebugAssert([&] { return _StreamInfoPtr->MaxAsnWritten.IsNull(); });
    if (_StreamInfoPtr->AsnIndex.GetNumberOfEntries() > 0)
    {
        _StreamInfoPtr->MaxAsnWritten = _StreamInfoPtr->AsnIndex.UnsafeLast()->GetAsn();
    }

    _StreamInfoPtr->State = LogStreamDescriptor::OpenState::Opened;
    _ResultLogStream->Attach(_LogStream.Detach());
    DoComplete(ktl::status::success);
}
