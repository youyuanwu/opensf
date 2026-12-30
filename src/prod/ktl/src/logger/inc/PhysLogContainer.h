// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

public:
    virtual ktl::StatusCode
    QueryLogType(/* [out] */ std::wstring& LogType) = 0;

    virtual void
    QueryLogId(/* [out] */ KGuid& DiskId, /* [out] */ RvdLogId& LogId) = 0;

    virtual void
    QuerySpaceInformation(
        /* [out][optional] */ std::uint64_t* const TotalSpace,
        /* [out][optional] */ std::uint64_t* const FreeSpace = nullptr) = 0;

    virtual std::uint64_t QueryReservedSpace() = 0;
    
    virtual std::uint64_t QueryCurrentReservation() = 0;

    virtual std::uint32_t QueryMaxAllowedStreams() = 0;

    virtual std::uint32_t QueryMaxRecordSize() = 0;

    virtual std::uint32_t QueryMaxUserRecordSize() = 0;

    virtual std::uint32_t QueryUserRecordSystemMetadataOverhead() = 0;

    virtual void
    QueryLsnRangeInformation(
        /* [out] */ std::int64_t& LowestLsn,
        /* [out] */ std::int64_t& HighestLsn,
        /* [out] */ RvdLogStreamId& LowestLsnStreamId
        ) = 0 ;
    
    virtual void
    QueryCacheSize(/* [out][optional] */ std::int64_t* const ReadCacheSizeLimit, /* [out][optional] */ std::int64_t* const ReadCacheUsage) = 0;

    virtual void
    SetCacheSize(/* [in] */ std::int64_t CacheSizeLimit) = 0;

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
            /* [in] */ const RvdLogStreamId& LogStreamId,
            /* [in] */ const RvdLogStreamType& LogStreamType,
            /* [out] */ RvdLogStream::SPtr& LogStream,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) = 0;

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
            /* [in] */ const RvdLogStreamId& LogStreamId,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) = 0;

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
            /* [in] */ const RvdLogStreamId& LogStreamId,
            /* [out] */ RvdLogStream::SPtr& LogStream,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) = 0;

    //** Test support API
    virtual bool
    IsStreamIdValid(/* [in] */ RvdLogStreamId StreamId) = 0;

    virtual bool
    GetStreamState(
        /* [in] */ RvdLogStreamId StreamId,
        /* [out][optional] */ bool * const IsOpen = nullptr,
        /* [out][optional] */ bool * const IsClosed = nullptr,
        /* [out][optional] */ bool * const IsDeleted = nullptr) = 0;

    virtual bool
    IsLogFlushed() = 0;

    virtual std::uint32_t
    GetNumberOfStreams() = 0;

    virtual std::uint32_t
    GetStreams(/* [in] */ std::uint32_t MaxResults, /* [in] */ RvdLogStreamId* Streams) = 0;

    virtual ktl::StatusCode
    SetShutdownEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) = 0;
    
