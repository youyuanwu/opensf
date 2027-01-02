/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.AsyncCreateLog.cpp

    Description:
      RvdLogManager::AsyncCreateLog implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;

//** CreateLog
class RvdLogManagerImp::AsyncCreateLogImp : public RvdLogManager::AsyncCreateLog
{
    friend void ::_delete<AsyncCreateLogImp>(AsyncCreateLogImp*);
    ~AsyncCreateLogImp() override;

public:
    using SPtr = KSharedPtr<AsyncCreateLogImp>;
    using CSPtr = KSharedPtr<AsyncCreateLogImp const>;

    AsyncCreateLogImp(RvdLogManagerImp* Owner);

    void
    StartCreateLog(
        /* [in] */ KGuid const& DiskId,
        /* [in] */ RvdLogId const& LogId,
        /* [in] */ std::wstring_view LogType,
        /* [in] */ std::int64_t LogSize,
        /* [out] */ RvdLog::SPtr& Result,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;
    
    void
    StartCreateLog(
        /* [in] */ KGuid const& DiskId,
        /* [in] */ RvdLogId const& LogId,
        /* [in] */ std::wstring_view LogType,
        /* [in] */ std::int64_t LogSize,
        /* [in] */ std::uint32_t MaxAllowedStreams,
        /* [in] */ std::uint32_t MaxRecordSize,
        /* [out] */ RvdLog::SPtr& Log,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartCreateLog(
        /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
        /* [in] */ RvdLogId const& LogId,
        /* [in] */ std::wstring_view LogType,
        /* [in] */ std::int64_t LogSize,
        /* [in] */ std::uint32_t MaxAllowedStreams,
        /* [in] */ std::uint32_t MaxRecordSize,
        /* [out] */ RvdLog::SPtr& Log,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

    void
    StartCreateLog(
        /* [in] */ KGuid const& DiskId,
        /* [in] */ RvdLogId const& LogId,
        /* [in] */ std::wstring_view LogType,
        /* [in] */ std::int64_t LogSize,
        /* [in] */ std::uint32_t MaxAllowedStreams,
        /* [in] */ std::uint32_t MaxRecordSize,
        /* [in] */ std::uint32_t CreationFlags,
        /* [out] */ RvdLog::SPtr& Log,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;
    
    void
    StartCreateLog(
        /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
        /* [in] */ RvdLogId const& LogId,
        /* [in] */ std::wstring_view LogType,
        /* [in] */ std::int64_t LogSize,
        /* [in] */ std::uint32_t MaxAllowedStreams,
        /* [in] */ std::uint32_t MaxRecordSize,
        /* [in] */ std::uint32_t CreationFlags,
        /* [out] */ RvdLog::SPtr& Log,
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

private:
    void
    DoComplete(ktl::StatusCode Status);

    void
    OnStart() override;

    void
    OnStartContinue();

    void
    CreateCompletionCallback(
        KAsyncContextBase* const Parent,
        KAsyncContextBase& CompletingSubOp);

private:
    RvdLogManagerImp::SPtr                  _LogManager;
    ktl::StatusCode                                _StartStatus;

    // Per operation state
    std::uint32_t                                   _CreationFlags;
    RvdLogConfig                            _Config;
    KGuid                                   _DiskId;
    RvdLogId                                _LogId;
    ktl::log::LogType _LogType;
    std::int64_t                                _LogSize;
    std::wstring                            _FilePath;
    RvdLog::SPtr*                           _ResultLogPtr;
    RvdLogManagerImp::RvdOnDiskLog::SPtr    _OnDiskLog;
};

ktl::StatusCode
RvdLogManagerImp::CreateAsyncCreateLogContext(/* [out] */ AsyncCreateLog::SPtr& Context)
//
// Public Factory
{
    Context = new (KTL_TAG_LOGGER, GetThisAllocator()) AsyncCreateLogImp(this);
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

RvdLogManagerImp::AsyncCreateLogImp::AsyncCreateLogImp(RvdLogManagerImp* Owner)
    :   _LogManager(Owner)
{
}

RvdLogManagerImp::AsyncCreateLogImp::~AsyncCreateLogImp()
{
}

void
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ RvdLogId const& LogId,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [out] */ RvdLog::SPtr& Result,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)

{
    StartCreateLog(DiskId, LogId, LogType, LogSize, 0, 0, Result, ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ RvdLogId const& LogId,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaxAllowedStreams,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::uint32_t CreationFlags,
    /* [out] */ RvdLog::SPtr& Result,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = ktl::status::success;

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
    ktl::DebugAssert([&] { return !_OnDiskLog; });

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    /* [in] */ KGuid const& DiskId,
    /* [in] */ RvdLogId const& LogId,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaxAllowedStreams,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [out] */ RvdLog::SPtr& Result,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = ktl::status::success;

    if (MaxAllowedStreams == 0)
    {
        MaxAllowedStreams = RvdLogConfig::DefaultMaxNumberOfStreams;
    }

    if (MaxRecordSize == 0)
    {
        MaxRecordSize = RvdLogConfig::DefaultMaxRecordSize;
    }

    RvdLogConfig    config(MaxAllowedStreams, MaxRecordSize);

    std::uint32_t creationFlags = 0;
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
    ktl::DebugAssert([&] { return !_OnDiskLog; });

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
    /* [in] */ RvdLogId const& LogId,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaxAllowedStreams,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [out] */ RvdLog::SPtr& Result,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = ktl::status::success;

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

    std::uint32_t creationFlags = 0;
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
    ktl::DebugAssert([&] { return !_OnDiskLog; });

    Start(ParentAsyncContext, CallbackPtr);
}

void
RvdLogManagerImp::AsyncCreateLogImp::StartCreateLog(
    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
    /* [in] */ RvdLogId const& LogId,
    /* [in] */ std::wstring_view LogType,
    /* [in] */ std::int64_t LogSize,
    /* [in] */ std::uint32_t MaxAllowedStreams,
    /* [in] */ std::uint32_t MaxRecordSize,
    /* [in] */ std::uint32_t CreationFlags,
    /* [out] */ RvdLog::SPtr& Result,
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
{
    _FilePath.clear();
    _StartStatus = ktl::status::success;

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
    ktl::DebugAssert([&] { return !_OnDiskLog; });

    Start(ParentAsyncContext, CallbackPtr);
}


void
RvdLogManagerImp::AsyncCreateLogImp::DoComplete(ktl::StatusCode Status)
{
    _LogManager->ReleaseActivity();     // Tell hosting log manager we are done with it
                                        // See OnStart()
    _OnDiskLog.Reset();
    Complete(Status);
}

void
RvdLogManagerImp::AsyncCreateLogImp::OnStart()
{
    if (!ktl::status::succeeded(_StartStatus))
    {
        Complete(_StartStatus);
        return;
    }

    if (!ktl::status::succeeded(_Config.Status()))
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
        if (!ktl::status::succeeded(status)) { DoComplete(status); return; }
        if (_FilePath.size() >= RvdDiskLogConstants::MaxCreationPathSize)
        {
            DoComplete(ktl::status::object_path_invalid);
            return;
        }
    }
    OnStartContinue();
}

void
RvdLogManagerImp::AsyncCreateLogImp::OnStartContinue()
{
    RvdOnDiskLog::SPtr logObject;
    ktl::StatusCode status = _LogManager->FindOrCreateLog(true, _DiskId, _LogId, _FilePath, logObject);
    if (!ktl::status::succeeded(status))
    {
        DoComplete(status);
        return;
    }

    // Create the log asynchronously.
    RvdLogManagerImp::RvdOnDiskLog::AsyncCreateLog::SPtr createContext;
    status = logObject->CreateAsyncCreateLog(createContext);
    if (!ktl::status::succeeded(status))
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

void
RvdLogManagerImp::AsyncCreateLogImp::CreateCompletionCallback(
    KAsyncContextBase* const Parent,
    KAsyncContextBase& CompletingSubOp)
{
    static_cast<void>(Parent);

    ktl::StatusCode status = CompletingSubOp.Status();     // capture completion status locally
    if (ktl::status::succeeded(status))
    {
        _ResultLogPtr->Attach(_OnDiskLog.Detach());
    }

    DoComplete(status);
}
