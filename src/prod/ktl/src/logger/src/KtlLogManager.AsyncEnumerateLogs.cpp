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

    VOID
    StartEnumerateLogs(
        __in const KGuid& DiskId,
        __out KArray<RvdLogId>& LogIdArray,
        __in KAsyncContextBase* const ParentAsyncContext,
        __in_opt KAsyncContextBase::CompletionCallback CallbackPtr);

private:
    VOID
    DoComplete(NTSTATUS Status);

    VOID
    OnStart();

    VOID
    EnumCompletionCallback(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);
    
private:
    RvdLogManagerImp::SPtr      _LogManager;

    // Per operation state
    KGuid                       _DiskId;
    KArray<RvdLogId>*           _LogIdArray;
    KWString                    _DirectoryName;
    KVolumeNamespace::NameArray _NameArray;
};

NTSTATUS
RvdLogManagerImp::CreateAsyncEnumerateLogsContext(__out AsyncEnumerateLogs::SPtr& Context)
//
// Public Factory
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncEnumerateLogsImp(this);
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

RvdLogManager::AsyncEnumerateLogs::AsyncEnumerateLogs()
{
}

RvdLogManager::AsyncEnumerateLogs::~AsyncEnumerateLogs()
{
}

RvdLogManagerImp::AsyncEnumerateLogsImp::AsyncEnumerateLogsImp(RvdLogManagerImp* Owner)
    : _LogManager(Owner),
      _NameArray(GetThisAllocator()),
      _DirectoryName(GetThisAllocator())
{
}

VOID
RvdLogManagerImp::AsyncEnumerateLogsImp::StartEnumerateLogs(
    __in const KGuid& DiskId,
    __out KArray<RvdLogId>& LogIdArray,
    __in KAsyncContextBase* const ParentAsyncContext,
    __in_opt KAsyncContextBase::CompletionCallback CallbackPtr)
{
    // BUG, richhas, xxxxx, validate _out params as !IsOnStack()...
    _DiskId = DiskId;
    _LogIdArray = &LogIdArray;

    LogIdArray.Clear();
    _NameArray.Clear();

    Start(ParentAsyncContext, CallbackPtr);
}

VOID
RvdLogManagerImp::AsyncEnumerateLogsImp::DoComplete(NTSTATUS Status)
{
    _LogManager->ReleaseActivity();     // Tell hosting log manager we are done with it
                                        // See OnStart()
    _LogIdArray = nullptr;
    Complete(Status);
}

VOID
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

	NTSTATUS status;
#if !defined(PLATFORM_UNIX)     
    status = KVolumeNamespace::CreateFullyQualifiedRootDirectoryName(
        _DiskId,
        _DirectoryName);
#else
    _DirectoryName = L"";
#endif

    if (!NT_SUCCESS(status))
    {
        DoComplete(status);
        return;
    }

    _DirectoryName += &RvdDiskLogConstants::DirectoryName();
    if (!NT_SUCCESS(_DirectoryName.Status()))
    {
        DoComplete(_DirectoryName.Status());
        return;
    }

    status = KVolumeNamespace::QueryFiles(
        _DirectoryName,
        _NameArray,
        GetThisAllocator(),
        KAsyncContextBase::CompletionCallback(this, &AsyncEnumerateLogsImp::EnumCompletionCallback),
        this);

    if (!K_ASYNC_SUCCESS(status))
    {
        DoComplete(status);
    }
}

VOID
RvdLogManagerImp::AsyncEnumerateLogsImp::EnumCompletionCallback(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
//
// Continuation from OnStart()
{
    UNREFERENCED_PARAMETER(Parent);

    NTSTATUS status = CompletingSubOp.Status();
    if (NT_SUCCESS(status))
    {
        for (ULONG ix = 0; ix < _NameArray.Count(); ix++)
        {
            KStringView name(static_cast<UNICODE_STRING&>(_NameArray[ix]));
            KGuid logGuid;
            if (!RvdDiskLogConstants::IsValidLogFileName(name, logGuid))
            {
                continue;
            }

            status = _LogIdArray->Append(RvdLogId(logGuid));
            if (!NT_SUCCESS(status))
            {
                _LogIdArray->Clear();
                break;
            }
        }
    }

    DoComplete(status);
}
