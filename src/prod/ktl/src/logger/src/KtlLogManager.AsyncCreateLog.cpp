/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.AsyncCreateLog.cpp

    Description:
      RvdLogManager::AsyncCreateLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

#include "InternalKtlLogger.h"



//** CreateLog
class RvdLogManagerImp::AsyncCreateLogImp : public RvdLogManager::AsyncCreateLog
{
    K_FORCE_SHARED(AsyncCreateLogImp);

public:
    AsyncCreateLogImp(RvdLogManagerImp* Owner);

    VOID
    StartCreateLog(
        __in KGuid const& DiskId,
        __in RvdLogId const& LogId,
        __in std::wstring_view LogType,
        __in LONGLONG LogSize,
        __out RvdLog::SPtr& Result,
        __in_opt KAsyncContextBase* const ParentAsyncContext,
        __in_opt KAsyncContextBase::CompletionCallback CallbackPtr) override;
    
    VOID
    StartCreateLog(
        __in KGuid const& DiskId,
        __in RvdLogId const& LogId,
        __in std::wstring_view LogType,
        __in LONGLONG LogSize,
        __in ULONG MaxAllowedStreams,
        __in ULONG MaxRecordSize,
        __out RvdLog::SPtr& Log,
        __in_opt KAsyncContextBase* const ParentAsyncContext,
        __in_opt KAsyncContextBase::CompletionCallback CallbackPtr) override;

    VOID
    StartCreateLog(
        __in std::wstring_view FullyQualifiedLogFilePath,
        __in RvdLogId const& LogId,
        __in std::wstring_view LogType,
        __in LONGLONG LogSize,
        __in ULONG MaxAllowedStreams,
        __in ULONG MaxRecordSize,
        __out RvdLog::SPtr& Log,
        __in_opt KAsyncContextBase* const ParentAsyncContext,
        __in_opt KAsyncContextBase::CompletionCallback CallbackPtr) override;

    VOID
    StartCreateLog(
        __in KGuid const& DiskId,
        __in RvdLogId const& LogId,
        __in std::wstring_view LogType,
        __in LONGLONG LogSize,
        __in ULONG MaxAllowedStreams,
        __in ULONG MaxRecordSize,
        __in DWORD CreationFlags,
        __out RvdLog::SPtr& Log,
        __in_opt KAsyncContextBase* const ParentAsyncContext,
        __in_opt KAsyncContextBase::CompletionCallback CallbackPtr) override;
    
    VOID
    StartCreateLog(
        __in std::wstring_view FullyQualifiedLogFilePath,
        __in RvdLogId const& LogId,
        __in std::wstring_view LogType,
        __in LONGLONG LogSize,
        __in ULONG MaxAllowedStreams,
        __in ULONG MaxRecordSize,
        __in DWORD CreationFlags,
        __out RvdLog::SPtr& Log,
        __in_opt KAsyncContextBase* const ParentAsyncContext,
        __in_opt KAsyncContextBase::CompletionCallback CallbackPtr) override;

private:
    VOID
    DoComplete(NTSTATUS Status);

    VOID
    OnStart() override;

    VOID
    OnStartContinue();

