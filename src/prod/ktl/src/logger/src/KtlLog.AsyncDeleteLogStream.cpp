/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.AsyncDeleteLogStream.cpp

    Description:
      RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLogStreamContext implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;

//** AsyncDeleteLogStreamContext Implementation
class AsyncDeleteLogStreamContextImp : public RvdLog::AsyncDeleteLogStreamContext
{
    friend void ::_delete<AsyncDeleteLogStreamContextImp>(AsyncDeleteLogStreamContextImp*);
    ~AsyncDeleteLogStreamContextImp() override;

public:
    using SPtr = KSharedPtr<AsyncDeleteLogStreamContextImp>;
    using CSPtr = KSharedPtr<AsyncDeleteLogStreamContextImp const>;

    void
    StartDeleteLogStream(
        /* [in] */ const RvdLogStreamId& LogStreamId,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    AsyncDeleteLogStreamContextImp(RvdLogManagerImp::RvdOnDiskLog* const Log);

private:
    void
    OnStart() override;

    void
    DoComplete(ktl::StatusCode Status);

    void
    GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& LockAttempted);

    void
    CheckpointWriteCompletion(KAsyncContextBase* const Parent, KAsyncContextBase& CompletingSubOp);

    void
    FinishStreamDelete();

    void
    ContinueAfterStreamUse();

private:
    KSharedPtr<RvdLogManagerImp::RvdOnDiskLog>  _Log;

    // Per operation state:
    RvdLogStreamImp::AsyncWriteStream::SPtr     _TruncateAndCheckpointOp;
    RvdLogStreamId                              _LogStreamId;
    KSharedPtr<RvdLogStreamImp>                 _LogStream;
    LogStreamDescriptor*                        _LogStreamInfoPtr;
    RvdLogStreamType                            _SavedStreamType;           // Used to back out a failed delete
};  


ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Result)
{
    Result = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncDeleteLogStreamContextImp(this);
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

AsyncDeleteLogStreamContextImp::AsyncDeleteLogStreamContextImp(RvdLogManagerImp::RvdOnDiskLog* const Log)
    : _Log(Log)
{
}

AsyncDeleteLogStreamContextImp::~AsyncDeleteLogStreamContextImp()
{
}

void
AsyncDeleteLogStreamContextImp::StartDeleteLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;
    Start(ParentAsyncContext, CallbackPtr);
}

