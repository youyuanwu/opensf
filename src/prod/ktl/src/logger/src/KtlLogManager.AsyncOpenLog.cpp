/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.AsyncOpenLog.cpp

    Description:
      RvdLogManager::AsyncOpenLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

#include "InternalKtlLogger.h"

//** OpenLog
class RvdLogManagerImp::AsyncOpenLogImp : public RvdLogManager::AsyncOpenLog
{
public:
    AsyncOpenLogImp(RvdLogManagerImp* Owner);

    void
    StartOpenLog(
        const KGuid& DiskId,
        const RvdLogId& LogId,
        RvdLog::SPtr& ResultLog,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;
    
    void
    StartOpenLog(
        std::wstring_view FullyQualifiedLogFilePath,
        RvdLog::SPtr& Log,
        KAsyncContextBase* const ParentAsyncContext,
        KAsyncContextBase::CompletionCallback CallbackPtr) override;

private:
    ~AsyncOpenLogImp();
        
    void
    MountCompletionCallback(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    OnReuse();

    void
    OnStart();

    void
    OnStartOpenByPath();

    void
    ParseFileCompletion(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);
    
    void
    OnStartContinue();

    void
    DoComplete(NTSTATUS Status);

private:
    RvdLogManagerImp::SPtr                  _LogManager;


    // Per operation state:
    std::wstring                            _FilePath;
    NTSTATUS                                _PathStatus = STATUS_SUCCESS;
    KGuid                                   _DiskId;
    RvdLogId                                _LogId;
    RvdLog::SPtr*                           _ResultLogPtr;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _OnDiskLog;
};        

NTSTATUS 
RvdLogManagerImp::CreateAsyncOpenLogContext(AsyncOpenLog::SPtr& Context)
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncOpenLogImp(this);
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

RvdLogManagerImp::AsyncOpenLog::AsyncOpenLog()
{
}

RvdLogManagerImp::AsyncOpenLog::~AsyncOpenLog()
{
}

RvdLogManagerImp::AsyncOpenLogImp::AsyncOpenLogImp(RvdLogManagerImp* Owner)
    :   _LogManager(Owner)
{
}

RvdLogManagerImp::AsyncOpenLogImp::~AsyncOpenLogImp()
{
}

void
RvdLogManagerImp::AsyncOpenLogImp::StartOpenLog(
    KGuid const& DiskId,
    RvdLogId const& LogId,
    RvdLog::SPtr& ResultLog,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _DiskId = DiskId;
    _LogId = LogId;
    _ResultLogPtr = &ResultLog;
    ResultLog.Reset();
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}

//* Open a log file via a FQ path and name
void
RvdLogManagerImp::AsyncOpenLogImp::StartOpenLog(
    std::wstring_view FullyQualifiedLogFilePath,
    RvdLog::SPtr& ResultLog,
    KAsyncContextBase* const ParentAsyncContext,
    KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _PathStatus = ktl::log::copy_path(FullyQualifiedLogFilePath, _FilePath);
    _ResultLogPtr = &ResultLog;
    ResultLog.Reset();
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncOpenLogImp::OnReuse()
{
    _FilePath.clear();
    _PathStatus = STATUS_SUCCESS;
}

void
RvdLogManagerImp::AsyncOpenLogImp::DoComplete(NTSTATUS Status)
{
    _LogManager->ReleaseActivity();     // Tell hosting log manager we are done with it
                                        // See OnStart()
    _OnDiskLog.Reset();
    Complete(Status);
}

// Continued from RvdLogManagerImp::AsyncOpenLogImp::StartOpenLog()
void
RvdLogManagerImp::AsyncOpenLogImp::OnStart()
//
// Continuation from StartOpenLog
{
    NTSTATUS status;

    status = _PathStatus;
    if (! NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }

    if (!_FilePath.empty())
    {
        //
        // We are doing an open via filename
        //
        OnStartOpenByPath();
        return;
    }

    OnStartContinue(); 
}

void
RvdLogManagerImp::AsyncOpenLogImp::OnStartOpenByPath()
{
    NTSTATUS status;
    AsyncParseLogFilename::SPtr parseAsync;

    status = AsyncParseLogFilename::Create(GetThisAllocationTag(), GetThisAllocator(), parseAsync);
    if (! NT_SUCCESS(status))
    {
        KTraceOutOfMemory(0, status, 0, 0, 0);
        Complete(status);
        return;
    }

    KAsyncContextBase::CompletionCallback completion(this, &RvdLogManagerImp::AsyncOpenLogImp::ParseFileCompletion);
    parseAsync->StartParseFilename(_FilePath,
                                   _DiskId,
                                   _LogId,
                                   this,
                                   completion);
    // Continued at ParseFileCompletion
}

void
RvdLogManagerImp::AsyncOpenLogImp::ParseFileCompletion(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
{
    // Continued from OnStartOpenByPath
    static_cast<void>(Parent);

    NTSTATUS status;

    status = CompletingSubOp.Status();
    if (!NT_SUCCESS(status))
    {
        Complete(status);
        return;
    }

    OnStartContinue();

    // Continued at OnStartContinue
}

void
RvdLogManagerImp::AsyncOpenLogImp::OnStartContinue()
{
    // Continued from ParseFileCompletion or OnStart

    NTSTATUS status;
    RvdOnDiskLog::SPtr logObject;

    // Acquire an activity slot (if possible) - keeps _LogManager from 
    // completing if successful - otherwise there's a shutdown condition occuring
    // in the _LogManager.
    if (!_LogManager->TryAcquireActivity())
    {
        status = K_STATUS_SHUTDOWN_PENDING;
        KTraceFailedAsyncRequest(status, this, 0, 0);
        Complete(status);
        return;
    }
    // NOTE: Beyond this point all completion is done thru DoComplete() to
    //       Release the acquired activity slot for this operation.


    status = _LogManager->FindOrCreateLog(false, _DiskId, _LogId, _FilePath, logObject);
    if (!NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    // Open the log asynchronously.
    RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::SPtr openContext;
    status = logObject->CreateAsyncMountLog(openContext);
    if (!NT_SUCCESS(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    // We are going to start the async open - pass along the constructed RvdOnDiskLog sptr
    _OnDiskLog = std::move(logObject);

    KAsyncContextBase::CompletionCallback callback;
    callback.Bind(this, &AsyncOpenLogImp::MountCompletionCallback);

    openContext->StartMount(this, callback);
}

void
RvdLogManagerImp::AsyncOpenLogImp::MountCompletionCallback(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
{
    static_cast<void>(Parent);
    
    if (!NT_SUCCESS(CompletingSubOp.Status()))
    {
        DoComplete(CompletingSubOp.Status());
        return;
    }

    (*_ResultLogPtr) = std::move(reinterpret_cast<RvdLog::SPtr&>(_OnDiskLog));       // return resulting sptr to RvdLog
    DoComplete(STATUS_SUCCESS);
}

