/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.AsyncEnumerateLogs.cpp

    Description:
      RvdLogManager::AsyncEnumerateLogs implementation.

--*/

#include "InternalKtlLogger.h"


//** EnumerateLogs
class RvdLogManagerImp::AsyncEnumerateLogsImp : public RvdLogManager::AsyncEnumerateLogs
{
public:
    AsyncEnumerateLogsImp(RvdLogManagerImp* Owner);

    void
    StartEnumerateLogs(
        /* [in] */ const KGuid& DiskId,
        /* [out] */ KArray<RvdLogId>& LogIdArray,
        /* [in] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

private:
    void
    DoComplete(ktl::StatusCode Status);

    void
    OnStart();

    void
    EnumCompletionCallback(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);
    
private:
    RvdLogManagerImp::SPtr      _LogManager;

    // Per operation state
    KArray<RvdLogId>*           _LogIdArray;
    KVolumeNamespace::NameArray _NameArray;
};

ktl::StatusCode
RvdLogManagerImp::CreateAsyncEnumerateLogsContext(/* [out] */ AsyncEnumerateLogs::SPtr& Context)
//
// Public Factory
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncEnumerateLogsImp(this);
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

RvdLogManager::AsyncEnumerateLogs::AsyncEnumerateLogs()
{
}

RvdLogManager::AsyncEnumerateLogs::~AsyncEnumerateLogs()
{
}

RvdLogManagerImp::AsyncEnumerateLogsImp::AsyncEnumerateLogsImp(RvdLogManagerImp* Owner)
    : _LogManager(Owner)
{
}

void
RvdLogManagerImp::AsyncEnumerateLogsImp::StartEnumerateLogs(
    /* [in] */ const KGuid& DiskId,
    /* [out] */ KArray<RvdLogId>& LogIdArray,
    /* [in] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    static_cast<void>(DiskId);
    _LogIdArray = &LogIdArray;

    LogIdArray.Clear();
    _NameArray.clear();

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncEnumerateLogsImp::DoComplete(ktl::StatusCode Status)
{
    _LogManager->ReleaseActivity();     // Tell hosting log manager we are done with it
                                        // See OnStart()
    _LogIdArray = nullptr;
    Complete(Status);
}

void
RvdLogManagerImp::AsyncEnumerateLogsImp::OnStart()
//
// Continued from StartEnumerateLogs()
{
    // Acquire an activity slot (if possible) - keeps _LogManager from
    // completing if successful - otherwise there's a shutdown condition occuring
    // in the _LogManager.
    if (!_LogManager->TryAcquireActivity())
    {
        Complete(K_STATUS_SHUTDOWN_PENDING);
        return;
    }
    // NOTE: Beyond this point all completion is done thru DoComplete() to
    //       Release the acquired activity slot for this operation.

    auto status = KVolumeNamespace::QueryFiles(
        &RvdDiskLogConstants::DirectoryName(),
        _NameArray,
        GetThisAllocator(),
        KAsyncContextBase::CompletionCallback(this, &AsyncEnumerateLogsImp::EnumCompletionCallback),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        DoComplete(status);
    }
}

void
RvdLogManagerImp::AsyncEnumerateLogsImp::EnumCompletionCallback(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
//
// Continuation from OnStart()
{
    static_cast<void>(Parent);

    ktl::StatusCode status = CompletingSubOp.Status();
    if (ktl::status::succeeded(status))
    {
        for (const auto& name : _NameArray)
        {
            KGuid logGuid;
            if (!RvdDiskLogConstants::IsValidLogFileName(name, logGuid))
            {
                continue;
            }

            status = _LogIdArray->Append(RvdLogId(logGuid));
            if (!ktl::status::succeeded(status))
            {
                _LogIdArray->Clear();
                break;
            }
        }
    }

    DoComplete(status);
}
