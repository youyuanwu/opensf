/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.AsyncDeleteLog.cpp

    Description:
      RvdLogManager::AsyncDeleteLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

#include "InternalKtlLogger.h"

import std;

//** DeleteLog
class RvdLogManagerImp::AsyncDeleteLogImp : public RvdLogManager::AsyncDeleteLog
{
public:
    AsyncDeleteLogImp(RvdLogManagerImp* Owner);

    void
    StartDeleteLog(
        /* [in] */ const KGuid& DiskId,
        /* [in] */ const RvdLogId& LogId,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;
	
    void
    StartDeleteLog(
        /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    ~AsyncDeleteLogImp();

private:
    void
    DeleteCompletionCallback(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);    

    void
    OnStart() override;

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
    bool _DoingDeleteByName;
    KGuid                                   _DiskId;
    RvdLogId                                _LogId;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _OnDiskLog;
};

ktl::StatusCode
RvdLogManagerImp::CreateAsyncDeleteLogContext(/* [out] */ AsyncDeleteLog::SPtr& Context)
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncDeleteLogImp(this);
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

RvdLogManagerImp::AsyncDeleteLog::AsyncDeleteLog()
{
}

RvdLogManagerImp::AsyncDeleteLog::~AsyncDeleteLog()
{
}

RvdLogManagerImp::AsyncDeleteLogImp::AsyncDeleteLogImp(RvdLogManagerImp* Owner)
    :   _LogManager(Owner)
{
}

RvdLogManagerImp::AsyncDeleteLogImp::~AsyncDeleteLogImp()
{
}

void
RvdLogManagerImp::AsyncDeleteLogImp::StartDeleteLog(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ RvdLogId const& LogId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _DoingDeleteByName = false;
    _FilePath.clear();

    _DiskId = DiskId;
    _LogId = LogId;
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncDeleteLogImp::StartDeleteLog(
    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _DoingDeleteByName = true;

    _PathStatus = ktl::log::copy_path(FullyQualifiedLogFilePath, _FilePath);
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}


void
RvdLogManagerImp::AsyncDeleteLogImp::DoComplete(ktl::StatusCode Status)
{
    _LogManager->ReleaseActivity();     // Tell hosting log manager we are done with it
                                        // See OnStart()
    _OnDiskLog.Reset();
    Complete(Status);
}

void
RvdLogManagerImp::AsyncDeleteLogImp::OnStart()
//
// Continuation from StartOpenLog
{
    ktl::StatusCode           status = ktl::status::success;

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

    if (_DoingDeleteByName)
    {
        status = _PathStatus;
        if (!ktl::status::succeeded(status))
        {
            KTraceFailedAsyncRequest(status, this, 0, 0);
            DoComplete(status);
            return;
        }

        AsyncParseLogFilename::SPtr parseAsync;

        status = AsyncParseLogFilename::Create(GetThisAllocationTag(), GetThisAllocator(), parseAsync);
        if (! ktl::status::succeeded(status))
        {
            KTraceOutOfMemory(0, status, 0, 0, 0);
            DoComplete(status);
            return;
        }

        KAsyncContextBase::CompletionCallback completion(this, &RvdLogManagerImp::AsyncDeleteLogImp::ParseFileCompletion);
        parseAsync->StartParseFilename(_FilePath,
                                       _DiskId,
                                       _LogId,
                                       this,
                                       completion);
        return;
        // Continued at ParseFileCompletion
    }
	
    OnStartContinue();
    // Continued at OnStartContinue
}

void
RvdLogManagerImp::AsyncDeleteLogImp::ParseFileCompletion(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
{
    // Continued from OnStart
    static_cast<void>(Parent);

    ktl::StatusCode status;

    status = CompletingSubOp.Status();
    if (!ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    OnStartContinue();

    // Continued at OnStartContinue
}

void
RvdLogManagerImp::AsyncDeleteLogImp::OnStartContinue()
{
    // continued from OnStart(), ParseFileCompletion
    ktl::StatusCode status;
    RvdOnDiskLog::SPtr logObject;

    status = _LogManager->FindOrCreateLog(false, _DiskId, _LogId, _FilePath, logObject);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    // Delete the log asynchronously.
    RvdLogManagerImp::RvdOnDiskLog::AsyncDeleteLog::SPtr deleteContext;
    status = logObject->CreateAsyncDeleteLog(deleteContext);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    // We are going to start the async delete - pass along the constructed RvdOnDiskLog sptr
    _OnDiskLog = std::move(logObject);

    KAsyncContextBase::CompletionCallback callback;
    callback.Bind(this, &AsyncDeleteLogImp::DeleteCompletionCallback);

    deleteContext->StartDelete(this, callback);
}

void
RvdLogManagerImp::AsyncDeleteLogImp::DeleteCompletionCallback(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
{
    static_cast<void>(Parent);
    
    DoComplete(CompletingSubOp.Status());
}

