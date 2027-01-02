/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.AsyncDeleteLog.cpp

    Description:
      RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;
import opensf.ktl.volume;

//** Delete Implementation
ktl::StatusCode
RvdLogManagerImp::RvdOnDiskLog::CreateAsyncDeleteLog(/* [out] */ AsyncDeleteLog::SPtr& Context)
{
    Context = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncDeleteLog(this);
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

RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::AsyncDeleteLog(
    /* [in] */ RvdLogManagerImp::RvdOnDiskLog::SPtr Owner)
    :   _Owner(std::move(Owner))
{
}

RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::~AsyncDeleteLog()
{
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::StartDelete(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::OnStart()
//
// Continued from StartMount()
{
	KDbgCheckpointWDataInformational((KActivityId)_Owner->_LogId.Get().Data1, "AsyncDeleteLog Start", ktl::status::success,
		(std::uint64_t)0,
		(std::uint64_t)this,
		(std::uint64_t)0,
		(std::uint64_t)0);
	
    AcquireLock(
        _Owner->_CreateOpenDeleteGate, 
        LockAcquiredCallback(this, &AsyncDeleteLog::GateAcquireComplete));
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::DoComplete(/* [in] */ ktl::StatusCode Status)
{
	KDbgCheckpointWDataInformational((KActivityId)_Owner->_LogId.Get().Data1, "AsyncDeleteLog Complete", ktl::status::success,
		(std::uint64_t)0,
		(std::uint64_t)this,
		(std::uint64_t)0,
		(std::uint64_t)0);
	
    ReleaseLock(_Owner->_CreateOpenDeleteGate);
    Complete(Status);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::GateAcquireComplete(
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
        AcquireLock(
            _Owner->_CreateOpenDeleteGate, 
            LockAcquiredCallback(this, &AsyncDeleteLog::GateAcquireComplete));

        return;
    }

    if (_Owner->_IsOpen)
    {
        // Underlying RvdLogOnDisk has been opened already - indicate file busy
        DoComplete(ktl::status::sharing_violation);
        return;
    }
 
    // Start the delete process
    status = KVolumeNamespace::DeleteFileOrDirectory(
        _Owner->_FullyQualifiedLogName,
        GetThisAllocator(),
        CompletionCallback(this, &AsyncDeleteLog::LogFileDeleteComplete),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        DoComplete(status);
        return;
    }

    // Continued @ LogFileDeleteComplete()
}
    
void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::LogFileDeleteComplete(
    /* [in][optional] */ KAsyncContextBase* const Parent,
    /* [in] */ KAsyncContextBase& CompletingSubOp)
//
// Continues from GateAcquireComplete()
{
    static_cast<void>(Parent);
    
    ktl::DebugAssert([&] { return !_Owner->_IsOpen; });
    ktl::DebugAssert([&] { return !_Owner->_BlockDevice; });
    DoComplete(CompletingSubOp.Status());
}
