// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.physical_log:manager;
import std;
export import :container;

export namespace ktl::log
{
// The overlay supplies a service base. Each specialization owns distinct async contexts.
template<class Base>
class ManagerContract : public Base
{
protected:
    ManagerContract() = default;
    virtual ~ManagerContract() = default;

public:
    //
    // Activate an instance of a RvdLogManager Service.
    //
    // RvdLogManager Service instances that are useful are an KAsyncContext in the operational state.
    // This means that the supplied callback (CallbackPtr) will be invoked once Deactivate() is called
    // and the instance has finished its shutdown process.
    //
    // Returns: STATUS_PENDING - Service successful started. Once this status is returned, that
    //                           instance will accept other operations until Deactive() is called.
    //
    virtual ktl::StatusCode
    Activate(
        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

    //
    // Trigger shutdown on an active RvdLogManager Service instance.
    //
    // Once called, a Deactivated (or deactivating) RvdLogManager will reject any further operations with
    // a Status or result of K_STATUS_SHUTDOWN_PENDING.
    //
    // Any RvdLog and RvdLogStream instances related to a deactive RvdLogManager will continue to function AND
    // will hold up the shutdown completion callback supplied in Activate() until all application references
    // (i.e. SPtrs) are released to those RvdLogStream and RvdLogManager instances. In other words the application
    // is responsible for shutting down its use of these Log sub-components.
    //
    virtual void
    Deactivate() = 0;

    class AsyncEnumerateLogs : public KAsyncContextBase
    {
        friend void ::_delete<AsyncEnumerateLogs>(AsyncEnumerateLogs*);

    protected:
        AsyncEnumerateLogs() = default;
        ~AsyncEnumerateLogs() override = default;

    public:
        using SPtr = KSharedPtr<AsyncEnumerateLogs>;
        using CSPtr = KSharedPtr<AsyncEnumerateLogs const>;

        // This method asynchronously enumerates all logs on a disk.
        //
        // Parameters:
        //      DiskId              - Supplies KGuid ID of the disk.
        //      ParentAsyncContext  - Supplies an optional parent async context.
        //      CallbackPtr         - Supplies an optional callback delegate to be notified
        //                            when the enumeration is complete.
        // Returns:
        //      LogIdArray          - Array of log IDs on the selected disk.
        //
        // Completion status:
        //      STATUS_SUCCESS      - The operation completed successfully.
        //
        virtual void
        StartEnumerateLogs(
            /* [in] */ const KGuid& DiskId,
            /* [out] */ KArray<RvdLogId>& LogIdArray,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncEnumerateLogsContext(/* [out] */ typename AsyncEnumerateLogs::SPtr& Context)= 0;

    class AsyncCreateLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncCreateLog>(AsyncCreateLog*);

    protected:
        AsyncCreateLog() = default;
        ~AsyncCreateLog() override = default;

    public:
        using SPtr = KSharedPtr<AsyncCreateLog>;
        using CSPtr = KSharedPtr<AsyncCreateLog const>;

        static constexpr int MaxLogTypeLength = 16;

        //
        // Log creation flags
        //
        static constexpr std::uint32_t FlagSparseFile = 1;

        //
        // This method asynchronously create a new log.
        // Once it completes, the log container is created and formatted appropriately.
        //
        // Parameters:
        //      DiskId              - Supplies KGuid ID of the disk on which the log will reside.
        //      LogId               - Supplies ID of the log.
        //      LogType             - Supplies the log type string. It
        //                            does not need to unique per log.
        //                            Maximum length is MaxLogTypeLength
        //      LogSize             - Supplies the desired size of the log container in bytes.
        //      ParentAsyncContext  - Supplies an optional parent async context.
        //      CallbackPtr         - Supplies an optional callback delegate to be notified
        //                            when the log is created on disk.
        //
        // Optional Parameters:
        //      MaxAllowedStreams   - Overrides default maximum number of allowed stream in created log
        //      MaxRecordSize       - Overrides default maximum size of allowed records in created log
        //          NOTE: 0 passed in optional parameters will cause default value to be used
        //
        //      FullyQualifiedLogFilePath -  Any location can be given in the form of "Vol\<path>\<filename.ext>". The FQN of the
        //                                   resulting log file will be "\GLOBAL??\Volume{DiskId}\<path>\<filename.ext>". The
        //                                   directories indicated within the supplied path must exist.
        //
        //                                   Also a hardlink alias @ "\GLOBAL??\Volume{DiskId}\RvdLog\Log{LogId}.log" will
        //                                   be created to support log enumeration. It is best practice to use an AsyncDeleteLog
        //                                   operation to remove log files. Removal of "\GLOBAL??\Volume{DiskId}\<path>\<filename.ext>"
        //                                   "\GLOBAL??\Volume{DiskId}\RvdLog\Log{LogId}.log" outside of AsyncDeleteLog will leak
        //                                   the allocated log file space. Iif "\GLOBAL??\Volume{DiskId}\<path>\<filename.ext>"
        //                                   is deleted outside of AsyncDeleteLog, the next time any log file creation, open, deletion
        //                                   operation is done on DiskId, such a stranded "\GLOBAL??\Volume{DiskId}\RvdLog\Log{LogId}.log"
        //                                   will be automatically deleted.
        //
        // Returns:
        //      Log                 - Returns an in-memory representation of the opened (created) log.
        //
        // Completion status:
        //      STATUS_SUCCESS                  - The operation completed successfully.
        //      STATUS_OBJECT_NAME_COLLISION    - A log with the same {DiskId, LogId} already exists.
        //      STATUS_INVALID_PARAMETER        - One of the supplied parameters is invalid
        //
        virtual void
        StartCreateLog(
            /* [in] */ KGuid const& DiskId,
            /* [in] */ RvdLogId const& LogId,
            /* [in] */ std::wstring_view LogType,
            /* [in] */ std::int64_t LogSize,
            /* [out] */ RvdLog::SPtr& Log,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        virtual void
        StartCreateLog(
            /* [in] */ KGuid const& DiskId,
            /* [in] */ RvdLogId const& LogId,
            /* [in] */ std::wstring_view LogType,
            /* [in] */ std::int64_t LogSize,
            /* [in] */ std::uint32_t MaxAllowedStreams,
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [out] */ RvdLog::SPtr& Log,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        virtual void
        StartCreateLog(
            /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
            /* [in] */ RvdLogId const& LogId,
            /* [in] */ std::wstring_view LogType,
            /* [in] */ std::int64_t LogSize,
            /* [in] */ std::uint32_t MaxAllowedStreams,
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [out] */ RvdLog::SPtr& Log,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        virtual void
        StartCreateLog(
            /* [in] */ KGuid const& DiskId,
            /* [in] */ RvdLogId const& LogId,
            /* [in] */ std::wstring_view LogType,
            /* [in] */ std::int64_t LogSize,
            /* [in] */ std::uint32_t MaxAllowedStreams,
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [in] */ std::uint32_t Flags,
            /* [out] */ RvdLog::SPtr& Log,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        virtual void
        StartCreateLog(
            /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
            /* [in] */ RvdLogId const& LogId,
            /* [in] */ std::wstring_view LogType,
            /* [in] */ std::int64_t LogSize,
            /* [in] */ std::uint32_t MaxAllowedStreams,
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [in] */ std::uint32_t Flags,
            /* [out] */ RvdLog::SPtr& Log,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

    };

    virtual ktl::StatusCode
    CreateAsyncCreateLogContext(/* [out] */ typename AsyncCreateLog::SPtr& Context) = 0;

    class AsyncOpenLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncOpenLog>(AsyncOpenLog*);

    protected:
        AsyncOpenLog() = default;
        ~AsyncOpenLog() override = default;

    public:
        using SPtr = KSharedPtr<AsyncOpenLog>;
        using CSPtr = KSharedPtr<AsyncOpenLog const>;

        //
        // This method asynchronously opens an existing log.
        // Once it completes, the returned log object has finished its
        // crash recovery and is ready to use.
        //
        // Parameters:
        //
        //      DiskId              - Supplies KGuid ID of the disk on which the log resides.
        //      LogId               - Supplies ID of the log.
        //      Log                 - Returns an in-memory representation of the opened log.
        //      ParentAsyncContext  - Supplies an optional parent async context.
        //      CallbackPtr         - Supplies an optional callback delegate to be notified
        //                            when the log is opened and ready to use.
        //
        // Completion status:
        //      STATUS_SUCCESS                  - The operation completed successfully.
        //      STATUS_NOT_FOUND                - The speficied log does not exist.
        //      STATUS_CRC_ERROR                - The log file failed CRC verification.
        //      K_STATUS_LOG_STRUCTURE_FAULT    - The log file's structure is incorrect
        //      K_STATUS_LOG_INVALID_LOGID      - The log file's structure's log id is incorrect
        //
        virtual void
        StartOpenLog(
            /* [in] */ const KGuid& DiskId,
            /* [in] */ const RvdLogId& LogId,
            /* [out] */ RvdLog::SPtr& Log,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        // This method asynchronously opens an existing log via a fully qualified path and file name.
        // Once this operation completes, the returned log object has finished its crash recovery
        // and is ready to use.
        //
        // Parameters:
        //
        //      FullyQualifiedLogFilePath - Supplies the fully qualified path and name of the log file
        //      Log                 - Returns an in-memory representation of the opened log.
        //      ParentAsyncContext  - Supplies an optional parent async context.
        //      CallbackPtr         - Supplies an optional callback delegate to be notified
        //                            when the log is opened and ready to use.
        //
        // Completion status:
        //      STATUS_SUCCESS                  - The operation completed successfully.
        //      STATUS_NOT_FOUND                - The speficied log does not exist.
        //      STATUS_CRC_ERROR                - The log file failed CRC verification.
        //      K_STATUS_LOG_STRUCTURE_FAULT    - The log file's structure is incorrect
        //      K_STATUS_LOG_INVALID_LOGID      - The log file's structure's log id is incorrect
        //
        virtual void
        StartOpenLog(
            /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
            /* [out] */ RvdLog::SPtr& Log,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

    };

    virtual ktl::StatusCode
    CreateAsyncOpenLogContext(/* [out] */ typename AsyncOpenLog::SPtr& Context) = 0;

    class AsyncQueryLogId : public KAsyncContextBase
    {
        friend void ::_delete<AsyncQueryLogId>(AsyncQueryLogId*);

    protected:
        AsyncQueryLogId() = default;
        ~AsyncQueryLogId() override = default;

    public:
        using SPtr = KSharedPtr<AsyncQueryLogId>;
        using CSPtr = KSharedPtr<AsyncQueryLogId const>;

        // This method determines the log id for a log container.
        //
        // Parameters:
        //
        //      FullyQualifiedLogFilePath - Supplies the fully qualified path and name of the log file
        //      LogId               - Returns the log id of the log
        //      ParentAsyncContext  - Supplies an optional parent async context.
        //      CallbackPtr         - Supplies an optional callback delegate to be notified
        //                            when the log is opened and ready to use.
        //
        // Completion status:
        //      STATUS_SUCCESS                  - The operation completed successfully.
        //      STATUS_NOT_FOUND                - The speficied log does not exist.
        //      STATUS_CRC_ERROR                - The log file failed CRC verification.
        //      K_STATUS_LOG_STRUCTURE_FAULT    - The log file's structure is incorrect
        //      K_STATUS_LOG_INVALID_LOGID      - The log file's structure's log id is incorrect
        //
        virtual void
        StartQueryLogId(
            /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
            /* [out] */ RvdLogId& LogId,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

    };

    virtual ktl::StatusCode
    CreateAsyncQueryLogIdContext(/* [out] */ typename AsyncQueryLogId::SPtr& Context) = 0;

    class AsyncDeleteLog : public KAsyncContextBase
    {
        friend void ::_delete<AsyncDeleteLog>(AsyncDeleteLog*);

    protected:
        AsyncDeleteLog() = default;
        ~AsyncDeleteLog() override = default;

    public:
        using SPtr = KSharedPtr<AsyncDeleteLog>;
        using CSPtr = KSharedPtr<AsyncDeleteLog const>;

        //
        // This method asynchronously deletes an existing log.
        //
        // Parameters:
        //
        //      DiskId              - Supplies KGuid ID of the disk on which the log resides.
        //      LogId               - Supplies ID of the log.
        //      ParentAsyncContext  - Supplies an optional parent async context.
        //      CallbackPtr         - Supplies an optional callback delegate to be notified
        //                            when the log is deleted.
        //
        // Completion status:
        //      STATUS_SUCCESS      - The operation completed successfully.
        //      STATUS_NOT_FOUND    - The speficied log does not exist.
        //

        virtual void
        StartDeleteLog(
            /* [in] */ const KGuid& DiskId,
            /* [in] */ const RvdLogId& LogId,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        // This method asynchronously deletes an existing log.
        //
        // Parameters:
        //
        //      FullyQualifiedLogFilePath - Supplies the fully qualified path and name of the log file
        //      ParentAsyncContext  - Supplies an optional parent async context.
        //      CallbackPtr         - Supplies an optional callback delegate to be notified
        //                            when the log is opened and ready to use.
        //
        // Completion status:
        //      STATUS_SUCCESS                  - The operation completed successfully.
        //      STATUS_NOT_FOUND                - The speficied log does not exist.
        //      STATUS_CRC_ERROR                - The log file failed CRC verification.
        //      K_STATUS_LOG_STRUCTURE_FAULT    - The log file's structure is incorrect
        //      K_STATUS_LOG_INVALID_LOGID      - The log file's structure's log id is incorrect
        //
        virtual void
        StartDeleteLog(
            /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncDeleteLogContext(/* [out] */ typename AsyncDeleteLog::SPtr& Context) = 0;

    //
    // Callback routine for verifying data integrity of a log record that has an IoBuffer.
    // It returns TRUE if the log record buffers are valid, FALSE otherwise.
    //
    // Parameters:
    //      MetaDataBuffer/Size - Supplies the meta data buffer block of the record.
    //      IoBuffer            - Supplies the IoBuffer part of the record.
    //
    //  Returns:
    //      STATUS_SUCCESS                  - Log record verified as correct
    //      K_STATUS_LOG_STRUCTURE_FAULT    - Log record was incorrect - this is a normal
    //                                        indication and if returned during log recovery,
    //                                        the recovery process will continue.
    //      !NT_SUCCESS()                   - All other failure status' will cause the related
    //                                        operation (e.g. the recovery process) to fail with
    //                                        this returned status.
    //
typedef KDelegate<ktl::StatusCode(
    /* [in] */ std::byte const *const MetaDataBuffer,
    /* [in] */ std::uint32_t MetaDataBufferSize,
    /* [in] */ const KIoBuffer::SPtr& IoBuffer
)> VerificationCallback;

    //
    // This method registers a log record verification callback for a type of log stream.
    //
    // Parameters:
    //      LogStreamType   - Supplies the type of the log stream.
    //      Callback        - Supplies the callback delegate.
    //
    virtual ktl::StatusCode
    RegisterVerificationCallback(
        /* [in] */ const RvdLogStreamType& LogStreamType,
        /* [in] */ VerificationCallback Callback) = 0;

    //
    // This method unregisters a log record verification callback for a type of log stream.
    // It returns the registered callback delegate.
    //
    // Parameters:
    //      LogStreamType - Supplies the type of the log stream.
    //
    virtual VerificationCallback
    UnRegisterVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) = 0;

    //
    // This method queries the log record verification callback for a type of log stream.
    // If there is no such callback, the returned delegate object is null.
    //
    // Parameters:
    //      LogStreamType - Supplies the type of the log stream.
    //
    virtual VerificationCallback
    QueryVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) = 0;
};
}

// The RvdLogManager object is the root entry into the RVD log system instance.
// All other RVD log objects are created directly or indirectly
// through the RvdLogManager interface.
//
// There is typically one global RvdLogManager per machine/process.
// This is to ensure singleton properties of all other objects
// created through the RvdLogManager interface. This singleton property
// is important to coordicate all I/Os from different log users
// to the same physical log, maintain log LSN consistency etc. It is the
// responsibility of the user of the RvdLog facility to manage the lifetime
// of RvdLogManager instances in order to maintain this property.
//
export extern "C++" class RvdLogManager : public ktl::log::ManagerContract<KAsyncContextBase>
{
    friend class KShared<RvdLogManager>;
    friend void ::_delete<RvdLogManager>(RvdLogManager*);

protected:
    RvdLogManager();
    RvdLogManager(RvdLogManager const&) = delete;
    RvdLogManager& operator=(RvdLogManager const&) = delete;
    ~RvdLogManager() override;
    using KAsyncContextBase::Cancel;

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<RvdLogManager>;
    using CSPtr = KSharedPtr<RvdLogManager const>;

    //
    // Factory for creation of RvdLogManager Service instances.
    //
    static ktl::StatusCode
    Create(/* [in] */ std::uint32_t AllocationTag, /* [in] */ KAllocator& Allocator, /* [out] */ RvdLogManager::SPtr& Result);
};