void
AsyncDeleteLogStreamContextImp::OnStart()
//
// Continued from StartDeleteLogStream
{
    if (_LogStreamId == RvdDiskLogConstants::CheckpointStreamId())
    {
        Complete(ktl::status::not_found);
        return;
    }

    ktl::StatusCode status = _Log->StartDeleteStream(_LogStreamId, _LogStream, _LogStreamInfoPtr);
    if (!ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    KDbgCheckpointWDataInformational(GetActivityId(),
                                     "DeleteStream Start", status,
                                     (std::uint64_t)_LogStreamId.Get().Data1,
                                     (std::uint64_t)_LogStream,
                                     (std::uint64_t)_LogStreamInfoPtr,
                                     (std::uint64_t)0);
    
    // NOTE: _LogStream may or may not reference a current RvdLogStreamImp depending if there is an "open" stream 
    //       object in use by the application when StartDeleteStream() was called above. If once does not exist, the 
    //       deletion will be done in any case. If one exists, this deletion op will schedule a callback 
    //       (ContinueAfterStreamUse) after the app releases its ref to that stream - this is not a typical use case.
    //       If _LogStream null, _LogStreamInfoPtr->State == LogStreamDescriptor::OpenState::Deleting) by 
    //       StartDeleteStream().

    // At this point access to *_LogStreamInfoPtr is guaranteed - take an async 
    // lock and check for proper _OpenStatus state on the other side of the acquire
    ktl::DebugAssert([&] { return _LogStreamInfoPtr != nullptr; });
    AcquireLock(
        _LogStreamInfoPtr->OpenCloseDeleteLock, 
        KAsyncContextBase::LockAcquiredCallback(this, &AsyncDeleteLogStreamContextImp::GateAcquireComplete));

    // Continued @GateAcquireComplete
}

void
AsyncDeleteLogStreamContextImp::DoComplete(ktl::StatusCode Status)
{
    ReleaseLock(_LogStreamInfoPtr->OpenCloseDeleteLock);        // let next open/create/delete op in

    _LogStreamInfoPtr = nullptr;
    _LogStream.Reset();
    _TruncateAndCheckpointOp.Reset();

    KDbgCheckpointWDataInformational(GetActivityId(),
        "DeleteStream Completed", Status,
        (std::uint64_t)_LogStreamId.Get().Data1,
        (std::uint64_t)_LogStream,
        (std::uint64_t)_LogStreamInfoPtr,
        (std::uint64_t)0);
    
    Complete(Status);
}

void
AsyncDeleteLogStreamContextImp::GateAcquireComplete(
    std::uint8_t IsAcquired,
    KAsyncLock& LockAttempted)
//  Continued from OnStart()
{
    static_cast<void>(LockAttempted);

    if (!IsAcquired)
    {
        AcquireLock(
            _LogStreamInfoPtr->OpenCloseDeleteLock, 
            KAsyncContextBase::LockAcquiredCallback(this, &AsyncDeleteLogStreamContextImp::GateAcquireComplete));

        return;
    }

    // *_LogStreamInfoPtr->CreateOpenDeleteGate has been acquired - we may have lost the race to do the delete however
    if ((_LogStream != nullptr) && (_LogStreamInfoPtr->State == LogStreamDescriptor::OpenState::Deleting))
    {
        // Lost the race - deleted from under us - ok - reject request as delete pending
        DoComplete(ktl::status::delete_pending);
        return;
    }

    ktl::DebugAssert([&] { return (_LogStream == nullptr) || (_LogStreamInfoPtr->State == LogStreamDescriptor::OpenState::Opened); });
    ktl::DebugAssert([&] { return (_LogStream != nullptr) || (_LogStreamInfoPtr->State == LogStreamDescriptor::OpenState::Deleting); });

    ktl::DebugAssert([&] { return _LogStreamId != RvdDiskLogConstants::CheckpointStreamId(); });

    // Trigger a CP write via a truncate to reflect that the stream being deleted - this form of write op is not bound
    // to an RvdLogStreamImp owner.
    ktl::StatusCode            status;
    status = RvdLogStreamImp::AsyncWriteStream::CreateTruncationAsyncWriteContext(
        GetThisAllocator(), 
        *_Log, 
        *_LogStreamInfoPtr, 
        _TruncateAndCheckpointOp);

    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    // Mark as deleting - setting this value is safe because at this point *_LogStreamInfoPtr is being 
    // kept alive by our state and so any other open/close/delete (logical) threads will take the same 
    // path but will block on _LogStreamInfoPtr->OpenCloseDeleteLock until the ReleaseLock below...
    // OR in DoComplete().
    _LogStreamInfoPtr->State = LogStreamDescriptor::OpenState::Deleting;

    // Mark the stream info (on disk in the CP) as not being valid from this point because it's being deleted -
    // (saving away the type to back out failes deletes).
    _SavedStreamType = _LogStreamInfoPtr->Info.LogStreamType;
    _LogStreamInfoPtr->Info.LogStreamType = RvdDiskLogConstants::DeletingStreamType();

    // Cause a write of a checkpoint record to be written this created stream - this is done via a truncate op
    _TruncateAndCheckpointOp->StartTruncation(
        true,                               // This checkpoint must be written
        _LogStreamInfoPtr->Info.NextLsn,
        _Log,
        this,
        KAsyncContextBase::CompletionCallback(this, &AsyncDeleteLogStreamContextImp::CheckpointWriteCompletion));

    // Continued @ CheckpointWriteCompletion()
}

void
AsyncDeleteLogStreamContextImp::CheckpointWriteCompletion(
    KAsyncContextBase* const Parent, 
    KAsyncContextBase& CompletingSubOp)
//  Continued from GateAcquireComplete()
{
    static_cast<void>(Parent);

    ktl::DebugAssert([&] { return &CompletingSubOp == _TruncateAndCheckpointOp.RawPtr(); });
    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        // BUG, richhas, xxxxx, ADD TRACE: write of cp record during failed!!!

        // The write of the CP record failed - undo the delete attempt and report an error
        _LogStreamInfoPtr->Info.LogStreamType = _SavedStreamType;
        if (!_LogStream)
        {
            _LogStreamInfoPtr->State = LogStreamDescriptor::OpenState::Closed;
        }
        else
        {
            _LogStreamInfoPtr->State = LogStreamDescriptor::OpenState::Opened;
        }

        DoComplete(status);
        return;
    }

    FinishStreamDelete();
}

