// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.physical_log:stream;
import std;
export import :types;
export import opensf.ktl.buffers;
export import opensf.ktl.events;

export namespace ktl::log
{
// The overlay supplies a service base. Each specialization owns distinct async contexts.
template<class... Bases>
class StreamContract : public Bases...
{
protected:
    StreamContract() = default;
    virtual ~StreamContract() = default;

public:
    virtual std::int64_t
    QueryLogStreamUsage() = 0;

    virtual void
    QueryLogStreamType(/* [out] */ RvdLogStreamType& LogStreamType) = 0;

    virtual void
    QueryLogStreamId(/* [out] */ RvdLogStreamId& LogStreamId) = 0;

    virtual ktl::StatusCode
    QueryRecordRange(
        /* [out][optional] */ RvdLogAsn* const LowestAsn,
        /* [out][optional] */ RvdLogAsn* const HighestAsn,
        /* [out][optional] */ RvdLogAsn* const LogTruncationAsn) = 0;

    virtual std::uint64_t QueryCurrentReservation() = 0;

    class AsyncWriteContext : public KAsyncContextBase
    {
        friend void ::_delete<AsyncWriteContext>(AsyncWriteContext*);

    protected:
        AsyncWriteContext() = default;
        ~AsyncWriteContext() override = default;

    public:
        using SPtr = KSharedPtr<AsyncWriteContext>;
        using CSPtr = KSharedPtr<AsyncWriteContext const>;

