/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLog.AsyncDeleteLog.cpp

    Description:
      RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

#include "InternalKtlLogger.h"


//** Delete Implementation
NTSTATUS
RvdLogManagerImp::RvdOnDiskLog::CreateAsyncDeleteLog(AsyncDeleteLog::SPtr& Context)
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncDeleteLog(this);
    if (!Context)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS status = Context->Status();
    if (!NT_SUCCESS(status))
    {
        Context.Reset();
    }
    return status;    
}

RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::AsyncDeleteLog(
    RvdLogManagerImp::RvdOnDiskLog::SPtr Owner)
    :   _Owner(std::move(Owner))
{
}

RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::~AsyncDeleteLog()
{
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::StartDelete(
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr)
{
    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::OnStart()
//
// Continued from StartMount()
{
	KDbgCheckpointWDataInformational((KActivityId)_Owner->_LogId.Get().Data1, "AsyncDeleteLog Start", STATUS_SUCCESS,
		(std::uint64_t)0,
		(std::uint64_t)this,
		(std::uint64_t)0,
		(std::uint64_t)0);
	
    AcquireLock(
        _Owner->_CreateOpenDeleteGate, 
        LockAcquiredCallback(this, &AsyncDeleteLog::GateAcquireComplete));
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::DoComplete(NTSTATUS Status)
{
	KDbgCheckpointWDataInformational((KActivityId)_Owner->_LogId.Get().Data1, "AsyncDeleteLog Complete", STATUS_SUCCESS,
		(std::uint64_t)0,
		(std::uint64_t)this,
		(std::uint64_t)0,
		(std::uint64_t)0);
	
    ReleaseLock(_Owner->_CreateOpenDeleteGate);
    Complete(Status);
}

void
RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::GateAcquireComplete(
    std::uint8_t IsAcquired,
    KAsyncLock& LockAttempted)
//
// Continues from OnStart()
{
    static_cast<void>(LockAttempted);
    
    NTSTATUS status;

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
        DoComplete(STATUS_SHARING_VIOLATION);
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
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
//
// Continues from GateAcquireComplete()
{
    static_cast<void>(Parent);
    
    KAssert(!_Owner->_IsOpen);
    KAssert(!_Owner->_BlockDevice);
    DoComplete(CompletingSubOp.Status());
}
