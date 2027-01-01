/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.AsyncQueryLogId.cpp

    Description:
      RvdLogManager::AsyncQueryLogId implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

#include "InternalKtlLogger.h"

import std;

//** QueryLogId
class RvdLogManagerImp::AsyncQueryLogIdImp : public RvdLogManager::AsyncQueryLogId
{
public:
    AsyncQueryLogIdImp(/* [in] */ RvdLogManagerImp& Owner);

	void
	StartQueryLogId(
		/* [in] */ std::wstring_view FullyQualifiedLogFilePath,
		/* [out] */ RvdLogId& LogId,
		/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
		/* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
	
private:
    ~AsyncQueryLogIdImp();
        
    void
    OnReuse() override;

    void
    OnStart() override;

    void
    ParseFileCompletion(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);
    
    void
    DoComplete(ktl::StatusCode Status);

private:
    RvdLogManagerImp::SPtr                  _LogManager;


    // Per operation state:
    std::wstring                            _FilePath;
    ktl::StatusCode                                _PathStatus = ktl::status::success;
    KGuid                                   _DiskId;
    RvdLogId*                               _LogId;
};        

ktl::StatusCode
RvdLogManagerImp::CreateAsyncQueryLogIdContext(/* [out] */ AsyncQueryLogId::SPtr& Context)
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncQueryLogIdImp(*this);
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

RvdLogManagerImp::AsyncQueryLogId::AsyncQueryLogId()
{
}

RvdLogManagerImp::AsyncQueryLogId::~AsyncQueryLogId()
{
}

RvdLogManagerImp::AsyncQueryLogIdImp::AsyncQueryLogIdImp(/* [in] */ RvdLogManagerImp& Owner)
    :   _LogManager(&Owner)
{
}

RvdLogManagerImp::AsyncQueryLogIdImp::~AsyncQueryLogIdImp()
{
}

//* Open a log file via a FQ path and name
void
RvdLogManagerImp::AsyncQueryLogIdImp::StartQueryLogId(
    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
    /* [out] */ RvdLogId& LogId,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _PathStatus = ktl::log::copy_path(FullyQualifiedLogFilePath, _FilePath);
    _LogId = &LogId;

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncQueryLogIdImp::OnReuse()
{
    _FilePath.clear();
    _PathStatus = ktl::status::success;
}

void
RvdLogManagerImp::AsyncQueryLogIdImp::DoComplete(ktl::StatusCode Status)
{
    _LogManager->ReleaseActivity();     // Tell hosting log manager we are done with it
                                        // See OnStart()
    Complete(Status);
}

// Continued from RvdLogManagerImp::AsyncQueryLogIdImp::StartQueryLogId()
void
RvdLogManagerImp::AsyncQueryLogIdImp::OnStart()
//
// Continuation from StartQueryLogId
{
    ktl::StatusCode status;
    AsyncParseLogFilename::SPtr parseAsync;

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
	
    status = _PathStatus;
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    status = AsyncParseLogFilename::Create(GetThisAllocationTag(), GetThisAllocator(), parseAsync);
    if (! ktl::status::succeeded(status))
    {
        KTraceFailedAsyncRequest(status, this, 0, 0);
        DoComplete(status);
        return;
    }

    KAsyncContextBase::CompletionCallback completion(this, &RvdLogManagerImp::AsyncQueryLogIdImp::ParseFileCompletion);
    parseAsync->StartParseFilename(_FilePath,
                                   _DiskId,
                                   *_LogId,
                                   this,
                                   completion);
    // Continued at ParseFileCompletion
}

void
RvdLogManagerImp::AsyncQueryLogIdImp::ParseFileCompletion(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
{
    // Continued from OnStartOpenByPath
    static_cast<void>(Parent);

    ktl::StatusCode status;

    status = CompletingSubOp.Status();

	DoComplete(status);
}