void
AsyncDeleteLogStreamContextImp::FinishStreamDelete()
//  Continued from CheckpointWriteCompletion() or GateAcquireComplete()
{
    if (!_LogStream)
    {
        // There is not an RvdLogStreamImp associated with this operation, can complete this op now.
        ReleaseLock(_LogStreamInfoPtr->OpenCloseDeleteLock);        // let next open/create/delete op in
        _Log->FinishDeleteStream(_LogStreamInfoPtr);
        _LogStreamInfoPtr = nullptr;
        _LogStream.Reset();
        _TruncateAndCheckpointOp.Reset();

        KDbgCheckpointWDataInformational(GetActivityId(),
            "DeleteStream Completed", ktl::status::success,
            (std::uint64_t)_LogStreamId.Get().Data1,
            (std::uint64_t)_LogStream,
            (std::uint64_t)_LogStreamInfoPtr,
            (std::uint64_t)0);
        
        Complete(ktl::status::success);
        return;
    }

    KDbgCheckpointWDataInformational(GetActivityId(),
        "DeleteStream SetDestructionCallback", ktl::status::success,
        (std::uint64_t)_LogStreamId.Get().Data1,
        (std::uint64_t)_LogStream,
        (std::uint64_t)_LogStreamInfoPtr,
        (std::uint64_t)0);
    
    // Cause this op to continue @ ContinueAfterStreamUse() at the time of the underlying _LogStream dtor
    _LogStream->SetStreamDestructionCallback(
        RvdLogStreamImp::StreamDestructionCallback(this, &AsyncDeleteLogStreamContextImp::ContinueAfterStreamUse));

    this->AddRef();     // #1 Hold a reference on this object for LogStreamImp::SetStreamDestructionCallback()

    // let other del/open/create ops come in - they will see delete occuring and will reject in error
    ReleaseLock(_LogStreamInfoPtr->OpenCloseDeleteLock);  

    // NOTE: Only raw Complete s/b called beyond this point.
    
    // Allow *_LogStream to destruct - will continue in this instance @ContinueAfterStreamUse at dtor time 
    // by that LogStream instance.
    _LogStream.Reset();       

    // Continued @ContinueAfterStreamUse
}

void
AsyncDeleteLogStreamContextImp::ContinueAfterStreamUse()
//
// Continued from GateAcquireComplete() - called by the RvdLogStreamImp::dtor
{
    _Log->FinishDeleteStream(_LogStreamInfoPtr);
    _LogStreamInfoPtr = nullptr;
    _TruncateAndCheckpointOp.Reset();

	KDbgCheckpointWDataInformational(GetActivityId(),
		"DeleteStream Completed", ktl::status::success,
		(std::uint64_t)_LogStreamId.Get().Data1,
		(std::uint64_t)_LogStream,
		(std::uint64_t)_LogStreamInfoPtr,
		(std::uint64_t)0);
	
    Complete(ktl::status::success);
    this->Release();    // Undo #1 above in AsyncDeleteLogStreamContextImp::FinishStreamDelete()
}