    VOID
    CreateCompletionCallback(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

private:
    RvdLogManagerImp::SPtr                  _LogManager;
    NTSTATUS                                _StartStatus;

    // Per operation state
    DWORD                                   _CreationFlags;
    RvdLogConfig                            _Config;
    KGuid                                   _DiskId;
    RvdLogId                                _LogId;
    ktl::log::LogType _LogType;
    LONGLONG                                _LogSize;
    std::wstring                            _FilePath;
    RvdLog::SPtr*                           _ResultLogPtr;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _OnDiskLog;
};

NTSTATUS
RvdLogManagerImp::CreateAsyncCreateLogContext(__out AsyncCreateLog::SPtr& Context)
//
// Public Factory
{
    Context = _new(KTL_TAG_LOGGER, GetThisAllocator()) AsyncCreateLogImp(this);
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

RvdLogManager::AsyncCreateLog::AsyncCreateLog()
{
}

RvdLogManager::AsyncCreateLog::~AsyncCreateLog()
{
}

RvdLogManagerImp::AsyncCreateLogImp::AsyncCreateLogImp(RvdLogManagerImp* Owner)
    :   _LogManager(Owner)
{
}

RvdLogManagerImp::AsyncCreateLogImp::~AsyncCreateLogImp()
{
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    __in KGuid const& DiskId,
    __in RvdLogId const& LogId,
    __in std::wstring_view LogType,
    __in LONGLONG LogSize,
    __out RvdLog::SPtr& Result,
    __in_opt KAsyncContextBase* const ParentAsyncContext,
    __in_opt KAsyncContextBase::CompletionCallback CallbackPtr)

{
    StartCreateLog(DiskId, LogId, LogType, LogSize, 0, 0, Result, ParentAsyncContext, CallbackPtr);
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    __in KGuid const& DiskId,
    __in RvdLogId const& LogId,
    __in std::wstring_view LogType,
    __in LONGLONG LogSize,
    __in ULONG MaxAllowedStreams,
    __in ULONG MaxRecordSize,
    __in DWORD CreationFlags,
    __out RvdLog::SPtr& Result,
    __in_opt KAsyncContextBase* const ParentAsyncContext,
    __in_opt KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = STATUS_SUCCESS;

    if (MaxAllowedStreams == 0)
    {
        MaxAllowedStreams = RvdLogConfig::DefaultMaxNumberOfStreams;
    }

    if (MaxRecordSize == 0)
    {
        MaxRecordSize = RvdLogConfig::DefaultMaxRecordSize;
    }

    RvdLogConfig    config(MaxAllowedStreams, MaxRecordSize);

#ifdef ALWAYS_SPARSE_FILES
    CreationFlags |= FlagSparseFile;
#endif
    _Config = config;
    _DiskId = DiskId;
    _LogId = LogId;
    _LogType = ktl::log::log_type(LogType);
    _LogSize = LogSize;
    _CreationFlags = CreationFlags;
    _ResultLogPtr = &Result;
    Result.Reset();
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    __in KGuid const& DiskId,
    __in RvdLogId const& LogId,
    __in std::wstring_view LogType,
    __in LONGLONG LogSize,
    __in ULONG MaxAllowedStreams,
    __in ULONG MaxRecordSize,
    __out RvdLog::SPtr& Result,
    __in_opt KAsyncContextBase* const ParentAsyncContext,
    __in_opt KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = STATUS_SUCCESS;

    if (MaxAllowedStreams == 0)
    {
        MaxAllowedStreams = RvdLogConfig::DefaultMaxNumberOfStreams;
    }

    if (MaxRecordSize == 0)
    {
        MaxRecordSize = RvdLogConfig::DefaultMaxRecordSize;
    }

    RvdLogConfig    config(MaxAllowedStreams, MaxRecordSize);

    DWORD creationFlags = 0;
#ifdef ALWAYS_SPARSE_FILES
    creationFlags |= FlagSparseFile;
#endif
    _CreationFlags = creationFlags;
    _Config = config;
    _DiskId = DiskId;
    _LogId = LogId;
    _LogType = ktl::log::log_type(LogType);
    _LogSize = LogSize;
    _ResultLogPtr = &Result;
    Result.Reset();
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    __in std::wstring_view FullyQualifiedLogFilePath,
    __in RvdLogId const& LogId,
    __in std::wstring_view LogType,
    __in LONGLONG LogSize,
    __in ULONG MaxAllowedStreams,
    __in ULONG MaxRecordSize,
    __out RvdLog::SPtr& Result,
    __in_opt KAsyncContextBase* const ParentAsyncContext,
    __in_opt KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = STATUS_SUCCESS;

    if (MaxAllowedStreams == 0)
    {
        MaxAllowedStreams = RvdLogConfig::DefaultMaxNumberOfStreams;
    }

    if (MaxRecordSize == 0)
    {
        MaxRecordSize = RvdLogConfig::DefaultMaxRecordSize;
    }

    RvdLogConfig    config(MaxAllowedStreams, MaxRecordSize);

    _StartStatus = ktl::log::copy_path(FullyQualifiedLogFilePath, _FilePath);

    DWORD creationFlags = 0;
#ifdef ALWAYS_SPARSE_FILES
    creationFlags |= FlagSparseFile;
#endif
    _CreationFlags = creationFlags;
    _Config = config;
    _LogId = LogId;
    _LogType = ktl::log::log_type(LogType);
    _LogSize = LogSize;
    _ResultLogPtr = &Result;
    Result.Reset();
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    __in std::wstring_view FullyQualifiedLogFilePath,
    __in RvdLogId const& LogId,
    __in std::wstring_view LogType,
    __in LONGLONG LogSize,
    __in ULONG MaxAllowedStreams,
    __in ULONG MaxRecordSize,
    __in DWORD CreationFlags,
    __out RvdLog::SPtr& Result,
    __in_opt KAsyncContextBase* const ParentAsyncContext,
    __in_opt KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = STATUS_SUCCESS;

    if (MaxAllowedStreams == 0)
    {
        MaxAllowedStreams = RvdLogConfig::DefaultMaxNumberOfStreams;
    }

    if (MaxRecordSize == 0)
    {
        MaxRecordSize = RvdLogConfig::DefaultMaxRecordSize;
    }

    RvdLogConfig    config(MaxAllowedStreams, MaxRecordSize);

    _StartStatus = ktl::log::copy_path(FullyQualifiedLogFilePath, _FilePath);

#ifdef ALWAYS_SPARSE_FILES
    CreationFlags |= FlagSparseFile;
#endif

    _Config = config;
    _LogId = LogId;
    _LogType = ktl::log::log_type(LogType);
    _LogSize = LogSize;
    _CreationFlags = CreationFlags;
    _ResultLogPtr = &Result;
    Result.Reset();
    KAssert(!_OnDiskLog);

    Start(ParentAsyncContext, CallbackPtr);
}


VOID
RvdLogManagerImp::AsyncCreateLogImp::DoComplete(NTSTATUS Status)
{
    _LogManager->ReleaseActivity();     // Tell hosting log manager we are done with it
                                        // See OnStart()
    _OnDiskLog.Reset();
    Complete(Status);
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::OnStart()
{
    if (!NT_SUCCESS(_StartStatus))
    {
        Complete(_StartStatus);
        return;
    }

    if (!NT_SUCCESS(_Config.Status()))
    {
        // Bad Config
        Complete(_Config.Status());
        return;
    }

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
    if (!_FilePath.empty())
    {
        _DiskId = RvdDiskLogConstants::HardCodedVolumeGuid();
        auto status = RvdDiskLogConstants::ValidatePath(_FilePath);
        if (!NT_SUCCESS(status)) { DoComplete(status); return; }
        if (_FilePath.size() >= RvdDiskLogConstants::MaxCreationPathSize)
        {
            DoComplete(STATUS_OBJECT_PATH_INVALID);
            return;
        }
    }
    OnStartContinue();
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::OnStartContinue()
{
    RvdOnDiskLog::SPtr logObject;
    NTSTATUS status = _LogManager->FindOrCreateLog(TRUE, _DiskId, _LogId, _FilePath, logObject);
    if (!NT_SUCCESS(status))
    {
        DoComplete(status);
        return;
    }

    // Create the log asynchronously.
    RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::SPtr createContext;
    status = logObject->CreateAsyncCreateLog(createContext);
    if (!NT_SUCCESS(status))
    {
        DoComplete(status);
        return;
    }

    // We are going to start the async create - pass along the constructed RvdOnDiskLog sptr
    _OnDiskLog = std::move(logObject);

    KAsyncContextBase::CompletionCallback callback;
    callback.Bind(this, &AsyncCreateLogImp::CreateCompletionCallback);

    createContext->StartCreateLog(_Config, _LogType.data(), _LogSize, !_FilePath.empty(), _CreationFlags, this, callback);
}

VOID
RvdLogManagerImp::AsyncCreateLogImp::CreateCompletionCallback(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
{
    UNREFERENCED_PARAMETER(Parent);

    NTSTATUS status = CompletingSubOp.Status();     // capture completion status locally
    if (NT_SUCCESS(status))
    {
        (*_ResultLogPtr) = std::move(reinterpret_cast<RvdLog::SPtr&>(_OnDiskLog));       // return resulting sptr to RvdLog
    }

    DoComplete(status);
}