        //
        // This method asynchronously writes a new log record.
        //
        // Parameters:
        //
        //  LowPriorityIO - If TRUE, IO will be written through the
        //                  KBlockFile background queue. If FALSE it will be written
        //                  through the foreground queue.
        //
        //  RecordAsn - Supplies the Asn (Application-assigned Sequence Number) of the record.
        //
        //  Version - Supplies the version number of the record. If a record with the same Asn
        //      already exists, the outcome depends on the Version value. If the existing record
        //      has a lower version, it will be overwritten. Otherwise, the new write will fail.
        //
        //  MetaDataBuffer - Supplies an optional meta data buffer block of the record.
        //
        //  IoBuffer - Supplies an optional IoBuffer part of the record.
        //
        //  ParentAsyncContext - Supplies an optional parent async context.
        //
        //  ParentAsyncContext - Supplies an optional callback delegate to be notified
        //      when the log record is persisted on disk.
        //
        // Completion status:
        //  STATUS_SUCCESS               - The operation completed successfully.
        //  STATUS_LOG_FULL              - The write is rejected because the log space is exhausted.
        //                                 the log is still in an usable state.
        //  STATUS_BUFFER_OVERFLOW       - The log record buffer size exceeds the per-record size limit.
        //  STATUS_OBJECT_NAME_COLLISION - A log record with the same Asn already exists,
        //                                 but the supplied Version value is not higher than the
        //                                 existing version. The log write is rejected.
        //  STATUS_DELETE_PENDING        - The Stream is in the process of being deleted.
        //  K_STATUS_LOG_STRUCTURE_FAULT - Underlying LOG file has a potential structural fault
        //
        virtual void
        StartWrite(
            /* [in] */ bool LowPriorityIO,
            /* [in] */ RvdLogAsn RecordAsn,
            /* [in] */ std::uint64_t Version,
            /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
            /* [in] */ const KIoBuffer::SPtr& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        virtual void
        StartWrite(
            /* [in] */ RvdLogAsn RecordAsn,
            /* [in] */ std::uint64_t Version,
            /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
            /* [in] */ const KIoBuffer::SPtr& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        //
        // This method asynchronously writes a new log record against the current reserve of
        // the stream
        //
        // Parameters:
        //
        //  LowPriorityIO - If TRUE, IO will be written through the
        //                  KBlockFile background queue. If FALSE it will be written
        //                  through the foreground queue.
        //
        //  ReserveToUse - Supplies the amount of stream reserve to use on a write. All of the
        //                 reserve indicated will be used no matter the size of the actual write.
        //
        //  RecordAsn - Supplies the Asn (Application-assigned Sequence Number) of the record.
        //
        //  Version - Supplies the version number of the record. If a record with the same Asn
        //      already exists, the outcome depends on the Version value. If the existing record
        //      has a lower version, it will be overwritten. Otherwise, the new write will fail.
        //
        //  MetaDataBuffer - Supplies an optional meta data buffer block of the record.
        //
        //  IoBuffer - Supplies an optional IoBuffer part of the record.
        //
        //  ParentAsyncContext - Supplies an optional parent async context.
        //
        //  ParentAsyncContext - Supplies an optional callback delegate to be notified
        //      when the log record is persisted on disk.
        //
        // Completion status:
        //  STATUS_SUCCESS               - The operation completed successfully - ReserveToUse relieved.
        //  STATUS_LOG_FULL              - The write is rejected because the log space is exhausted.
        //                                 the log is still in an usable state - ReserveToUse not relieved.
        //  STATUS_BUFFER_OVERFLOW       - The log record buffer size exceeds the per-record size limit -
        //                                 ReserveToUse not relieved.
        //  STATUS_OBJECT_NAME_COLLISION - A log record with the same Asn already exists,
        //                                 but the supplied Version value is not higher than the
        //                                 existing version. The log write is rejected - ReserveToUse not relieved.
        //  STATUS_DELETE_PENDING          - The Stream is in the process of being deleted - ReserveToUse not relieved.
        //  K_STATUS_LOG_STRUCTURE_FAULT   - Underlying LOG file has a potential structural fault - Impact of ReserveToUse
        //                                   not determinate - log is faulted and can't be used further
        //  K_STATUS_LOG_RESERVE_TOO_SMALL - The stream does not have enough reserve to grant the write request
        //
        virtual void
        StartReservedWrite(
            /* [in] */ std::uint64_t ReserveToUse,
            /* [in] */ RvdLogAsn RecordAsn,
            /* [in] */ std::uint64_t Version,
            /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
            /* [in] */ const KIoBuffer::SPtr& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        virtual void
        StartReservedWrite(
            /* [in] */ std::uint64_t ReserveToUse,
            /* [in] */ RvdLogAsn RecordAsn,
            /* [in] */ std::uint64_t Version,
            /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
            /* [in] */ const KIoBuffer::SPtr& IoBuffer,
            /* [out] */ std::uint64_t& LogSize,
            /* [out] */ std::uint64_t& LogSpaceRemaining,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        virtual void
        StartReservedWrite(
            /* [in] */ bool LowPriorityIO,
            /* [in] */ std::uint64_t ReserveToUse,
            /* [in] */ RvdLogAsn RecordAsn,
            /* [in] */ std::uint64_t Version,
            /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
            /* [in] */ const KIoBuffer::SPtr& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncWriteContext(/* [out] */ typename AsyncWriteContext::SPtr& Context) = 0;

    class AsyncReadContext : public KAsyncContextBase
    {
        friend void ::_delete<AsyncReadContext>(AsyncReadContext*);

    protected:
        AsyncReadContext() = default;
        ~AsyncReadContext() override = default;

    public:
        using SPtr = KSharedPtr<AsyncReadContext>;
        using CSPtr = KSharedPtr<AsyncReadContext const>;

        //
        // This method asynchronously reads an existing log record.
        // If the record has been overwritten multiple times, only the latest version
        // will be returned. The record buffers are allocated by the logger.
        // Caller of this method should release the buffers when they are no longer needed.
        //
        // Parameters:
        //
        //  RecordAsn - Supplies the Asn (Application-assigned Sequence Number) of the record.
        //
        //  Version - Optionally returns the version number of the record.
        //
        //  MetaDataBuffer - Returns the meta data buffer block of the record.
        //
        //  IoBuffer - Returns the IoBuffer part of the record.
        //
        //  ParentAsyncContext - Supplies an optional parent async context.
        //
        //  CallbackPtr - Supplies an optional callback delegate to be notified
        //      when the read completes.
        //
        // Completion status:
        //
        //  STATUS_SUCCESS - The operation completed successfully.
        //  STATUS_NOT_FOUND - The specified log record does not exist.
        //  STATUS_CRC_ERROR - The log record meta data failed CRC verificaiton.
        //  STATUS_BUFFER_TOO_SMALL - Internal record metadata indicates a record too large
        //  STATUS_DATA_ERROR - Data on disk is not a valid log record.
        //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
        //
        virtual void
        StartRead(
            /* [in] */ RvdLogAsn RecordAsn,
            /* [out][optional] */ std::uint64_t* const Version,
            /* [out] */ KBuffer::SPtr& MetaDataBuffer,
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

        using ReadType = ktl::log::ReadType;
        using enum ReadType;

        virtual void
        StartRead(
            /* [in] */ RvdLogAsn RecordAsn,
            /* [in] */ ktl::log::ReadType Type,
            /* [out][optional] */ RvdLogAsn* const ActualRecordAsn,
            /* [out][optional] */ std::uint64_t* const Version,
            /* [out] */ KBuffer::SPtr& MetaDataBuffer,
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateAsyncReadContext(/* [out] */ typename AsyncReadContext::SPtr& Context) = 0;

    //
    // This method queries the meta data information of a specfic log record.
    // For the current version, record meta data is assumed to be small enough
    // to fit into memory. Therefore, this method is synchronous.
    //
    // Parameters:
    //
    //  RecordAsn - Supplies the Asn of the record.
    //
    //  Version - Optionally returns the version number of the record.
    //
    //  Disposition - Optionally returns the current disposition of the record.
    //
    using RecordDisposition = ktl::log::RecordDisposition;
    using enum RecordDisposition;

    virtual ktl::StatusCode
    QueryRecord(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out][optional] */ RecordDisposition* const Disposition,
        /* [out][optional] */ std::uint32_t* const IoBufferSize = nullptr,
        /* [out][optional] */ std::uint64_t* const DebugInfo1 = nullptr) = 0;

    virtual ktl::StatusCode
    QueryRecord(
        /* [in][out] */ RvdLogAsn& RecordAsn,
        /* [in] */ ktl::log::ReadType Type,
        /* [out][optional] */ std::uint64_t* const Version,
        /* [out][optional] */ RecordDisposition* const Disposition,
        /* [out][optional] */ std::uint32_t* const IoBufferSize = nullptr,
        /* [out][optional] */ std::uint64_t* const DebugInfo1 = nullptr) = 0;

    //
    // This method queries the meta data information for a range of log records.
    //
    // Parameters:
    //  LowestAsn - Supplies the lowest Asn of the record metadata to be returned.
    //
    //  HighestAsn - Supplies the highest Asn of the record metadata to be returned.
    //
    //  ResultsArray - Supplies the KArray<RecordMetadata> that the results of this
    //                 method will be returned. NOTE: This array is cleared before use.
    //
    using RecordMetadata = ktl::log::RecordMetadata;

    virtual ktl::StatusCode
    QueryRecords(
        /* [in] */ RvdLogAsn LowestAsn,
        /* [in] */ RvdLogAsn HighestAsn,
        /* [in] */ KArray<RecordMetadata>& ResultsArray) = 0;

    //
    // This method will delete a record from the core logger metadata.
    //
    // Parameters:
    //  RecordAsn is the ASN for the record to delete
    //
    //  Version is the version number for the record to delete
    //
    virtual ktl::StatusCode
    DeleteRecord(
        /* [in] */ RvdLogAsn RecordAsn,
        /* [in] */ std::uint64_t Version) = 0;

    //
    // This method truncates a log stream.
    // Log truncation is voluntary and can happen in the background.
    // If there is enough log space, the caller would like to keep all records
    // whose Asn's are higher than PreferredTruncationPoint. If there is not enough space,
    // any record with an Asn strictly less than or equal to TruncationPoint can be truncated.
    //
    // Parameters:
    //
    //  TruncationPoint - Supplies the highest Asn that can be truncated.
    //
    //  PreferredTruncationPoint - Supplies the preferred log truncation point.
    //      PreferredTruncationPoint is normally lower than TruncationPoint.
    //
    //  Version - Supplies the version associated with the ASN to truncate. If the stream
    //            has any records below the truncation point with a higher version then no
    //            truncation occurs.
    virtual void
    Truncate(/* [in] */ RvdLogAsn TruncationPoint, /* [in] */ RvdLogAsn PreferredTruncationPoint) = 0;

    virtual void
    TruncateBelowVersion(/* [in] */ RvdLogAsn TruncationPoint, /* [in] */ std::uint64_t Version) = 0;

    class AsyncReservationContext : public KAsyncContextBase
    {
        friend void ::_delete<AsyncReservationContext>(AsyncReservationContext*);

    protected:
        AsyncReservationContext() = default;
        ~AsyncReservationContext() override = default;

    public:
        using SPtr = KSharedPtr<AsyncReservationContext>;
        using CSPtr = KSharedPtr<AsyncReservationContext const>;

        //
        // This method asynchronously adjusts a stream's log
        // reservation space.
        //
        // Parameters:
        //
        //  Delta - difference to adjust reserve by
        //
        //  ParentAsyncContext - Supplies an optional parent async context.
        //
        //  CallbackPtr - Supplies an optional callback delegate to be notified
        //      when a notification event occurs
        //
        // Completion status:
        //
        //  STATUS_SUCCESS - The operation completed successfully.
        //  STATUS_LOG_FULL - There is not enough log file space to extend the reservation
        //
        virtual void
        StartUpdateReservation(
            /* [in] */ std::int64_t Delta,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
    };

    virtual ktl::StatusCode
    CreateUpdateReservationContext(/* [out] */ typename AsyncReservationContext::SPtr& Context) = 0;

    virtual ktl::StatusCode
    SetTruncationCompletionEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) = 0;
};
}

//**
// A log stream is a logical sequence of log records. A client can use an RvdLogStream
// object to write and read log records. It can also use it to truncate a log stream.
// Log streams are physically multiplexed into a single log container, but they are
// logically separate.
//
export extern "C++" class RvdLogStream : public ktl::log::StreamContract<KObject<RvdLogStream>, KShared<RvdLogStream>>
{
    friend class KShared<RvdLogStream>;
    friend void ::_delete<RvdLogStream>(RvdLogStream*);

protected:
    RvdLogStream();
    RvdLogStream(RvdLogStream const&) = delete;
    RvdLogStream& operator=(RvdLogStream const&) = delete;
    ~RvdLogStream() override;

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<RvdLogStream>;
    using CSPtr = KSharedPtr<RvdLogStream const>;
};
