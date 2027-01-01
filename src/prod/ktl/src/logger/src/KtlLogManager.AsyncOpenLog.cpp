/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.AsyncOpenLog.cpp

    Description:
      RvdLogManager::AsyncOpenLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

#include "InternalKtlLogger.h"

import std;

//** OpenLog
class RvdLogManagerImp::AsyncOpenLogImp : public RvdLogManager::AsyncOpenLog
{
public:
    AsyncOpenLogImp(RvdLogManagerImp* Owner);

    void
    StartOpenLog(
        /* [in] */ const KGuid& DiskId,
        /* [in] */ const RvdLogId& LogId,
        /* [out] */ RvdLog::SPtr& ResultLog,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;
    
    void
    StartOpenLog(
        /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
        /* [out] */ RvdLog::SPtr& Log,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

private:
    ~AsyncOpenLogImp();
        
    void
    MountCompletionCallback(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

    void
    OnReuse() override;

    void
    OnStart() override;

    void
    OnStartOpenByPath();

    void
    ParseFileCompletion(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);
    
    void
    OnStartContinue();

    void
    DoComplete(ktl::StatusCode Status);

private:
    RvdLogManagerImp::SPtr                  _LogManager;


    // Per operation state:
    std::wstring                            _FilePath;
    ktl::StatusCode                                _PathStatus = ktl::status::success;
    KGuid                                   _DiskId;
    RvdLogId                                _LogId;
    RvdLog::SPtr*                           _ResultLogPtr;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _OnDiskLog;
};        

ktl::StatusCode
RvdLogManagerImp::CreateAsyncOpenLogContext(/* [out] */ AsyncOpenLog::SPtr& Context)
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncOpenLogImp(this);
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
    /* [in] */ KGuid const& DiskId,
    /* [in] */ RvdLogId const& LogId,
    /* [out] */ RvdLog::SPtr& ResultLog,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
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
    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
    /* [out] */ RvdLog::SPtr& ResultLog,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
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
    _PathStatus = ktl::status::success;
}

void
RvdLogManagerImp::AsyncOpenLogImp::DoComplete(ktl::StatusCode Status)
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
    ktl::StatusCode status;

    status = _PathStatus;
    if (! ktl::status::succeeded(status))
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
    ktl::StatusCode status;
    AsyncParseLogFilename::SPtr parseAsync;

    status = AsyncParseLogFilename::Create(GetThisAllocationTag(), GetThisAllocator(), parseAsync);
    if (! ktl::status::succeeded(status))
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

    ktl::StatusCode status;

    status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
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

    ktl::StatusCode status;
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
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    // Open the log asynchronously.
    RvdLogManagerImp::RvdOnDiskLog::AsyncMountLog::SPtr openContext;
    status = logObject->CreateAsyncMountLog(openContext);
    if (!ktl::status::succeeded(status))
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
    
    if (!ktl::status::succeeded(CompletingSubOp.Status()))
    {
        DoComplete(CompletingSubOp.Status());
        return;
    }

    (*_ResultLogPtr) = std::move(reinterpret_cast<RvdLog::SPtr&>(_OnDiskLog));       // return resulting sptr to RvdLog
    DoComplete(ktl::status::success);
}

