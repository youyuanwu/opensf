// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

public:
    virtual ktl::StatusCode
    QueryLogType(std::wstring& LogType) = 0;

    virtual void
    QueryLogId(KGuid& DiskId, RvdLogId& LogId) = 0;

    virtual void
    QuerySpaceInformation(
        std::uint64_t* const TotalSpace,
        std::uint64_t* const FreeSpace = nullptr) = 0;

    virtual std::uint64_t QueryReservedSpace() = 0;
    
    virtual std::uint64_t QueryCurrentReservation() = 0;

    virtual std::uint32_t QueryMaxAllowedStreams() = 0;

    virtual std::uint32_t QueryMaxRecordSize() = 0;

    virtual std::uint32_t QueryMaxUserRecordSize() = 0;

    virtual std::uint32_t QueryUserRecordSystemMetadataOverhead() = 0;

    virtual void
    QueryLsnRangeInformation(
        std::int64_t& LowestLsn,
        std::int64_t& HighestLsn,
        RvdLogStreamId& LowestLsnStreamId
        ) = 0 ;
    
    virtual void
    QueryCacheSize(std::int64_t* const ReadCacheSizeLimit, std::int64_t* const ReadCacheUsage) = 0;

    virtual void
    SetCacheSize(std::int64_t CacheSizeLimit) = 0;

    class AsyncCreateLogStreamContext abstract : public KAsyncContextBase
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AsyncCreateLogStreamContext);
    public:

        //
        // This method asynchronously create a new log stream.
        //
        // Parameters:
        //
        //  LogStreamId - Supplies the log stream KGuid id.
        //
        //  LogStreamType - Supplies the log stream type.
        //
        //  LogStream - Returns the in-memory representation of the log stream.
        //
        //  ParentAsyncContext - Supplies an optional parent async context.
        //
        //  CallbackPtr - Supplies an optional callback delegate to be notified
        //      when the log stream is created.
        //
        // Completion status:
        //
        //  STATUS_SUCCESS - The operation completed successfully.
        //
        //  STATUS_LOG_FULL - There is not enough space to record the new log stream information.
        //      The log is still in an usable state.
        //
        //  STATUS_OBJECT_NAME_COLLISION - A log stream with the same stream ID
        //      in the same log already exists.
        //
        //  STATUS_DELETE_PENDING - Subject Stream is in the process of being deleted
        //
        virtual void
        StartCreateLogStream(
            const RvdLogStreamId& LogStreamId,
            const RvdLogStreamType& LogStreamType,
            RvdLogStream::SPtr& LogStream,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context) = 0;

    class AsyncDeleteLogStreamContext abstract : public KAsyncContextBase
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AsyncDeleteLogStreamContext);
    public:

        //
        // This method asynchronously deletes an existing log stream.
        //
        // Parameters:
        //
        //  LogStreamId - Supplies the log stream KGuid id.
        //
        //  ParentAsyncContext - Supplies an optional parent async context.
        //
        //  CallbackPtr - Supplies an optional callback delegate to be notified
        //      when the log stream is deleted.
        //
        // Completion status:
        //
        //  STATUS_SUCCESS - The operation completed successfully.
        //
        //  STATUS_LOG_FULL - There is not enough space to record the log stream deletion information.
        //      The log is still in an usable state.
        //
        //  STATUS_NOT_FOUND - The speficied log stream does not exist.
        //
        //  NOTES: This operation is potentially long running in that it will not complete (successfully)
        //         until any interest in the underlying RvdLogStream instance has been released - the point
        //         at which time that such RvdLogStream instance would normally close - meaning all refs, both
        //         direct (RvdLogStream::SPtrs) and indirect (RvdLogStream::Async*Contexts), have been released.
        //         Only then will the such an outsatnding StartDeleteLogStream operation complete.
        //
        virtual void
        StartDeleteLogStream(
            const RvdLogStreamId& LogStreamId,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context) = 0;

    class AsyncOpenLogStreamContext abstract : public KAsyncContextBase
    {
        K_FORCE_SHARED_WITH_INHERITANCE(AsyncOpenLogStreamContext);
    public:
        //
        //
        // This method opens an existing log stream.
        //
        // Parameters:
        //
        //  LogStreamId - Supplies the log stream KGuid id.
        //
        //  LogStream - Returns the in-memory representation of the log stream.
        //
        // Completion status:
        //
        //  STATUS_SUCCESS - The operation completed successfully.
        //
        //  STATUS_NOT_FOUND - The speficied log stream does not exist.
        //
        //  STATUS_DELETE_PENDING - Subject Stream is in the process of being deleted
        //
        virtual void
        StartOpenLogStream(
            const RvdLogStreamId& LogStreamId,
            RvdLogStream::SPtr& LogStream,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context) = 0;

    //** Test support API
    virtual std::uint8_t
    IsStreamIdValid(RvdLogStreamId StreamId) = 0;

    virtual std::uint8_t
    GetStreamState(
        RvdLogStreamId StreamId,
        std::uint8_t * const IsOpen = nullptr,
        std::uint8_t * const IsClosed = nullptr,
        std::uint8_t * const IsDeleted = nullptr) = 0;

    virtual std::uint8_t
    IsLogFlushed() = 0;

    virtual std::uint32_t
    GetNumberOfStreams() = 0;

    virtual std::uint32_t
    GetStreams(std::uint32_t MaxResults, RvdLogStreamId* Streams) = 0;

    virtual ktl::StatusCode
    SetShutdownEvent(KAsyncEvent* const EventToSignal) = 0;
    
