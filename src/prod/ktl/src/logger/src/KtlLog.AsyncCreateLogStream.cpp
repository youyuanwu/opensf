/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.AsyncCreateLogStream.cpp

    Description:
      RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLogStreamContext implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;

//** AsyncCreateLogStreamContext Implementation
class AsyncCreateLogStreamContextImp : public RvdLog::AsyncCreateLogStreamContext
{
    friend void ::_delete<AsyncCreateLogStreamContextImp>(AsyncCreateLogStreamContextImp*);
    ~AsyncCreateLogStreamContextImp() override;

public:
    using SPtr = KSharedPtr<AsyncCreateLogStreamContextImp>;
    using CSPtr = KSharedPtr<AsyncCreateLogStreamContextImp const>;

    void
    StartCreateLogStream(
        /* [in] */ const RvdLogStreamId& LogStreamId,
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [out] */ RvdLogStream::SPtr& LogStream,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    AsyncCreateLogStreamContextImp(RvdLogManagerImp::RvdOnDiskLog* const Log);

private:
    void
    OnStart() override;

    void
    DoComplete(ktl::StatusCode Status);

    void
    GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& Lock);

    void
    FinishStreamCreate();

    void
    RevertStreamCreate(ktl::StatusCode Status);

    void
    CheckpointWriteCompletion(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    ContinueAfterStreamUse();

private:
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _Log;
    RvdLogStreamImp::AsyncWriteStream::SPtr _CheckpointWriteOp;
    ktl::StatusCode                                _CheckpointWriteOpStatus;

    // Per operation state:
    RvdLogStreamId                          _LogStreamId;
    RvdLogStreamType                        _LogStreamType;
    RvdLogStream::SPtr*                     _ResultLogStream;
    RvdLogStreamImp::SPtr                   _LogStream;
    LogStreamDescriptor*                    _StreamInfoPtr;
};

ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Result)
{
    Result = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncCreateLogStreamContextImp(this);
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

AsyncCreateLogStreamContextImp::AsyncCreateLogStreamContextImp(
    RvdLogManagerImp::RvdOnDiskLog* const Log)
    :   _Log(Log)
{
}

AsyncCreateLogStreamContextImp::~AsyncCreateLogStreamContextImp()
{
}

void
AsyncCreateLogStreamContextImp::StartCreateLogStream(
    /* [in] */ const RvdLogStreamId& LogStreamId,
    /* [in] */ const RvdLogStreamType& LogStreamType,
    /* [out] */ RvdLogStream::SPtr& LogStream,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _LogStreamId = LogStreamId;
    _LogStreamType = LogStreamType;
    _ResultLogStream = &LogStream;

    Start(ParentAsyncContext, CallbackPtr);
}

void
AsyncCreateLogStreamContextImp::DoComplete(ktl::StatusCode Status)
{
    ReleaseLock(_StreamInfoPtr->OpenCloseDeleteLock);

    _StreamInfoPtr = nullptr;       // Not valid after _LogStream.Reset
    _LogStream.Reset();
    _CheckpointWriteOp.Reset();

    Complete(Status);
}

void
AsyncCreateLogStreamContextImp::OnStart()
//
// Continued from StartCreateLogStream
{
    if ((_LogStreamId == RvdDiskLogConstants::CheckpointStreamId()) ||
        (_LogStreamType == RvdDiskLogConstants::CheckpointStreamType()))
    {
        // Disallow use of reserved streams
        Complete(ktl::status::object_name_collision);
        return;
    }

    ktl::StatusCode status = _Log->FindOrCreateStream(true, _LogStreamId, _LogStreamType, _LogStream, _StreamInfoPtr);
    if (!ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    // At this point access to _LogStream is guaranteed - take a lock and check for
    // _State == Opened/Deleted on the other side of the acquire
    AcquireLock(
        _StreamInfoPtr->OpenCloseDeleteLock,
        KAsyncContextBase::LockAcquiredCallback(this, &AsyncCreateLogStreamContextImp::GateAcquireComplete));

    // Continued @GateAcquireComplete
}

void
AsyncCreateLogStreamContextImp::GateAcquireComplete(std::uint8_t IsAcquired, KAsyncLock& Lock)
{
   static_cast<void>(Lock);

    if (!IsAcquired)
    {
        AcquireLock(
            _StreamInfoPtr->OpenCloseDeleteLock,
            KAsyncContextBase::LockAcquiredCallback(this, &AsyncCreateLogStreamContextImp::GateAcquireComplete));

        return;
    }

    // CreateOpenDeleteGate has been acquired - we may have lost the race to do the create however
    if (_StreamInfoPtr->State == LogStreamDescriptor::OpenState::Opened)
    {
        // Lost the race - already exists
        DoComplete(ktl::status::object_name_collision);
        return;
    }

    if (_StreamInfoPtr->State == LogStreamDescriptor::OpenState::Deleting)
    {
        // Lost the race - deleted from under us
        DoComplete(ktl::status::delete_pending);
        return;
    }

    // We can continue with the creation of the stream
    ktl::DebugAssert([&] { return _StreamInfoPtr->State == LogStreamDescriptor::OpenState::Closed; });
    _StreamInfoPtr->State = LogStreamDescriptor::OpenState::Opened;

    if (_LogStreamId != RvdDiskLogConstants::CheckpointStreamId())
    {
        _CheckpointWriteOp = new (KTL_TAG_LOGGER, GetThisAllocator()) RvdLogStreamImp::AsyncWriteStream(_LogStream.RawPtr());
        if (!_CheckpointWriteOp)
        {
            RevertStreamCreate(ktl::status::insufficient_resources);
            return;
        }

        ktl::StatusCode status = _CheckpointWriteOp->Status();
        if (!ktl::status::succeeded(status))
        {
            RevertStreamCreate(status);
            return;
        }

        // Cause a write of a checkpoint record to record this created stream if not creating the cp stream itself
        _CheckpointWriteOp->StartForcedCheckpointWrite(
            this,
            KAsyncContextBase::CompletionCallback(this, &AsyncCreateLogStreamContextImp::CheckpointWriteCompletion));

        // Continued @ CheckpointWriteCompletion()
        return;
    }

    FinishStreamCreate();
    // Continued @ FinishStreamCreate();
}

void
AsyncCreateLogStreamContextImp::CheckpointWriteCompletion(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
//  Continued from GateAcquireComplete()
{
   static_cast<void>(Parent);

    ktl::StatusCode status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        // BUG, richhas, xxxxx, ADD TRACE: write of cp record during failed!!!

        // The write of the CP record failed, cause deletion of the partially created stream
        RevertStreamCreate(status);
        return;
    }

    FinishStreamCreate();
    // Continued @ FinishStreamCreate();
}

void
AsyncCreateLogStreamContextImp::FinishStreamCreate()
//  Continued from CheckpointWriteCompletion() or GateAcquireComplete()
{
    _ResultLogStream->Attach(_LogStream.Detach());
    DoComplete(ktl::status::success);
}

void
AsyncCreateLogStreamContextImp::RevertStreamCreate(ktl::StatusCode Status)
{
    _CheckpointWriteOpStatus = Status;
    _StreamInfoPtr->State = LogStreamDescriptor::OpenState::Deleting;

    // Cause this op to continue @ ContinueAfterStreamUse at time of the underlying _LogStream dtor
    _LogStream->SetStreamDestructionCallback(
        RvdLogStreamImp::StreamDestructionCallback(this, &AsyncCreateLogStreamContextImp::ContinueAfterStreamUse));

    this->AddRef();     // #1 Hold a reference on this object for LogStreamImp::SetStreamDestructionCallback()

    // let other del/open/create ops come in - they will see delete occuring and will reject in error
    ReleaseLock(_StreamInfoPtr->OpenCloseDeleteLock);
    // NOTE: Only raw Complete s/b called beyond this point.

    // Allow *_LogStream to destruct - will continue in this instance @ContinueAfterStreamUse at dtor time
    // by that LogStream instance.
    _LogStream.Reset();
	_CheckpointWriteOp.Reset();

    // Continued @ContinueAfterStreamUse
}

void
AsyncCreateLogStreamContextImp::ContinueAfterStreamUse()
//
// Continued from RevertStreamCreate() - can be called by the RvdLogStreamImp::dtor
{
    _Log->FinishDeleteStream(_StreamInfoPtr);
    _StreamInfoPtr = nullptr;

    Complete(_CheckpointWriteOpStatus);
    this->Release();    // Undo #1 above
}
