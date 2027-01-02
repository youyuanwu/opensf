// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.logger;
import std;
export import opensf.ktl.physical_log;
export import opensf.ktl.service;
export import opensf.ktl.text;

export extern "C++" {
using KtlLogStreamType = RvdLogStreamType;
using KtlLogStreamId = RvdLogStreamId;
using KtlLogContainerId = RvdLogId;
using KtlLogAsn = RvdLogAsn;

//**
// A log stream is a logical sequence of log records. A client can use an KtlLogStream
// object to write and read log records. It can also use it to truncate a log stream.
// Log streams are physically multiplexed into a single log container, but they are
// logically separate.
//
class KtlLogStream : public KObject<KtlLogStream>, public KShared<KtlLogStream>
{
    protected:
        friend class KShared<KtlLogStream>;
        friend void ::_delete<KtlLogStream>(KtlLogStream*);
        KtlLogStream();
        virtual ~KtlLogStream();
        KtlLogStream(KtlLogStream const&) = delete;
        KtlLogStream& operator=(KtlLogStream const&) = delete;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<KtlLogStream>;
        using CSPtr = KSharedPtr<KtlLogStream const>;

        //
        // This method returns a boolean that if TRUE, indicates that
        // the stream is in a functional and usable state. If FALSE
        // then the stream is not.
        //
        virtual
        bool IsFunctional() = 0;

        //
        // This method returns the log stream id for the stream
        //
        virtual void
        QueryLogStreamId(/* [out] */ KtlLogStreamId& LogStreamId) = 0;

        //
        // This method returns a fixed value that specifies how much
        // metadata space is needed for the log stream functionality.
        // If the application has its own meta data to be included in
        // the record then applications must pass a metadata buffer of at least this
        // length when writing log records. The application places its
        // own metadata after the log stream metadata header.
        //
        virtual std::uint32_t
        QueryReservedMetadataSize() = 0;

        class AsyncQueryRecordRangeContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncQueryRecordRangeContext>(AsyncQueryRecordRangeContext*);
            AsyncQueryRecordRangeContext();
            ~AsyncQueryRecordRangeContext() override;

        public:
            using SPtr = KSharedPtr<AsyncQueryRecordRangeContext>;
            using CSPtr = KSharedPtr<AsyncQueryRecordRangeContext const>;

            //
            // This method asynchronously queries the record ranges for this stream
            //
            // Parameters:
            //
            //  LowestAsn - returns the ASN of the lowest record in the stream
            //
            //  HighestAsn - returns the ASN of the highest record in the stream
            //
            //  LogTruncationAsn - returns the ASN to which the stream is truncated
            //
            //  ParentAsyncContext - Supplies an optional parent async context.
            //
            //  CallbackPtr - Supplies an optional callback delegate to be notified
            //      when a notification event occurs
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //
            virtual void
            StartQueryRecordRange(
                /* [out][optional] */ KtlLogAsn* const LowestAsn,
                /* [out][optional] */ KtlLogAsn* const HighestAsn,
                /* [out][optional] */ KtlLogAsn* const LogTruncationAsn,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncQueryRecordRangeContext(/* [out] */ AsyncQueryRecordRangeContext::SPtr& Context) = 0;

        class AsyncReservationContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncReservationContext>(AsyncReservationContext*);
            AsyncReservationContext();
            ~AsyncReservationContext() override;

        public:
            using SPtr = KSharedPtr<AsyncReservationContext>;
            using CSPtr = KSharedPtr<AsyncReservationContext const>;

            //
            // This method asynchronously allocates additional log
            // reservation space and includes it with any existing
            // reservation space associated with this stream
            //
            // Parameters:
            //
            //  ReservationSize - the number of additional log space bytes to reserve.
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
            StartExtendReservation(
                /* [in] */ std::uint64_t ReservationSize,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            //
            // This method asynchronously releases log
            // reservation space from this stream.
            //
            // Parameters:
            //
            //  ReservationSize - the number of log space bytes to release.
            //
            //  ParentAsyncContext - Supplies an optional parent async context.
            //
            //  CallbackPtr - Supplies an optional callback delegate to be notified
            //      when a notification event occurs
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //  K_STATUS_LOG_RESERVE_TOO_SMALL - The amount of
            //      reservation space currently allocated is less than
            //      the amount specified to contract
            //
            //
            virtual void
            StartContractReservation(
                /* [in] */ std::uint64_t ReservationSize,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncReservationContext(/* [out] */ AsyncReservationContext::SPtr& Context) = 0;

        virtual std::uint64_t
        QueryReservationSpace( ) = 0;

        class AsyncWriteContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncWriteContext>(AsyncWriteContext*);
            AsyncWriteContext();
            ~AsyncWriteContext() override;

        public:
            using SPtr = KSharedPtr<AsyncWriteContext>;
            using CSPtr = KSharedPtr<AsyncWriteContext const>;

            //
            // This method asynchronously writes a new log record.
            //
            // Parameters:
            //
            //  RecordAsn - Supplies the Asn (Application-assigned Sequence Number) of the record.
            //
            //  Version - Supplies the version number of the record. If a record with the same Asn
            //      already exists, the outcome depends on the Version value. If the existing record
            //      has a lower version, it will be overwritten. Otherwise, the new write will fail.
            //
            //  MetaDataLength - Supplies the length of the optional meta data block of the record.
            //
            //  MetaDataBuffer - Supplies an optional meta data buffer
            //                   block of the record. If specified then the meta data
            //                   buffer must be at least as large as the value specified
            //                   by QueryReservedMetaDataSize() and the application meta
            //                   data placed after the log stream meta data header.
            //
            //  IoBuffer - Supplies an optional IoBuffer part of the
            //             record.
            //
            //  Reservation - Supplies the number of bytes of
            //                reservation space to use as part of this write
            //                operation. Callers allocate reservation space for this
            //                stream by using the AsyncReservationContext and then
            //                use the reservation space allocated in this api. If
            //                this api returns successfully then all reservation
            //                space specified is deducted from the total reservation
            //                space currently held by this stream. If the api fails
            //                then the reservations space is not deducted from the
            //                total reservation space held by this stream. If the
            //                reservation space passed is less than the amount of
            //                space needed for this write then the logger will
            //                attempt to write the record using the reservation space
            //                and new space if it is available; in this case the
            //                write may fail with an out of log space error.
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
            //  K_STATUS_LOG_RESERVE_TOO_SMALL - The amount of
            //      reservation space specified to use is larger than
            //      the amount of reservation space available for the
            //      stream.
            //
            virtual void
            StartWrite(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [in] */ std::uint64_t Version,
                /* [in] */ std::uint32_t MetaDataLength,
                /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                /* [in] */ std::uint64_t ReservationSpace,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual void
            StartWrite(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [in] */ std::uint64_t Version,
                /* [in] */ std::uint32_t MetaDataLength,
                /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                /* [in] */ std::uint64_t ReservationSpace,
                /* [out] */ std::uint64_t& LogSize,
                /* [out] */ std::uint64_t& LogSpaceRemaining,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            WriteAsync(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [in] */ std::uint64_t Version,
                /* [in] */ std::uint32_t MetaDataLength,
                /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                /* [in] */ std::uint64_t ReservationSpace,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            WriteAsync(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [in] */ std::uint64_t Version,
                /* [in] */ std::uint32_t MetaDataLength,
                /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                /* [in] */ std::uint64_t ReservationSpace,
                /* [out] */ std::uint64_t& LogSize,
                /* [out] */ std::uint64_t& LogSpaceRemaining,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncWriteContext(/* [out] */ AsyncWriteContext::SPtr& Context) = 0;

        class AsyncReadContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncReadContext>(AsyncReadContext*);
            AsyncReadContext();
            ~AsyncReadContext() override;

        public:
            using SPtr = KSharedPtr<AsyncReadContext>;
            using CSPtr = KSharedPtr<AsyncReadContext const>;

            //
            // This method asynchronously reads an existing log record
            // where the RecordAsn passed exactly matches the Asn of
            // the record.
            //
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
            //  MetaDataLength - Returns the length of the metadata buffer block.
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
            //  STATUS_CRC_ERROR - The log record meta data failed CRC verification.
            //  STATUS_BUFFER_TOO_SMALL - Internal record metadata indicates a record too large
            //  STATUS_DATA_ERROR - Data on disk is not a valid log record.
            //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
            //
            virtual void
            StartRead(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
                /* [out] */ std::uint32_t& MetaDataLength,
                /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                /* [out] */ KIoBuffer::SPtr& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            //
            // This method asynchronously reads an existing log record
            // where the RecordAsn passed is the Asn of the record that
            // is immediately after the record read.
            //
            // If the record has been overwritten multiple times, only the latest version
            // will be returned. The record buffers are allocated by the logger.
            // Caller of this method should release the buffers when they are no longer needed.
            //
            // Parameters:
            //
            //  NextRecordAsn - Supplies the Asn (Application-assigned
            //  Sequence Number) of the record previous to the record
            //  read.
            //
            //  RecordAsn - returns the Asn of the record actually read
            //
            //  Version - Optionally returns the version number of the record.
            //
            //  MetaDataLength - Returns the length of the metadata buffer block.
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
            //  STATUS_CRC_ERROR - The log record meta data failed CRC verification.
            //  STATUS_BUFFER_TOO_SMALL - Internal record metadata indicates a record too large
            //  STATUS_DATA_ERROR - Data on disk is not a valid log record.
            //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
            //
            virtual void
            StartReadPrevious(
                /* [in] */ KtlLogAsn NextRecordAsn,
                /* [out][optional] */ KtlLogAsn* RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
                /* [out] */ std::uint32_t& MetaDataLength,
                /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                /* [out] */ KIoBuffer::SPtr& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            //
            // This method asynchronously reads an existing log record
            // where the RecordAsn passed is the Asn of the record that
            // is previous to the record read.
            //
            // If the record has been overwritten multiple times, only the latest version
            // will be returned. The record buffers are allocated by the logger.
            // Caller of this method should release the buffers when they are no longer needed.
            //
            // Parameters:
            //
            //  PreviousRecordAsn - Supplies the Asn (Application-assigned
            //  Sequence Number) of the record previous to the record
            //  read.
            //
            //  RecordAsn - returns the Asn of the record actually read
            //
            //  Version - Optionally returns the version number of the record.
            //
            //  MetaDataLength - Returns the length of the metadata buffer block.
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
            //  STATUS_CRC_ERROR - The log record meta data failed CRC verification.
            //  STATUS_BUFFER_TOO_SMALL - Internal record metadata indicates a record too large
            //  STATUS_DATA_ERROR - Data on disk is not a valid log record.
            //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
            //
            virtual void
            StartReadNext(
                /* [in] */ KtlLogAsn PreviousRecordAsn,
                /* [out][optional] */ KtlLogAsn* RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
                /* [out] */ std::uint32_t& MetaDataLength,
                /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                /* [out] */ KIoBuffer::SPtr& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            //
            // This method asynchronously reads an existing log record
            // where the RecordAsn passed is within the range of the of
            // the log record read.
            //
            // If the record has been overwritten multiple times, only the latest version
            // will be returned. The record buffers are allocated by the logger.
            // Caller of this method should release the buffers when they are no longer needed.
            //
            // Parameters:
            //
            //  SpecifiedRecordAsn - Supplies the Asn
            //  (Application-assigned Sequence Number) that is within
            //  the ASN range of the record.
            //
            //  RecordAsn - returns the first Asn of the record which
            //  is the ASN at which the record was written
            //
            //  Version - Optionally returns the version number of the record.
            //
            //  MetaDataLength - Returns the length of the metadata buffer block.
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
            //  STATUS_CRC_ERROR - The log record meta data failed CRC verification.
            //  STATUS_BUFFER_TOO_SMALL - Internal record metadata indicates a record too large
            //  STATUS_DATA_ERROR - Data on disk is not a valid log record.
            //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
            //
            virtual void
            StartReadContaining(
                /* [in] */ KtlLogAsn SpecifiedRecordAsn,
                /* [out][optional] */ KtlLogAsn* RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
                /* [out] */ std::uint32_t& MetaDataLength,
                /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                /* [out] */ KIoBuffer::SPtr& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            ReadContainingAsync(
                /* [in] */ KtlLogAsn SpecifiedRecordAsn,
                /* [out][optional] */ KtlLogAsn* RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
                /* [out] */ std::uint32_t& MetaDataLength,
                /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                /* [out] */ KIoBuffer::SPtr& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncReadContext(/* [out] */ AsyncReadContext::SPtr& Context) = 0;

        class AsyncMultiRecordReadContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncMultiRecordReadContext>(AsyncMultiRecordReadContext*);
            AsyncMultiRecordReadContext();
            ~AsyncMultiRecordReadContext() override;

        public:
            using SPtr = KSharedPtr<AsyncMultiRecordReadContext>;
            using CSPtr = KSharedPtr<AsyncMultiRecordReadContext const>;

            //
            // This method asynchronously reads an one or more logical
            // log records from the offset of the RecordAsn forward.
            // Record data is returned from subsequent records into the Metadata and IoBuffers
            // are until they are filled.
            //
            // NOTE: This is only valid when using logical log streams
            //
            //
            // Parameters:
            //
            //  RecordAsn - Supplies the Asn (Application-assigned Sequence Number) of the record.
            //
            //  MetaDataBuffer - Returns filled with the meta data buffer block of the record.
            //
            //  IoBuffer - Returns filled with the IoBuffer part of the record.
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
            //  STATUS_CRC_ERROR - The log record meta data failed CRC verification.
            //  STATUS_BUFFER_TOO_SMALL - Internal record metadata indicates a record too large
            //  STATUS_DATA_ERROR - Data on disk is not a valid log record.
            //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
            //
            virtual void
            StartRead(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [in][out] */ KIoBuffer& MetaDataBuffer,
                /* [in][out] */ KIoBuffer& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            ReadAsync(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [in][out] */ KIoBuffer& MetaDataBuffer,
                /* [in][out] */ KIoBuffer& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncMultiRecordReadContext(/* [out] */ AsyncMultiRecordReadContext::SPtr& Context) = 0;

        enum RecordDisposition : std::uint32_t
        {
            eDispositionPending = 0,    // The log record is being written to a stable storage.
            eDispositionPersisted = 1,  // The log record has been persisted on a stable storage.
            eDispositionNone = 2,       // The log record does not exist.
        };

        class AsyncQueryRecordContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncQueryRecordContext>(AsyncQueryRecordContext*);
            AsyncQueryRecordContext();
            ~AsyncQueryRecordContext() override;

        public:
            using SPtr = KSharedPtr<AsyncQueryRecordContext>;
            using CSPtr = KSharedPtr<AsyncQueryRecordContext const>;

            //
            // This method asynchronously queries the meta data information of a specific log record.
            // For the current version, record meta data is assumed to be small enough
            // to fit into memory.
            //
            // Parameters:
            //
            //  RecordAsn - Supplies the Asn of the record.
            //
            //  Version - Optionally returns the version number of the record.
            //
            //  Disposition - Optionally returns the current disposition of the record.
            //
            //
            //  ParentAsyncContext - Supplies an optional parent async context.
            //
            //  CallbackPtr - Supplies an optional callback delegate to be notified
            //      when a notification event occurs
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //
            virtual void
            StartQueryRecord(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
                /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
                /* [out][optional] */ std::uint32_t* const IoBufferSize,
                /* [out][optional] */ std::uint64_t* const DebugInfo,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
            };

        virtual ktl::StatusCode
        CreateAsyncQueryRecordContext(/* [out] */ AsyncQueryRecordContext::SPtr& Context) = 0;

        struct RecordMetadata
        {
            KtlLogAsn                       Asn;
            std::uint64_t                       Version;
            KtlLogStream::RecordDisposition Disposition;
            std::uint32_t                           Size;
            std::int64_t                        Debug_LsnValue;
        };

        class AsyncQueryRecordsContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncQueryRecordsContext>(AsyncQueryRecordsContext*);
            AsyncQueryRecordsContext();
            ~AsyncQueryRecordsContext() override;

        public:
            using SPtr = KSharedPtr<AsyncQueryRecordsContext>;
            using CSPtr = KSharedPtr<AsyncQueryRecordsContext const>;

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
            //  ParentAsyncContext - Supplies an optional parent async context.
            //
            //  CallbackPtr - Supplies an optional callback delegate to be notified
            //      when a notification event occurs
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //
            virtual void
            StartQueryRecords(
                /* [in] */ KtlLogAsn LowestAsn,
                /* [in] */ KtlLogAsn HighestAsn,
                /* [in] */ KArray<RvdLogStream::RecordMetadata>& ResultsArray,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
            };

        virtual ktl::StatusCode
        CreateAsyncQueryRecordsContext(/* [out] */ AsyncQueryRecordsContext::SPtr& Context) = 0;

        class AsyncTruncateContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncTruncateContext>(AsyncTruncateContext*);
            AsyncTruncateContext();
            ~AsyncTruncateContext() override;

        public:
            using SPtr = KSharedPtr<AsyncTruncateContext>;
            using CSPtr = KSharedPtr<AsyncTruncateContext const>;

            //
            // This method requests asynchronous truncation of a log
            // stream. Truncation will occur in the background,
            // potentially after the call returns.
            //
            // If there is enough log space, the caller would like to keep all records
            // whose Asn's are higher than PreferredTruncationPoint. If there is not enough space,
            // any record with an Asn strictly less than or equal to TruncationPoint can be truncated.
            //
            //
            // Parameters:
            //
            //  TruncationPoint - Supplies the highest Asn that can be truncated.
            //
            //  PreferredTruncationPoint - Supplies the preferred log truncation point.
            //      PreferredTruncationPoint is normally lower than TruncationPoint.
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //
            virtual void
            Truncate(
                /* [in] */ KtlLogAsn TruncationPoint,
                /* [in] */ KtlLogAsn PreferredTruncationPoint
            ) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncTruncateContext(/* [out] */ AsyncTruncateContext::SPtr& Context) = 0;

        class AsyncStreamNotificationContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncStreamNotificationContext>(AsyncStreamNotificationContext*);
            AsyncStreamNotificationContext();
            ~AsyncStreamNotificationContext() override;

        public:
            using SPtr = KSharedPtr<AsyncStreamNotificationContext>;
            using CSPtr = KSharedPtr<AsyncStreamNotificationContext const>;

            //
            // This method starts an async which completes when a
            // specific stream threshold has been reached. The async is
            // completed once when the threshold is reached. If the
            // caller would like a subsequent completion it needs to
            // Reuse() and start the async again.
            //
            // Note that a stream will not be destructed properly if
            // there is an AsyncStreamNotificationContext pending and
            // the stream was not first closed
            //
            // Supported ThresholdTypeEnum Values:
            //
            //    LogSpaceUtilization - this specifies that when usage
            //    of log space for the stream crosses a value that the
            //    async is completed. ThresholdValue specifies the
            //    percentage of log space used that triggers
            //    completion. Threshold value must be an integer
            //    between 0 and 99.
            //
            // Parameters:
            //
            //  ThresholdType - Supplies the type of threshold
            //      that should trigger this completion
            //
            //  ThresholdValue - Supplies the value for the threshold
            //      type to trigger this completion
            //
            //  ParentAsyncContext - Supplies an optional parent async context.
            //
            //  CallbackPtr - Supplies an optional callback delegate to be notified
            //      when a notification event occurs
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //

            enum ThresholdTypeEnum { LogSpaceUtilization };

            virtual void
            StartWaitForNotification(
                /* [in] */ ThresholdTypeEnum ThresholdType,
                /* [in] */ std::uint64_t ThresholdValue,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
            };

        virtual ktl::StatusCode
        CreateAsyncStreamNotificationContext(/* [out] */ AsyncStreamNotificationContext::SPtr& Context) = 0;

        class AsyncWriteMetadataContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncWriteMetadataContext>(AsyncWriteMetadataContext*);
            AsyncWriteMetadataContext();
            ~AsyncWriteMetadataContext() override;

        public:
            using SPtr = KSharedPtr<AsyncWriteMetadataContext>;
            using CSPtr = KSharedPtr<AsyncWriteMetadataContext const>;

            //
            // This method asynchronously writes the per stream metadata data
            //
            // Parameters:
            //
            //  MetaDataBuffer - Supplies meta data buffer block of the stream.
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
            //  STATUS_BUFFER_OVERFLOW       - The meta data buffer size exceeds the size limit.
            //  STATUS_DELETE_PENDING        - The Stream is in the process of being deleted.
            //  K_STATUS_LOG_STRUCTURE_FAULT - Underlying LOG file has a potential structural fault
            //
            virtual void
            StartWriteMetadata(
                /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncWriteMetadataContext(/* [out] */ AsyncWriteMetadataContext::SPtr& Context) = 0;

        class AsyncReadMetadataContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncReadMetadataContext>(AsyncReadMetadataContext*);
            AsyncReadMetadataContext();
            ~AsyncReadMetadataContext() override;

        public:
            using SPtr = KSharedPtr<AsyncReadMetadataContext>;
            using CSPtr = KSharedPtr<AsyncReadMetadataContext const>;

            //
            // This method asynchronously reads the per stream meta
            // data.  The meta data buffer is allocated by the logger.
            // Caller of this method should release the buffers when they are no longer needed.
            //
            // Parameters:
            //
            //  MetaDataBuffer - Returns the meta data buffer block of the stream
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
            //  STATUS_CRC_ERROR - The log record meta data failed CRC verification.
            //  STATUS_BUFFER_TOO_SMALL - Internal record metadata indicates a record too large
            //  STATUS_DATA_ERROR - Data on disk is not a valid log record.
            //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
            //
            virtual void
            StartReadMetadata(
                /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncReadMetadataContext(/* [out] */ AsyncReadMetadataContext::SPtr& Context) = 0;

        class AsyncIoctlContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncIoctlContext>(AsyncIoctlContext*);
            AsyncIoctlContext();
            ~AsyncIoctlContext() override;

        public:
            using SPtr = KSharedPtr<AsyncIoctlContext>;
            using CSPtr = KSharedPtr<AsyncIoctlContext const>;

            //
            // This method asynchronously sends a control message to
            // the stream object. Certain stream objects may support
            // different control codes depending upon the LogStreamType
            // used to create the log streams. The format for the
            // requests are defined by a contract between the caller
            // and the LogStreamType; the contents of the call are
            // opaque to the other layers.
            //
            // LogicalLogStreamType control are defined in klogicallog.h
            //
            // Parameters:
            //
            //  ControlCode is a ULONG value that specifies which
            //  operation the log stream type should perform.
            //
            //  InBuffer is an optional input buffer whose contents
            //  depend upon the ControlCode
            //
            //  OutBuffer is the output buffer whose contents
            //  depend upon the ControlCode
            //
            //  Result is a ULONG that describes the result of the
            //  Ioctl
            //
            //  ParentAsyncContext - Supplies an optional parent async context.
            //
            //  CallbackPtr - Supplies an optional callback delegate to be notified
            //      when the read completes.
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //  STATUS_INVALID_PARAMETER - A parameter passed is incorrect
            //  STATUS_DELETE_PENDING - The Stream is in the process of being deleted.
            //
            virtual void
            StartIoctl(
                /* [in] */ std::uint32_t ControlCode,
                /* [in][optional] */ KBuffer* const InBuffer,
                /* [out] */ std::uint32_t& Result,
                /* [out] */ KBuffer::SPtr& OutBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            IoctlAsync(
                /* [in] */ std::uint32_t ControlCode,
                /* [in][optional] */ KBuffer* const InBuffer,
                /* [out] */ std::uint32_t& Result,
                /* [out] */ KBuffer::SPtr& OutBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncIoctlContext(/* [out] */ AsyncIoctlContext::SPtr& Context) = 0;

        typedef KDelegate<void(
            KAsyncContextBase* const,           // Parent; can be nullptr
            KtlLogStream&,                      // Log Stream instance
            ktl::StatusCode                            // Completion status of the Close
            )> CloseCompletionCallback;

        virtual ktl::StatusCode StartClose(
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) = 0;

        virtual ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
};

//
// An KtlLogContainer object is a container of many logically separated log streams.
// It manages the log container in terms of physical space, cache, etc.
//
// Once a client gets an SPtr to a KtlLogContainer object, the log is already mounted.
// It does not have to and cannot call mount(). Only the KtlLogManager
// can mount a physical log.
//
class KtlLogContainer : public KObject<KtlLogContainer>, public KShared<KtlLogContainer>
{
    protected:
        friend class KShared<KtlLogContainer>;
        friend void ::_delete<KtlLogContainer>(KtlLogContainer*);
        KtlLogContainer();
        virtual ~KtlLogContainer();
        KtlLogContainer(KtlLogContainer const&) = delete;
        KtlLogContainer& operator=(KtlLogContainer const&) = delete;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<KtlLogContainer>;
        using CSPtr = KSharedPtr<KtlLogContainer const>;

        //
        // This method returns a boolean that if TRUE, indicates that
        // the log container is in a functional and usable state. If FALSE
        // then the stream is not.
        //
        virtual
        bool IsFunctional() = 0;

        //
        // Define constants for throttling log container usage.
        //
        static constexpr std::uint32_t MinimumThrottleAmountInBytes = 16 * 1024 * 1024;  // 16MB

        class AsyncCreateLogStreamContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncCreateLogStreamContext>(AsyncCreateLogStreamContext*);
            AsyncCreateLogStreamContext();
            ~AsyncCreateLogStreamContext() override;

        public:
            using SPtr = KSharedPtr<AsyncCreateLogStreamContext>;
            using CSPtr = KSharedPtr<AsyncCreateLogStreamContext const>;

            //
            // Log creation flags
            //
            static constexpr std::uint32_t FlagSparseFile = 1;

            //
            // This method asynchronously create a new log stream.
            //
            // Parameters:
            //
            //  LogStreamId - Supplies the log stream KGuid id.
            //
            //  LogStreamType - Supplies the type of log stream.
            //      Different log stream types have different
            //      behaviors.
            //
            //           LogicalLogLogStreamType is used for the SF
            //           logical log and implements specific behaviors.
            //
            //  LogStreamAlias - An optional string that may serve as
            //      an alias for the LogStreamId
            //
            //
            //  Path - An optional path in which to create the files
            //         associated with the log stream.
            //
            //  SecurityDescriptor - A buffer that contains a security
            //         descriptor to associate with the log stream.
            //
            //  MaximumMetaDataLength - Supplies the maximum number of bytes
            //      that will be consumed by per-stream meta data for this
            //      stream.
            //
            //  MaximumStreamSize - Supplies the maximum number of
            //      record data and metadata that can be stored in the
            //      stream.
            //  MaximumRecordSize - Supplies the maximum number of
            //      bytes that can be part of a log record.
            //
            //  LogStream - Returns a pointer to a KTL log stream
            //      object. When the last reference to this is removed the
            //      LogStream will be closed.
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
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
                /* [in][optional] */ const KString::CSPtr& Path,
                /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
                /* [in] */ std::uint32_t MaximumMetaDataLength,
                /* [in] */ std::int64_t MaximumStreamSize,
                /* [in] */ std::uint32_t MaximumRecordSize,
                /* [out] */ KtlLogStream::SPtr& LogStream,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual void
            StartCreateLogStream(
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [in] */ const KtlLogStreamType& LogStreamType,
                /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
                /* [in][optional] */ const KString::CSPtr& Path,
                /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
                /* [in] */ std::uint32_t MaximumMetaDataLength,
                /* [in] */ std::int64_t MaximumStreamSize,
                /* [in] */ std::uint32_t MaximumRecordSize,
                /* [out] */ KtlLogStream::SPtr& LogStream,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual void
            StartCreateLogStream(
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [in] */ const KtlLogStreamType& LogStreamType,
                /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
                /* [in][optional] */ const KString::CSPtr& Path,
                /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
                /* [in] */ std::uint32_t MaximumMetaDataLength,
                /* [in] */ std::int64_t MaximumStreamSize,
                /* [in] */ std::uint32_t MaximumRecordSize,
                /* [in] */ std::uint32_t Flags,
                /* [out] */ KtlLogStream::SPtr& LogStream,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            CreateLogStreamAsync(
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [in] */ const KtlLogStreamType& LogStreamType,
                /* [in][optional] */ const KString::CSPtr& LogStreamAlias,
                /* [in][optional] */ const KString::CSPtr& Path,
                /* [in][optional] */ KBuffer::SPtr& SecurityDescriptor,
                /* [in] */ std::uint32_t MaximumMetaDataLength,
                /* [in] */ std::int64_t MaximumStreamSize,
                /* [in] */ std::uint32_t MaximumRecordSize,
                /* [in] */ std::uint32_t Flags,
                /* [out] */ KtlLogStream::SPtr& LogStream,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) = 0;

        class AsyncDeleteLogStreamContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncDeleteLogStreamContext>(AsyncDeleteLogStreamContext*);
            AsyncDeleteLogStreamContext();
            ~AsyncDeleteLogStreamContext() override;

        public:
            using SPtr = KSharedPtr<AsyncDeleteLogStreamContext>;
            using CSPtr = KSharedPtr<AsyncDeleteLogStreamContext const>;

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
            //  STATUS_NOT_FOUND - The specified log stream does not exist.
            //
            //  NOTES: This operation is potentially long running in that it will not complete (successfully)
            //         until any interest in the underlying KtlLogStream instance has been released - the point
            //         at which time that such KtlLogStream instance would normally close - meaning all refs, both
            //         direct (via Open/Create log stream apis) and indirect (KtlLogStream::Async*Contexts),
            //         have been released. Only then will the such an outstanding StartDeleteLogStream operation complete.
            //
            virtual void
            StartDeleteLogStream(
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            DeleteLogStreamAsync(
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) = 0;

        class AsyncOpenLogStreamContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncOpenLogStreamContext>(AsyncOpenLogStreamContext*);
            AsyncOpenLogStreamContext();
            ~AsyncOpenLogStreamContext() override;

        public:
            using SPtr = KSharedPtr<AsyncOpenLogStreamContext>;
            using CSPtr = KSharedPtr<AsyncOpenLogStreamContext const>;

            //
            //
            // This method opens an existing log stream. Use
            // CloseLogStream() to close access to the log stream.
            //
            // Parameters:
            //
            //  LogStreamId - Supplies the log stream KGuid id.
            //
            //  MaximumMetaDataSize - Returns the maximum number of
            //      bytes that can be accommodated in the per-stream
            //      metadata.
            //
            //  LogStream - Returns a pointer to a KTL log stream
            //      object. When the last reference to this is removed the
            //      LogStream will be closed.
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //
            //  STATUS_NOT_FOUND - The specified log stream does not exist.
            //
            //  STATUS_DELETE_PENDING - Subject Stream is in the process of being deleted
            //
            virtual void
            StartOpenLogStream(
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [out] */ std::uint32_t* MaximumMetaDataSize,
                /* [out] */ KtlLogStream::SPtr& LogStream,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            OpenLogStreamAsync(
                /* [in] */ const KtlLogStreamId& LogStreamId,
                /* [out] */ std::uint32_t* MaximumMetaDataSize,
                /* [out] */ KtlLogStream::SPtr& LogStream,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) = 0;

        //
        // Length of the alias name is limited to 128 characters
        //
        static constexpr std::uint32_t MaxAliasLength = 128;

        class AsyncAssignAliasContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncAssignAliasContext>(AsyncAssignAliasContext*);
            AsyncAssignAliasContext();
            ~AsyncAssignAliasContext() override;

        public:
            using SPtr = KSharedPtr<AsyncAssignAliasContext>;
            using CSPtr = KSharedPtr<AsyncAssignAliasContext const>;

                //
                // This method asynchronously assigns a string that serves
                // as an alias to the LogStreamId. The alias can be
                // resolved to the LogStreamId using the
                // AsyncResolveAliasContext. The alias can be remove
                // using the AsyncRemoveAliasContext.
                // If the stream already has an alias that alias is overwritten.
                //
                // Parameters:
                //
                //  Alias - the alias to associate with the Log stream id
                //
                //  LogStreamId - the log stream id to associate with the alias
                //
                //  ParentAsyncContext - Supplies an optional parent async context.
                //
                //  CallbackPtr - Supplies an optional callback delegate to be notified
                //      when the read completes.
                //
                // Completion status:
                //
                //  STATUS_SUCCESS - The operation completed successfully.
                //
                virtual void
                StartAssignAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in] */ KtlLogStreamId LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                AssignAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in] */ KtlLogStreamId LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncAssignAliasContext(/* [out] */ AsyncAssignAliasContext::SPtr& Context) = 0;

        class AsyncRemoveAliasContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncRemoveAliasContext>(AsyncRemoveAliasContext*);
            AsyncRemoveAliasContext();
            ~AsyncRemoveAliasContext() override;

        public:
            using SPtr = KSharedPtr<AsyncRemoveAliasContext>;
            using CSPtr = KSharedPtr<AsyncRemoveAliasContext const>;

                //
                // This method asynchronously removes a string that serves
                // as an alias to the LogStreamId.
                //
                // Parameters:
                //
                //  Alias - the alias to remove association with the Log stream id
                //
                //  ParentAsyncContext - Supplies an optional parent async context.
                //
                //  CallbackPtr - Supplies an optional callback delegate to be notified
                //      when the read completes.
                //
                // Completion status:
                //
                //  STATUS_SUCCESS - The operation completed successfully.
                //  STATUS_NOT_FOUND - An alias to remove was not found
                //
                virtual void
                StartRemoveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                RemoveAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncRemoveAliasContext(/* [out] */ AsyncRemoveAliasContext::SPtr& Context) = 0;

        class AsyncResolveAliasContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncResolveAliasContext>(AsyncResolveAliasContext*);
            AsyncResolveAliasContext();
            ~AsyncResolveAliasContext() override;

        public:
            using SPtr = KSharedPtr<AsyncResolveAliasContext>;
            using CSPtr = KSharedPtr<AsyncResolveAliasContext const>;

                //
                // This method asynchronously resolves the alias to the
                // LogStreamId if the alias had been previously set by
                // the AsyncAssignAliasContext
                //
                // Parameters:
                //
                //  Alias - the alias to associate with the log stream id
                //
                //  LogStreamId - returns the log stream id associated with the alias
                //
                //  ParentAsyncContext - Supplies an optional parent async context.
                //
                //  CallbackPtr - Supplies an optional callback delegate to be notified
                //      when the read completes.
                //
                // Completion status:
                //
                //  STATUS_SUCCESS - The operation completed successfully.
                //  STATUS_NOT_FOUND - An alias for the log stream id was not found
                //
                virtual void
                StartResolveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [out] */ KtlLogStreamId* LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                ResolveAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [out] */ KtlLogStreamId* LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncResolveAliasContext(/* [out] */ AsyncResolveAliasContext::SPtr& Context) = 0;

        class AsyncEnumerateStreamsContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncEnumerateStreamsContext>(AsyncEnumerateStreamsContext*);
            AsyncEnumerateStreamsContext();
            ~AsyncEnumerateStreamsContext() override;

        public:
            using SPtr = KSharedPtr<AsyncEnumerateStreamsContext>;
            using CSPtr = KSharedPtr<AsyncEnumerateStreamsContext const>;

                //
                // This method asynchronously resolves the alias to the
                // LogStreamId if the alias had been previously set by
                // the AsyncAssignAliasContext
                //
                // Parameters:
                //
                //  LogStreamIds - returns array of log stream ids
                //                 representing streams in the container
                //
                //  ParentAsyncContext - Supplies an optional parent async context.
                //
                //  CallbackPtr - Supplies an optional callback delegate to be notified
                //      when the read completes.
                //
                // Completion status:
                //
                //  STATUS_SUCCESS - The operation completed successfully.
                //  STATUS_NOT_FOUND - An alias for the log stream id was not found
                //
                virtual void
                StartEnumerateStreams(
                    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                EnumerateStreamsAsync(
                    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncEnumerateStreamsContext(/* [out] */ AsyncEnumerateStreamsContext::SPtr& Context) = 0;

        typedef KDelegate<void(
            KAsyncContextBase* const,           // Parent; can be nullptr
            KtlLogContainer&,                   // Log Container instance
            ktl::StatusCode                            // Completion status of the Close
            )> CloseCompletionCallback;

        virtual ktl::StatusCode StartClose(
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) = 0;

        virtual ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
};

//
// The KtlLogManager object is the root entry into the Ktl log system instance.
// All other Ktl log objects are created directly or indirectly
// through the KtlLogManager interface.
//
// There is typically one global KtlLogManager per machine/process.
// This is to ensure singleton properties of all other objects
// created through the KtlLogManager interface. This singleton property
// is important to coordinate all I/Os from different log users
// to the same physical log, maintain log LSN consistency etc. It is the
// responsibility of the user of the KtlLog facility to manage the lifetime
// of KtlLogManager instances in order to maintain this property.
//
class KtlLogManager : public KAsyncServiceBase
{
    protected:
        friend void ::_delete<KtlLogManager>(KtlLogManager*);
        KtlLogManager();
        ~KtlLogManager() override;

    public:
        using SPtr = KSharedPtr<KtlLogManager>;
        using CSPtr = KSharedPtr<KtlLogManager const>;

        //
        // This is the maximum length in characters for the pathname of a container or stream
        //
        static constexpr std::uint32_t MaxPathnameLengthInChar = 296;
        static constexpr std::uint32_t FlagSparseFile = 1;

        //
        // Factory for creation of KtlLogManager Service instances.
        //
        // Service is opened and closed using KAsyncServiceBase functionality (see
        // KasyncService.h).
        //
        // To use the KtlLogManager you would do the following:
        //
        //     1. KtlLogManager::Create() to create an instance
        //     2. KtlLogManager::StartOpenLogManager() to initialize the log manager.
        //        When the OpenCompletionCallback is invoked, the log manager is
        //        ready for use.
        //     3. KtlLogManager::CloseLogManager() to shutdown the log manager.
        //        CloseCompletionCallback is invoked when the log
        //        manager and all log containers and log streams and
        //        log operations are shutdown.
        //
        static ktl::StatusCode
        CreateInproc(/* [in] */ std::uint32_t AllocationTag, /* [in] */ KAllocator& Allocator, /* [out] */ KtlLogManager::SPtr& Result);

        static ktl::StatusCode
        CreateDriver(/* [in] */ std::uint32_t AllocationTag, /* [in] */ KAllocator& Allocator, /* [out] */ KtlLogManager::SPtr& Result);

        virtual ktl::StatusCode
        StartOpenLogManager(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr) = 0;

        virtual ktl::Awaitable<ktl::StatusCode>
        OpenLogManagerAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr) = 0;

        virtual ktl::StatusCode
        StartCloseLogManager(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr) = 0;

        virtual ktl::Awaitable<ktl::StatusCode>
        CloseLogManagerAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync) = 0;

        class AsyncCreateLogContainer : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncCreateLogContainer>(AsyncCreateLogContainer*);
            AsyncCreateLogContainer();
            ~AsyncCreateLogContainer() override;

        public:
            using SPtr = KSharedPtr<AsyncCreateLogContainer>;
            using CSPtr = KSharedPtr<AsyncCreateLogContainer const>;

                //
                // This method asynchronously create a new log container.
                // Once it completes, the log container is created and formatted appropriately.
                //
                // Parameters:
                //      DiskId              - Supplies KGuid ID of the disk on which the log will reside.
                //      Path                - Supplies fully qualified pathname to the logger file
                //      LogContainerId      - Supplies ID of the log.
                //      LogSize             - Supplies the desired size of the log container in bytes.
                //      MaximumRecordSize   - Supplies the maximum size of a record that can be written to a stream in
                //                            the log container
                //      MaximumNumberStreams- Supplies the maximum number of streams that can be created in the log container
                //      Flags               - Supplies flags used to affect how log container file is created. Valid
                //                            values are 0 or FlagSparseFile
                //      ParentAsyncContext  - Supplies an optional parent async context.
                //      CallbackPtr         - Supplies an optional callback delegate to be notified
                //                            when the log is created on disk.
                //
                // Returns:
                //      LogContainer        - Returns pointer to the log container object. When the last reference to the
                //                            log container is released then the log container is closed.
                //
                // Completion status:
                //      STATUS_SUCCESS                  - The operation completed successfully.
                //      STATUS_OBJECT_NAME_COLLISION    - A log with the same {DiskId, LogContainerId} already exists.
                //
                virtual void
                StartCreateLogContainer(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual void
                StartCreateLogContainer(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual void
                StartCreateLogContainer(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual void
                StartCreateLogContainer(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;

                virtual ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncCreateLogContainerContext(/* [out] */ AsyncCreateLogContainer::SPtr& Context) = 0;

        class AsyncOpenLogContainer : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncOpenLogContainer>(AsyncOpenLogContainer*);
            AsyncOpenLogContainer();
            ~AsyncOpenLogContainer() override;

        public:
            using SPtr = KSharedPtr<AsyncOpenLogContainer>;
            using CSPtr = KSharedPtr<AsyncOpenLogContainer const>;

            //
            // This method asynchronously opens an existing log.
            // Once it completes, the returned log object has finished its
            // crash recovery and is ready to use.
            //
            // Parameters:
            //
            //      DiskId              - Supplies KGuid ID of the disk on which the log resides.
            //      Path                - Supplies fully qualified pathname to the logger file
            //      LogContainerId      - Supplies ID of the log container.
            //      LogContainer        - Returns a pointer to the log container object
            //      ParentAsyncContext  - Supplies an optional parent async context.
            //      CallbackPtr         - Supplies an optional callback delegate to be notified
            //                            when the log is opened and ready to use.
            //
            // Completion status:
            //      STATUS_SUCCESS                  - The operation completed successfully.
            //      STATUS_NOT_FOUND                - The speficied log does not exist.
            //      STATUS_CRC_ERROR                - The log file failed CRC verification.
            //      K_STATUS_LOG_STRUCTURE_FAULT    - The log file's structure is incorrect
            //      K_STATUS_LOG_INVALID_LOGID      - The log file's structure's log container id is incorrect
            //
            virtual void
            StartOpenLogContainer(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [out] */ KtlLogContainer::SPtr& LogContainer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [out] */ KtlLogContainer::SPtr& LogContainer) = 0;

            virtual void
            StartOpenLogContainer(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [out] */ KtlLogContainer::SPtr& LogContainer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [out] */ KtlLogContainer::SPtr& LogContainer) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncOpenLogContainerContext(/* [out] */ AsyncOpenLogContainer::SPtr& Context) = 0;

        class AsyncDeleteLogContainer : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncDeleteLogContainer>(AsyncDeleteLogContainer*);
            AsyncDeleteLogContainer();
            ~AsyncDeleteLogContainer() override;

        public:
            using SPtr = KSharedPtr<AsyncDeleteLogContainer>;
            using CSPtr = KSharedPtr<AsyncDeleteLogContainer const>;

            //
            // This method asynchronously deletes an existing log.
            //
            // Parameters:
            //
            //      DiskId              - Supplies KGuid ID of the disk on which the log resides.
            //      Path                - Supplies fully qualified pathname to the logger file
            //      LogContainerId      - Supplies ID of the log.
            //      ParentAsyncContext  - Supplies an optional parent async context.
            //      CallbackPtr         - Supplies an optional callback delegate to be notified
            //                            when the log is deleted.
            //
            // Completion status:
            //      STATUS_SUCCESS      - The operation completed successfully.
            //      STATUS_NOT_FOUND    - The speficied log does not exist.
            //

            virtual void
            StartDeleteLogContainer(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual void
            StartDeleteLogContainer(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;

            virtual ktl::Awaitable<ktl::StatusCode>
            DeleteLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncDeleteLogContainerContext(/* [out] */ AsyncDeleteLogContainer::SPtr& Context) = 0;

        class AsyncEnumerateLogContainers : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncEnumerateLogContainers>(AsyncEnumerateLogContainers*);
            AsyncEnumerateLogContainers();
            ~AsyncEnumerateLogContainers() override;

        public:
            using SPtr = KSharedPtr<AsyncEnumerateLogContainers>;
            using CSPtr = KSharedPtr<AsyncEnumerateLogContainers const>;

            // This method asynchronously enumerates all log containers
            // on a disk. The list of log containers includes those log
            // containers created as a consequence of creating a
            // destaged logical log as well as those log containers
            // created on this disk by other applications.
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
            StartEnumerateLogContainers(
                /* [in] */ const KGuid& DiskId,
                /* [out] */ KArray<KtlLogContainerId>& LogIdArray,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncEnumerateLogContainersContext(/* [out] */ AsyncEnumerateLogContainers::SPtr& Context)= 0;

        typedef enum
        {
            ConfigureSharedLogContainerSettings,
            ConfigureMemoryThrottleLimits,
            ConfigureMemoryThrottleLimits2,
            QueryMemoryThrottleUsage,
            QueryDebugUnitTestInformation,
            ConfigureMemoryThrottleLimits3,
            ConfigureAcceleratedFlushLimits
        } ConfigureCode;

        //
        // ConfigureSharedLogContainerSettings
        //
        typedef struct _SharedLogContainerSettings
        {
            //
            // This is the minimum size for the shared log as enforced
            // by the configuration control code
            //
#if DBG
            static constexpr std::int64_t _DefaultLogSizeMin = 0x10000000;   // 256MB. Values lower than this are rejected by the core logger
#else
            static constexpr std::int64_t _DefaultLogSizeMin = 0x20000000;   // 512MB
#endif
            static constexpr std::int64_t _DefaultLogSize =    0x200000000;  // 8GB

            //
            // These are the minimum and maximum number of streams to
            // create the log. They are enforced by the configuration
            // control code
            //
            static constexpr std::uint32_t _DefaultMaximumNumberStreamsMin = 3 * 512;
            static constexpr std::uint32_t _DefaultMaximumNumberStreamsMax = 3 * 8192;

            opensf::utf16::code_unit Path[512];
            opensf::guid DiskId;
            KtlLogContainerId LogContainerId;
            std::int64_t LogSize;
            std::uint32_t MaximumNumberStreams;
            std::uint32_t MaximumRecordSize;
            std::uint32_t Flags;
        } SharedLogContainerSettings;

        //
        // ConfigureMemoryThrottleLimits
        //
        typedef struct _MemoryThrottleLimits
        {
            //
            // This is the default, minimum and maximum value for the timer that flushes the
            // write memory buffers after a period of inactivity.
            //
            static constexpr std::uint32_t _DefaultPeriodicFlushTimeInSec = 1 * 60;
            static constexpr std::uint32_t _DefaultPeriodicFlushTimeInSecMin = 15;
            static constexpr std::uint32_t _DefaultPeriodicFlushTimeInSecMax = 5 * 60;

            //
            // This is the default, minimum and maximum value for the
            // timer interval that underlies the timer that flushes the
            // write memory buffers after a period of inactivity.
            //
            static constexpr std::uint32_t _DefaultPeriodicTimerIntervalInSec = 10;
            static constexpr std::uint32_t _DefaultPeriodicTimerIntervalInSecMin = 1;
            static constexpr std::uint32_t _DefaultPeriodicTimerIntervalInSecMax = 60;

            //
            // This value indicates that the setting has no limit
            //
            static constexpr std::int64_t _NoLimit = -1;

            //
            // These values define the default size values and
            // configuration ranges for the write buffer pool.
            // The WriteBufferMemoryPool is a pool of memory available
            // for all streams to use when allocating memory to store
            // data being coalesced into a larger record for the
            // dedicated log. The WriteBufferMemoryPool has a total
            // allocation limit which is the maximum amount of memory
            // that can be allocated at one time. If there is more
            // demand for memory above the total allocation limit then
            // allocation requests will wait until memory is freed. The
            // total allocation limit may grow whenever a stream is
            // opened and shrink when it is closed by
            // WriteBufferMemoryPoolPerStream. However the total
            // allocation limit will never grow above
            // WriteBufferMemoryPoolMax.
            //

            //
            // Default maximum and minimum value for the WriteBufferMemoryPool
            // as enforced by the configuration control.
            //
            static constexpr std::int64_t _DefaultWriteBufferMemoryPoolMax = _NoLimit;
            static constexpr std::int64_t _DefaultWriteBufferMemoryPoolMin = 0x200000000;  // 8GB
            //
            // This defines the minimum value configurable for the
            // minimum size of the WriteBufferMemoryPool
            //
            static constexpr std::int64_t _DefaultWriteBufferMemoryPoolMinMin = 0x1000000;  // 16MB

            //
            // Default size for the amount of memory to grow and shrink
            // the WriteBufferMemoryPool when a stream opens and
            // closes.
            //
            static constexpr std::int32_t     _DefaultWriteBufferMemoryPoolPerStream = 0x100000;     // 1MB
            //
            // Minimum configurable size of the amount of memory added
            // and removed to the total allocation limit for each stream open and
            // close.
            //
            static constexpr std::int32_t     _DefaultWriteBufferMemoryPoolPerStreamMin = 0x100000;     // 1MB

            //
            // When a call is made from user to kernel mode, memory is
            // pinned so that kernel mode code can use it. This is the
            // default size for  the number of bytes of memory that can
            // be pinned at one time.
            //
            static constexpr std::int64_t _DefaultPinnedMemoryLimit = _NoLimit;
#if DBG
            static constexpr std::int64_t _PinnedMemoryLimitMin = (256 * 1024);            // 256K
#else
            static constexpr std::int64_t _PinnedMemoryLimitMin = 64 * (1024 * 1024);       // 64MB
#endif

            //
            // Allocations to the WriteBufferMemoryPool may have a
            // timeout that will fail the allocation request after a
            // period of time.
            //

            //
            // This value indicates that the allocation timeout is
            // infinite.
            //
            static constexpr std::uint32_t _NoAllocationTimeoutInMs = 0;
            //
            // This value indicates that the default allocation timeout
            // should be used.
            //
            static constexpr std::uint32_t _UseDefaultAllocationTimeoutInMs = (std::uint32_t)-1;
            //
            // These are the default allocation timeout, minimum and
            // maximum values.
            //
            static constexpr std::uint32_t _DefaultAllocationTimeoutInMs = 5 * 60 * 1000;  // 5 minutes
            static constexpr std::uint32_t _DefaultAllocationTimeoutInMsMin = _NoAllocationTimeoutInMs;
            static constexpr std::uint32_t _DefaultAllocationTimeoutInMsMax = 60 * 60 * 1000;  // 60 minutes

            std::int64_t WriteBufferMemoryPoolMax;
            std::int64_t WriteBufferMemoryPoolMin;
            std::int32_t WriteBufferMemoryPoolPerStream;
            std::int64_t PinnedMemoryLimit;
            std::uint32_t PeriodicFlushTimeInSec;
            std::uint32_t PeriodicTimerIntervalInSec;
            std::uint32_t AllocationTimeoutInMs;

            // ConfigureMemoryThrottleLimits2

            static constexpr std::int64_t _DefaultMaximumDestagingWriteOutstanding = _NoLimit;
            static constexpr std::int64_t _DefaultMaximumDestagingWriteOutstandingMin = 16 * (1024 * 1024);
            std::int64_t MaximumDestagingWriteOutstanding;

            // ConfigureMemoryThrottleLimits3

            static constexpr std::uint32_t _NoSharedLogThrottleLimit = 100;      // 100% implies no throttling
            static constexpr std::uint32_t _DefaultSharedLogThrottleLimit = 90;  //  90% shared log usage
            std::uint32_t SharedLogThrottleLimit;
            std::uint32_t Reserved;

        } MemoryThrottleLimits;

        typedef struct
        {
            MemoryThrottleLimits ConfiguredLimits;
            std::int64_t CurrentAllocations;
            std::int64_t TotalAllocationLimit;
            std::int64_t PinnedMemoryAllocations;
            std::uint8_t IsUnderMemoryPressure;
        } MemoryThrottleUsage;

        typedef struct
        {
            std::int32_t PinMemoryFailureCount;
        } DebugUnitTestInformation;

        typedef struct _AcceleratedFlushLimits
        {
            static constexpr std::uint32_t AccelerateFlushActiveTimerInMsNoAction = 0;
            static constexpr std::uint32_t AccelerateFlushActiveTimerInMsMin = 1000;
            static constexpr std::uint32_t AccelerateFlushActiveTimerInMsMax = 10000;
            static constexpr std::uint32_t DefaultAccelerateFlushActiveTimerInMs = 1000;

            static constexpr std::uint32_t AccelerateFlushPassiveTimerInMsMin = 1000;
            static constexpr std::uint32_t AccelerateFlushPassiveTimerInMsMax = 60000;
            static constexpr std::uint32_t DefaultAccelerateFlushPassiveTimerInMs = 15000;

            static constexpr std::uint32_t AccelerateFlushActivePercentMin = 1;
            static constexpr std::uint32_t AccelerateFlushActivePercentMax = 99;
            static constexpr std::uint32_t DefaultAccelerateFlushActivePercent = 70;

            static constexpr std::uint32_t AccelerateFlushPassivePercentMin = 1;
            static constexpr std::uint32_t AccelerateFlushPassivePercentMax = 99;
            static constexpr std::uint32_t DefaultAccelerateFlushPassivePercent = 30;

            std::uint32_t AccelerateFlushActiveTimerInMs;
            std::uint32_t AccelerateFlushPassiveTimerInMs;
            std::uint32_t AccelerateFlushActivePercent;
            std::uint32_t AccelerateFlushPassivePercent;
        } AcceleratedFlushLimits;

        class AsyncConfigureContext : public KAsyncContextBase
        {
        protected:
            friend void ::_delete<AsyncConfigureContext>(AsyncConfigureContext*);
            AsyncConfigureContext();
            ~AsyncConfigureContext() override;

        public:
            using SPtr = KSharedPtr<AsyncConfigureContext>;
            using CSPtr = KSharedPtr<AsyncConfigureContext const>;

            //
            // This method asynchronously sends a configuration message to
            // the KtlLogManager object.
            //
            // Parameters:
            //
            //  Code is a ULONG value that specifies which
            //  configuration operation should be performed.
            //
            //  InBuffer is an optional input buffer whose contents
            //  depend upon the Code
            //
            //  OutBuffer is the output buffer whose contents
            //  depend upon the Code
            //
            //  Result is a ULONG that describes the result of the
            //  Configure
            //
            //  ParentAsyncContext - Supplies an optional parent async context.
            //
            //  CallbackPtr - Supplies an optional callback delegate to be notified
            //      when the read completes.
            //
            // Completion status:
            //
            //  STATUS_SUCCESS - The operation completed successfully.
            //  STATUS_INVALID_PARAMETER - A parameter passed is incorrect
            //
            virtual void
            StartConfigure(
                /* [in] */ std::uint32_t Code,
                /* [in][optional] */ KBuffer* const InBuffer,
                /* [out] */ std::uint32_t& Result,
                /* [out] */ KBuffer::SPtr& OutBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) = 0;
        };

        virtual ktl::StatusCode
        CreateAsyncConfigureContext(/* [out] */ AsyncConfigureContext::SPtr& Context) = 0;

    protected:
        using KAsyncContextBase::Cancel;
};

class KtlLogInformation
{
    public:
        //
        // This specifies the default log stream type if one is not
        // specified in the StartCreateLogStream()
        //
        static RvdLogStreamType const&    KtlLogDefaultStreamType()
        {
            // {B81BF9BA-CDA3-45ae-ADBB-09CAC3B11C01}
            static RvdLogStreamType const type{
                KGuid{0xb81bf9ba, 0xcda3, 0x45ae, 0xad, 0xbb, 0x09, 0xca, 0xc3, 0xb1, 0x1c, 0x01}};
            return type;
        }
};

}
