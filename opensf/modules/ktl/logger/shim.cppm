// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.logger.shim;
import std;
export import :overlay;
import opensf.ktl.trace;

export class KtlLogManagerKernel;

//************************************************************************************
//
// KtlLogStream Implementation
//
//************************************************************************************
export class KtlLogStreamKernel : public KtlLogStream
{
    private:
        friend void ::_delete<KtlLogStreamKernel>(KtlLogStreamKernel*);
        KtlLogStreamKernel();
        ~KtlLogStreamKernel() override;

    public:
        using SPtr = KSharedPtr<KtlLogStreamKernel>;
        using CSPtr = KSharedPtr<KtlLogStreamKernel const>;

        friend KtlLogContainerKernel;

        KtlLogStreamKernel(
            /* [in] */ KtlLogContainerKernel& LogContainer,
            /* [in] */ KGuid DiskId,
            /* [in] */ std::uint32_t CoreLoggerMetadataOverhead

        );

        KtlLogStreamId GetLogStreamId()
        {
            return(_LogStreamId);
        }

        OverlayStream* GetOverlayStream()
        {
            return(_BaseLogStream.RawPtr());
        }

        friend OverlayStream;

    public:
        bool IsFunctional() override ;

        void
        QueryLogStreamId(/* [out] */ KtlLogStreamId& LogStreamId) override;

        std::uint32_t
        QueryReservedMetadataSize() override ;

        class AsyncQueryRecordRangeContextKernel : public AsyncQueryRecordRangeContext
        {
            private:
                friend void ::_delete<AsyncQueryRecordRangeContextKernel>(AsyncQueryRecordRangeContextKernel*);
                AsyncQueryRecordRangeContextKernel();
                ~AsyncQueryRecordRangeContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncQueryRecordRangeContextKernel>;
                using CSPtr = KSharedPtr<AsyncQueryRecordRangeContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartQueryRecordRange(
                    /* [out][optional] */ KtlLogAsn* const LowestAsn,
                    /* [out][optional] */ KtlLogAsn* const HighestAsn,
                    /* [out][optional] */ KtlLogAsn* const LogTruncationAsn,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogAsn* _LowestAsn;
                KtlLogAsn* _HighestAsn;
                KtlLogAsn* _LogTruncationAsn;

                //
                // Members needed for functionality
                //
                bool _IsOnActiveList;
        };

        ktl::StatusCode
        CreateAsyncQueryRecordRangeContext(/* [out] */ AsyncQueryRecordRangeContext::SPtr& Context) override ;

        class AsyncReservationContextKernel : public AsyncReservationContext
        {
            protected:
                friend void ::_delete<AsyncReservationContextKernel>(AsyncReservationContextKernel*);
                AsyncReservationContextKernel();
                ~AsyncReservationContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncReservationContextKernel>;
                using CSPtr = KSharedPtr<AsyncReservationContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartExtendReservation(
                    /* [in] */ std::uint64_t ReservationSize,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartContractReservation(
                    /* [in] */ std::uint64_t ReservationSize,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartUpdateReservation(
                    /* [in] */ std::int64_t ReservationDelta,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void ReservationSizeChanged(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                std::int64_t _ReservationDelta;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncReservationContext::SPtr _BaseAsyncReservation;
                bool _IsOnActiveList;
        };

        friend KtlLogStreamKernel::AsyncReservationContextKernel;

        ktl::StatusCode
        CreateAsyncReservationContext(/* [out] */ AsyncReservationContext::SPtr& Context) override ;

        std::uint64_t
        QueryReservationSpace() override;

        class AsyncWriteContextKernel : public AsyncWriteContext
        {
            protected:
                friend void ::_delete<AsyncWriteContextKernel>(AsyncWriteContextKernel*);
                AsyncWriteContextKernel();
                ~AsyncWriteContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncWriteContextKernel>;
                using CSPtr = KSharedPtr<AsyncWriteContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartWrite(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ std::uint32_t MetaDataLength,
                    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in] */ std::uint64_t ReservationSpace,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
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
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                ktl::Awaitable<ktl::StatusCode>
                WriteAsync(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ std::uint32_t MetaDataLength,
                    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in] */ std::uint64_t ReservationSpace,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                WriteAsync(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ std::uint32_t MetaDataLength,
                    /* [in] */ const KIoBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in] */ std::uint64_t ReservationSpace,
                    /* [out] */ std::uint64_t& LogSize,
                    /* [out] */ std::uint64_t& LogSpaceRemaining,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:

                void WriteCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;
				KInstrumentedOperation _WriteOperation;

                //
                // Parameters to api
                //
                KtlLogAsn _RecordAsn;
                std::uint64_t _Version;
                std::uint32_t _MetaDataLength;
                std::uint64_t _ReservationSpace;
                KIoBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                std::uint64_t* _LogSize;
                std::uint64_t* _LogSpaceRemaining;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncWriteContext::SPtr _BaseAsyncWrite;
                bool _IsOnActiveList;
        };

        friend KtlLogStreamKernel::AsyncWriteContextKernel;

        ktl::StatusCode
        CreateAsyncWriteContext(/* [out] */ AsyncWriteContext::SPtr& Context) override ;

        class AsyncReadContextKernel : public AsyncReadContext
        {
            protected:
                friend void ::_delete<AsyncReadContextKernel>(AsyncReadContextKernel*);
                AsyncReadContextKernel();
                ~AsyncReadContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncReadContextKernel>;
                using CSPtr = KSharedPtr<AsyncReadContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartRead(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ std::uint32_t& MetaDataLength,
                    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartReadPrevious(
                    /* [in] */ KtlLogAsn NextRecordAsn,
                    /* [out][optional] */ KtlLogAsn* RecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ std::uint32_t& MetaDataLength,
                    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartReadNext(
                    /* [in] */ KtlLogAsn PreviousRecordAsn,
                    /* [out][optional] */ KtlLogAsn* RecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ std::uint32_t& MetaDataLength,
                    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartReadContaining(
                    /* [in] */ KtlLogAsn ContainingRecordAsn,
                    /* [out][optional] */ KtlLogAsn* RecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ std::uint32_t& MetaDataLength,
                    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                ktl::Awaitable<ktl::StatusCode>
                ReadContainingAsync(
                    /* [in] */ KtlLogAsn ContainingRecordAsn,
                    /* [out][optional] */ KtlLogAsn* RecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ std::uint32_t& MetaDataLength,
                    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void ReadCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogAsn _RecordAsn;
                KtlLogAsn* _ActualReadAsnPtr;
                std::uint64_t* _Version;
                std::uint32_t* _MetaDataLength;
                KIoBuffer::SPtr* _MetaDataBuffer;
                KIoBuffer::SPtr* _IoBuffer;

                //
                // Members needed for functionality
                //
                RvdLogStream::AsyncReadContext::ReadType _ReadType;
                KBuffer::SPtr _MetaDataKBuffer;
                OverlayStream::AsyncReadContext::SPtr _BaseAsyncRead;
                bool _IsOnActiveList;
        };

        friend KtlLogStreamKernel::AsyncReadContextKernel;

        ktl::StatusCode
        CreateAsyncReadContext(/* [out] */ AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextKernel : public AsyncMultiRecordReadContext
        {
            protected:
                friend void ::_delete<AsyncMultiRecordReadContextKernel>(AsyncMultiRecordReadContextKernel*);
                AsyncMultiRecordReadContextKernel();
                ~AsyncMultiRecordReadContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncMultiRecordReadContextKernel>;
                using CSPtr = KSharedPtr<AsyncMultiRecordReadContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartRead(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in][out] */ KIoBuffer& MetaDataBuffer,
                    /* [in][out] */ KIoBuffer& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                ktl::Awaitable<ktl::StatusCode>
                ReadAsync(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in][out] */ KIoBuffer& MetaDataBuffer,
                    /* [in][out] */ KIoBuffer& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void ReadCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogAsn _RecordAsn;
                KIoBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncMultiRecordReadContextOverlay::SPtr _BaseAsyncRead;
                bool _IsOnActiveList;
        };

        friend KtlLogStreamKernel::AsyncMultiRecordReadContextKernel;

        ktl::StatusCode
        CreateAsyncMultiRecordReadContext(/* [out] */ KtlLogStream::AsyncMultiRecordReadContext::SPtr& Context) override;

        class AsyncQueryRecordContextKernel : public AsyncQueryRecordContext
        {
            private:
                friend void ::_delete<AsyncQueryRecordContextKernel>(AsyncQueryRecordContextKernel*);
                AsyncQueryRecordContextKernel();
                ~AsyncQueryRecordContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncQueryRecordContextKernel>;
                using CSPtr = KSharedPtr<AsyncQueryRecordContextKernel const>;

                friend KtlLogStreamKernel;

            void
            StartQueryRecord(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
                /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
                /* [out][optional] */ std::uint32_t* const IoBufferSize,
                /* [out][optional] */ std::uint64_t* const DebugInfo,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogAsn _RecordAsn;
                std::uint64_t* _Version;
                RvdLogStream::RecordDisposition* _Disposition;
                std::uint32_t* _IoBufferSize;
                std::uint64_t* _DebugInfo;

                //
                // Members needed for functionality
                //
                bool _IsOnActiveList;
        };

        ktl::StatusCode
        CreateAsyncQueryRecordContext(/* [out] */ AsyncQueryRecordContext::SPtr& Context) override ;

        class AsyncQueryRecordsContextKernel : public AsyncQueryRecordsContext
        {
            private:
                friend void ::_delete<AsyncQueryRecordsContextKernel>(AsyncQueryRecordsContextKernel*);
                AsyncQueryRecordsContextKernel();
                ~AsyncQueryRecordsContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncQueryRecordsContextKernel>;
                using CSPtr = KSharedPtr<AsyncQueryRecordsContextKernel const>;

                friend KtlLogStreamKernel;

            void
            StartQueryRecords(
                /* [in] */ KtlLogAsn LowestAsn,
                /* [in] */ KtlLogAsn HighestAsn,
                /* [in] */ KArray<RvdLogStream::RecordMetadata>& ResultsArray,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogAsn _LowestAsn;
                KtlLogAsn _HighestAsn;
                KArray<RvdLogStream::RecordMetadata>* _ResultsArray;

                //
                // Members needed for functionality
                //
                bool _IsOnActiveList;
        };

        ktl::StatusCode
        CreateAsyncQueryRecordsContext(/* [out] */ AsyncQueryRecordsContext::SPtr& Context) override ;

        class AsyncTruncateContextKernel : public AsyncTruncateContext
        {
            protected:
                friend void ::_delete<AsyncTruncateContextKernel>(AsyncTruncateContextKernel*);
                AsyncTruncateContextKernel();
                ~AsyncTruncateContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncTruncateContextKernel>;
                using CSPtr = KSharedPtr<AsyncTruncateContextKernel const>;

                friend KtlLogStreamKernel;

                void
                Truncate(
                    /* [in] */ KtlLogAsn TruncationPoint,
                    /* [in] */ KtlLogAsn PreferredTruncationPoint) override ;

                void
                StartTruncate(
                    /* [in] */ KtlLogAsn TruncationPoint,
                    /* [in] */ KtlLogAsn PreferredTruncationPoint,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogAsn _TruncationPoint;
                KtlLogAsn _PreferredTruncationPoint;

                //
                // Members needed for functionality
                //
                bool _IsOnActiveList;
        };

        friend KtlLogStreamKernel::AsyncTruncateContextKernel;

        ktl::StatusCode
        CreateAsyncTruncateContext(/* [out] */ AsyncTruncateContext::SPtr& Context) override;

        class AsyncWriteMetadataContextKernel : public AsyncWriteMetadataContext
        {
            protected:
                friend void ::_delete<AsyncWriteMetadataContextKernel>(AsyncWriteMetadataContextKernel*);
                AsyncWriteMetadataContextKernel();
                ~AsyncWriteMetadataContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncWriteMetadataContextKernel>;
                using CSPtr = KSharedPtr<AsyncWriteMetadataContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartWriteMetadata(
                    /* [in] */ const KIoBuffer::SPtr& MetadataBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void WriteMetadataCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KIoBuffer::SPtr _MetadataBuffer;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncWriteMetadataContextOverlay::SPtr _AsyncWriteFileContext;
                bool _IsOnActiveList;
        };

        friend KtlLogStreamKernel::AsyncWriteMetadataContextKernel;

        ktl::StatusCode
        CreateAsyncWriteMetadataContext(/* [out] */ AsyncWriteMetadataContext::SPtr& Context) override;

        class AsyncReadMetadataContextKernel : public AsyncReadMetadataContext
        {
            protected:
                friend void ::_delete<AsyncReadMetadataContextKernel>(AsyncReadMetadataContextKernel*);
                AsyncReadMetadataContextKernel();
                ~AsyncReadMetadataContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncReadMetadataContextKernel>;
                using CSPtr = KSharedPtr<AsyncReadMetadataContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartReadMetadata(
                    /* [out] */ KIoBuffer::SPtr& MetadataBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void ReadMetadataCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KIoBuffer::SPtr* _MetadataBuffer;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncReadMetadataContextOverlay::SPtr _AsyncReadFileContext;
                bool _IsOnActiveList;
        };

        friend KtlLogStreamKernel::AsyncReadMetadataContextKernel;

        ktl::StatusCode
        CreateAsyncReadMetadataContext(/* [out] */ AsyncReadMetadataContext::SPtr& Context) override ;

        class AsyncIoctlContextKernel : public AsyncIoctlContext
        {
            protected:
                friend void ::_delete<AsyncIoctlContextKernel>(AsyncIoctlContextKernel*);
                AsyncIoctlContextKernel();
                ~AsyncIoctlContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncIoctlContextKernel>;
                using CSPtr = KSharedPtr<AsyncIoctlContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartIoctl(
                    /* [in] */ std::uint32_t ControlCode,
                    /* [in][optional] */ KBuffer* const InBuffer,
                    /* [out] */ std::uint32_t& Result,
                    /* [out] */ KBuffer::SPtr& OutBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                ktl::Awaitable<ktl::StatusCode>
                IoctlAsync(
                    /* [in] */ std::uint32_t ControlCode,
                    /* [in][optional] */ KBuffer* const InBuffer,
                    /* [out] */ std::uint32_t& Result,
                    /* [out] */ KBuffer::SPtr& OutBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void IoctlCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                std::uint32_t _ControlCode;
                KBuffer::SPtr _InBuffer;
                std::uint32_t* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncIoctlContextOverlay::SPtr _AsyncIoctlContext;
                bool _IsOnActiveList;

        };

        friend KtlLogStreamKernel::AsyncIoctlContextKernel;

        ktl::StatusCode
        CreateAsyncIoctlContext(/* [out] */ AsyncIoctlContext::SPtr& Context) override ;

        class AsyncCloseContextKernel : public KAsyncContextBase
        {
            protected:
                friend void ::_delete<AsyncCloseContextKernel>(AsyncCloseContextKernel*);
                AsyncCloseContextKernel();
                ~AsyncCloseContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncCloseContextKernel>;
                using CSPtr = KSharedPtr<AsyncCloseContextKernel const>;

                friend KtlLogStreamKernel;

                void BindToParent(
                    /* [in] */ KtlLogStreamKernel& LogStream
                    )
                {
                    ktl::Invariant(_LogStream == nullptr, "_LogStream == nullptr");
                    _LogStream = &LogStream;
                }

                KtlLogStreamKernel::SPtr GetLogStream()
                {
                    return(_LogStream);
                }

                void
                StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                void StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
                );

                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
                    );

            private:
                enum { Initial, StartOperationDrain, CloseOverlayStream, Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                KAsyncEvent::WaitContext::SPtr _WaitContext;
                OverlayLog::AsyncCloseLogStreamContextOverlay::SPtr _BaseAsyncCloseStream;

                //
                // Parameters to api
                //
                CloseCompletionCallback _CloseCallbackPtr;
                KAsyncContextBase* _ParentAsyncContext;
                //
                // Members needed for functionality
                //
        };

        friend KtlLogStreamKernel::AsyncCloseContextKernel;

        ktl::StatusCode
        CreateAsyncCloseContext(/* [out] */ AsyncCloseContextKernel::SPtr& Context);

        ktl::StatusCode StartClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) override;

        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

        AsyncCloseContextKernel::SPtr& GetAutoCloseContext()
        {
            return(_AutoCloseContext);
        }

        class AsyncStreamNotificationContextKernel : public AsyncStreamNotificationContext
        {
            protected:
                friend void ::_delete<AsyncStreamNotificationContextKernel>(AsyncStreamNotificationContextKernel*);
                AsyncStreamNotificationContextKernel();
                ~AsyncStreamNotificationContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncStreamNotificationContextKernel>;
                using CSPtr = KSharedPtr<AsyncStreamNotificationContextKernel const>;

                friend KtlLogStreamKernel;

                void
                StartWaitForNotification(
                    /* [in] */ ThresholdTypeEnum ThresholdType,
                    /* [in] */ std::uint64_t ThresholdValue,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                //
                // General members
                //
                KtlLogStreamKernel::SPtr _LogStream;
                ActiveContext _ActiveContext{*this};

                //
                // Parameters to api
                //
                ThresholdTypeEnum _ThresholdType;
                std::uint64_t _ThresholdValue;

                //
                // Members needed for functionality
                //
        };

        friend KtlLogStreamKernel::AsyncStreamNotificationContextKernel;

        ktl::StatusCode
        CreateAsyncStreamNotificationContext(/* [out] */ AsyncStreamNotificationContext::SPtr& Context) override;

    private:
        ktl::StatusCode
        AdjustReservationSpace(/* [in] */ std::int64_t ReservationDelta)
        {
            {
                std::lock_guard guard(_Lock);
                if ((ReservationDelta < 0) && (_ReservationSpaceHeld < (-1 * ReservationDelta)))
                {
                    //
                    // Assert if removing more than is being held
                    //
                    return(ktl::status::invalid_parameter);
                }

                _ReservationSpaceHeld += ReservationDelta;
            }
            return(ktl::status::success);
        }

        bool IsReservationSpaceAvailable(/* [in] */ std::int64_t ReservationSpace)
        {
            {
                std::lock_guard guard(_Lock);
                if (ReservationSpace > _ReservationSpaceHeld)
                {
                    return(false);
                }
            }

            return(true);
        }

        ktl::StatusCode GenerateMetadataFileName(
            /* [out] */ KWString& FileName
            );

        //
        // General routine for including an async as one running under
        // this stream. This should be called within the context's
        // Start(). It checks if the stream is still open.
        //
        ktl::StatusCode AddActiveContext(
            /* [in] */ ActiveContext& Context
        );

        //
        // This is called when the request is ready to be completed. If
        // the routine returns TRUE then the thread calling has the
        // exclusive right to complete it. If FALSE then the thread may
        // not complete it as it has been completed by another thread
        //
        bool RemoveActiveContext(
            /* [in] */ ActiveContext& Context
        );

        //
        // This will cancel all threshold contexts that are outstanding
        // with STATUS_CANCELLED
        //
        void CancelAllThresholdContexts(
        );

    public:
        //
        // This will perform a check of the threshold contexts for a
        // stream and complete those that are triggered based upon the
        // passed percentage
        //
        void CheckThresholdContexts(
            /* [in] */ std::uint32_t Percentage,
            /* [in] */ ktl::StatusCode CompletionStatus = ktl::status::success
        );

    private:
        KtlLogStreamId _LogStreamId;        // Cached value of the log stream id
        KGuid _DiskId;                      // Disk Id on which the stream lies
        OverlayStream::SPtr _BaseLogStream;

        std::mutex _Lock;
        std::int64_t _ReservationSpaceHeld;

        KSharedPtr<KtlLogContainerKernel> _LogContainer;
        ActiveContext _ActiveContext;

        KListEntry _OverlayStreamEntry;

        ActiveListNoSpinlock<ActiveContext, std::uint64_t> _ContextList;
        std::mutex _ThisLock;
        bool _IsClosed;
        bool _IsOnContainerActiveList;

        std::uint32_t _CoreLoggerMetadataOverhead;

        AsyncCloseContextKernel::SPtr _AutoCloseContext;
		KInstrumentedComponent::SPtr _WriteIC;
};

//************************************************************************************
//
// KtlLogContainer Implementation
//
//************************************************************************************

export class KtlLogContainerKernel : public KtlLogContainer
{
    private:
        friend void ::_delete<KtlLogContainerKernel>(KtlLogContainerKernel*);
        KtlLogContainerKernel();
        ~KtlLogContainerKernel() override;

    public:
        using SPtr = KSharedPtr<KtlLogContainerKernel>;
        using CSPtr = KSharedPtr<KtlLogContainerKernel const>;

        friend KtlLogManagerKernel;

        KtlLogContainerKernel(
            /* [in] */ KtlLogContainerId LogContainerId,
            /* [in] */ KGuid DiskId
        );

    public:
        bool IsFunctional() override;

        KtlLogContainerId& GetLogContainerId()
        {
            return(_LogContainerId);
        }

        class AsyncAssignAliasContextKernel : public AsyncAssignAliasContext
        {
            private:
                friend void ::_delete<AsyncAssignAliasContextKernel>(AsyncAssignAliasContextKernel*);
                AsyncAssignAliasContextKernel();
                ~AsyncAssignAliasContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncAssignAliasContextKernel>;
                using CSPtr = KSharedPtr<AsyncAssignAliasContextKernel const>;

                friend KtlLogContainerKernel;

                void
                StartAssignAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in] */ KtlLogStreamId LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            ktl::Awaitable<ktl::StatusCode>
            AssignAliasAsync(
                /* [in] */ KString::CSPtr& Alias,
                /* [in] */ KtlLogStreamId LogStreamId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void AliasAssigned(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogStreamId _LogStreamId;
                KString::CSPtr _Alias;

                //
                // Members needed for functionality
                //
                OverlayLog::AliasOperationContext::SPtr _AsyncAliasOperation;
                bool _IsOnActiveList;
        };

        friend KtlLogContainerKernel::AsyncAssignAliasContextKernel;

        ktl::StatusCode
        CreateAsyncAssignAliasContext(/* [out] */ AsyncAssignAliasContext::SPtr& Context) override ;

        class AsyncRemoveAliasContextKernel : public AsyncRemoveAliasContext
        {
            private:
                friend void ::_delete<AsyncRemoveAliasContextKernel>(AsyncRemoveAliasContextKernel*);
                AsyncRemoveAliasContextKernel();
                ~AsyncRemoveAliasContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncRemoveAliasContextKernel>;
                using CSPtr = KSharedPtr<AsyncRemoveAliasContextKernel const>;

                friend KtlLogContainerKernel;

                void
                StartRemoveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                ktl::Awaitable<ktl::StatusCode>
                RemoveAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void AliasRemoved(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KString::CSPtr _Alias;

                //
                // Members needed for functionality
                //
                OverlayLog::AliasOperationContext::SPtr _AsyncAliasOperation;
                bool _IsOnActiveList;
        };

        friend KtlLogContainerKernel::AsyncRemoveAliasContextKernel;

        ktl::StatusCode
        CreateAsyncRemoveAliasContext(/* [out] */ AsyncRemoveAliasContext::SPtr& Context) override ;

        class AsyncResolveAliasContextKernel : public AsyncResolveAliasContext
        {
            private:
                friend void ::_delete<AsyncResolveAliasContextKernel>(AsyncResolveAliasContextKernel*);
                AsyncResolveAliasContextKernel();
                ~AsyncResolveAliasContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncResolveAliasContextKernel>;
                using CSPtr = KSharedPtr<AsyncResolveAliasContextKernel const>;

                friend KtlLogContainerKernel;

                void
                StartResolveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [out] */ KtlLogStreamId* LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            ktl::Awaitable<ktl::StatusCode>
            ResolveAliasAsync(
                /* [in] */ KString::CSPtr& Alias,
                /* [out] */ KtlLogStreamId* LogStreamId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KString::CSPtr _Alias;
                KtlLogStreamId* _LogStreamId;

                //
                // Members needed for functionality
                //
                bool _IsOnActiveList;
        };

        friend KtlLogContainerKernel::AsyncAssignAliasContextKernel;

        ktl::StatusCode
        CreateAsyncResolveAliasContext(/* [out] */ AsyncResolveAliasContext::SPtr& Context) override ;

        class AsyncCreateLogStreamContextKernel : public AsyncCreateLogStreamContext
        {
            private:
                friend void ::_delete<AsyncCreateLogStreamContextKernel>(AsyncCreateLogStreamContextKernel*);
                AsyncCreateLogStreamContextKernel();
                ~AsyncCreateLogStreamContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncCreateLogStreamContextKernel>;
                using CSPtr = KSharedPtr<AsyncCreateLogStreamContextKernel const>;

                friend KtlLogContainerKernel;

                void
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
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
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
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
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
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                ktl::Awaitable<ktl::StatusCode>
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
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                enum { Initial, CreateStream } _State;

                void LogStreamCreateFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

                void LogStreamCreateCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogStreamId _LogStreamId;
                KtlLogStreamType _LogStreamType;
                KString::CSPtr _LogStreamAlias;
                KString::CSPtr _Path;
                KBuffer::SPtr _SecurityDescriptor;
                std::uint32_t _MaximumMetaDataLength;
                std::int64_t _MaximumStreamSize;
                std::uint32_t _MaximumRecordSize;
                std::uint32_t _Flags;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamKernel::SPtr _LogStream;
                OverlayLog::AsyncCreateLogStreamContextOverlay::SPtr _BaseAsyncCreateLogStream;
                bool _IsOnActiveList;
        };

        friend KtlLogContainerKernel::AsyncCreateLogStreamContextKernel;

        ktl::StatusCode
        CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) override;

        class AsyncDeleteLogStreamContextKernel : public AsyncDeleteLogStreamContext
        {
            private:
                friend void ::_delete<AsyncDeleteLogStreamContextKernel>(AsyncDeleteLogStreamContextKernel*);
                AsyncDeleteLogStreamContextKernel();
                ~AsyncDeleteLogStreamContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncDeleteLogStreamContextKernel>;
                using CSPtr = KSharedPtr<AsyncDeleteLogStreamContextKernel const>;

                friend KtlLogContainerKernel;

                void
                StartDeleteLogStream(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                ktl::Awaitable<ktl::StatusCode>
                DeleteLogStreamAsync(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void LogStreamDeleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogStreamId _LogStreamId;

                //
                // Members needed for functionality
                //
                OverlayLog::AsyncDeleteLogStreamContext::SPtr _BaseAsyncDeleteLogStream;
                bool _IsOnActiveList;
        };

        friend KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel;

        ktl::StatusCode
        CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) override;

        class AsyncOpenLogStreamContextKernel : public AsyncOpenLogStreamContext
        {
            protected:
                friend void ::_delete<AsyncOpenLogStreamContextKernel>(AsyncOpenLogStreamContextKernel*);
                AsyncOpenLogStreamContextKernel();
                ~AsyncOpenLogStreamContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncOpenLogStreamContextKernel>;
                using CSPtr = KSharedPtr<AsyncOpenLogStreamContextKernel const>;

                friend KtlLogContainerKernel;

                void
                StartOpenLogStream(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [out] */ std::uint32_t* MaximumMetaDataSize,
                    /* [out] */ KtlLogStream::SPtr& LogStream,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                ktl::Awaitable<ktl::StatusCode>
                OpenLogStreamAsync(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [out] */ std::uint32_t* MaximumMetaDataSize,
                    /* [out] */ KtlLogStream::SPtr& LogStream,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void LogStreamOpened(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KtlLogStreamId _LogStreamId;
                std::uint32_t* _MaximumMetaDataLength;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamKernel::SPtr _LogStream;
                OverlayLog::AsyncOpenLogStreamContextOverlay::SPtr _BaseAsyncOpenLogStream;
                bool _IsOnActiveList;
        };

        friend KtlLogContainerKernel::AsyncOpenLogStreamContextKernel;

        ktl::StatusCode
        CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) override;

        class AsyncEnumerateStreamsContextKernel : public AsyncEnumerateStreamsContext
        {
            protected:
                friend void ::_delete<AsyncEnumerateStreamsContextKernel>(AsyncEnumerateStreamsContextKernel*);
                AsyncEnumerateStreamsContextKernel();
                ~AsyncEnumerateStreamsContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncEnumerateStreamsContextKernel>;
                using CSPtr = KSharedPtr<AsyncEnumerateStreamsContextKernel const>;

                friend KtlLogContainerKernel;

                void
                StartEnumerateStreams(
                    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                ktl::Awaitable<ktl::StatusCode>
                EnumerateStreamsAsync(
                    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void Completion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                ActiveContext _ActiveContext;

                //
                // Parameters to api
                //
                KArray<KtlLogStreamId>* _LogStreamIds;

                //
                // Members needed for functionality
                //
                OverlayLog::AsyncEnumerateStreamsContextOverlay::SPtr _BaseAsyncEnumerateLogStreams;
                bool _IsOnActiveList;
        };

        friend KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel;

        ktl::StatusCode
        CreateAsyncEnumerateStreamsContext(/* [out] */ AsyncEnumerateStreamsContext::SPtr& Context) override;

        class AsyncCloseContextKernel : public KAsyncContextBase
        {
            protected:
                friend void ::_delete<AsyncCloseContextKernel>(AsyncCloseContextKernel*);
                AsyncCloseContextKernel();
                ~AsyncCloseContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncCloseContextKernel>;
                using CSPtr = KSharedPtr<AsyncCloseContextKernel const>;

                friend KtlLogContainerKernel;

                void BindToParent(
                    /* [in] */ KtlLogContainerKernel& LogContainer
                    )
                {
                    ktl::Invariant(_LogContainer == nullptr, "_LogContainer == nullptr");
                    _LogContainer = &LogContainer;
                }

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
                    );
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
                    );

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                enum { Initial, StartOperationDrain, CloseOverlayLog,
                       Completed, CompletedWithError } _State;

                void
                FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;

                //
                // Parameters to api
                //
                CloseCompletionCallback _CloseCallbackPtr;
                KAsyncContextBase* _ParentAsyncContext;

                //
                // Members needed for functionality
                //
                OverlayManager::AsyncCloseLogOverlay::SPtr _BaseAsyncCloseLog;
                KAsyncEvent::WaitContext::SPtr _WaitContext;
        };

        friend KtlLogContainerKernel::AsyncCloseContextKernel;

        ktl::StatusCode
        CreateAsyncCloseContext(/* [out] */ AsyncCloseContextKernel::SPtr& Context);

        ktl::StatusCode StartClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) override;

        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

        AsyncCloseContextKernel::SPtr& GetAutoCloseContext()
        {
            return(_AutoCloseContext);
        }

        //
        // General routine for including an async as one running under
        // this container. This should be called within the context's
        // Start(). It checks if the container is still open.
        //
        // This is also used by streams that are created under this
        // container. If the container is closed then this will fail
        // and the stream unable to be added to the list and the stream
        // creation/open will fail.
        //
        ktl::StatusCode AddActiveContext(
            /* [in] */ ActiveContext& Context
        );

        //
        // This is called when the request is ready to be completed. If
        // the routine returns TRUE then the thread calling has the
        // exclusive right to complete it. If FALSE then the thread may
        // not complete it as it has been completed by another thread
        //
        bool RemoveActiveContext(
            /* [in] */ ActiveContext& Context
        );

    private:
        KtlLogContainerId _LogContainerId;
        KGuid _DiskId;         // Disk Id on which the container lies
        OverlayLog::SPtr _BaseLogContainer;

        std::mutex _ThisLock;
        bool _IsClosed;
        ActiveListNoSpinlock<ActiveContext, std::uint64_t> _ContextList;

        AsyncCloseContextKernel::SPtr _AutoCloseContext;
};

//************************************************************************************
//
// KtlLogManager Implementation
//
//************************************************************************************
export class KtlLogManagerKernel : public KtlLogManager
{
    private:
        friend void ::_delete<KtlLogManagerKernel>(KtlLogManagerKernel*);
        KtlLogManagerKernel();
        ~KtlLogManagerKernel() override;

    public:
        using SPtr = KSharedPtr<KtlLogManagerKernel>;
        using CSPtr = KSharedPtr<KtlLogManagerKernel const>;

        friend KtlLogManager;

        friend KtlLogStreamKernel;

        //
        // Service stubs
        //
        ktl::StatusCode
        StartOpenLogManager(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;

        ktl::Awaitable<ktl::StatusCode>
        OpenLogManagerAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;

        ktl::StatusCode
        StartCloseLogManager(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr) override;

        ktl::Awaitable<ktl::StatusCode>
        CloseLogManagerAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync) override;

        ktl::Task OpenTask();
        ktl::Task CloseTask();

        class AsyncCreateLogContainerKernel : public AsyncCreateLogContainer
        {
            private:
                friend void ::_delete<AsyncCreateLogContainerKernel>(AsyncCreateLogContainerKernel*);
                AsyncCreateLogContainerKernel();
                ~AsyncCreateLogContainerKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncCreateLogContainerKernel>;
                using CSPtr = KSharedPtr<AsyncCreateLogContainerKernel const>;

                friend KtlLogManagerKernel;

                void
                StartCreateLogContainer(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartCreateLogContainer(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartCreateLogContainer(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartCreateLogContainer(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnCompleted(
                    ) override ;

                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void LogContainerCreated(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerKernel::SPtr _LogManager;

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                KtlLogContainerId _LogContainerId;
                std::int64_t _LogSize;
                std::uint32_t _MaximumRecordSize;
                std::uint32_t _MaximumNumberStreams;
                std::uint32_t _Flags;
                KtlLogContainer::SPtr* _ResultLogContainerPtr;

                //
                // Members needed for functionality
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                OverlayManager::AsyncCreateLogOverlay::SPtr _BaseAsyncCreateLogContainer;
        };

        friend KtlLogManagerKernel::AsyncCreateLogContainerKernel;

        ktl::StatusCode
        CreateAsyncCreateLogContainerContext(/* [out] */ AsyncCreateLogContainer::SPtr& Context) override ;

        class AsyncOpenLogContainerKernel : public AsyncOpenLogContainer
        {
            private:
                friend void ::_delete<AsyncOpenLogContainerKernel>(AsyncOpenLogContainerKernel*);
                AsyncOpenLogContainerKernel();
                ~AsyncOpenLogContainerKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncOpenLogContainerKernel>;
                using CSPtr = KSharedPtr<AsyncOpenLogContainerKernel const>;

                friend KtlLogManagerKernel;

            void
            StartOpenLogContainer(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [out] */ KtlLogContainer::SPtr& LogContainer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [out] */ KtlLogContainer::SPtr& LogContainer) override;

            void
            StartOpenLogContainer(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [out] */ KtlLogContainer::SPtr& LogContainer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [out] */ KtlLogContainer::SPtr& LogContainer) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode status
                    );

                void OpenLogContainerCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                enum { Initial, LookupLogId, OpenBaseLogContainer } _State;
                void OpenLogContainerFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

            private:
                //
                // General members
                //
                KtlLogManagerKernel::SPtr _LogManager;

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                KtlLogContainerId _LogContainerId;
                KtlLogContainer::SPtr* _ResultLogContainerPtr;

                //
                // Members needed for functionality
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                OverlayManager::AsyncOpenLogOverlay::SPtr _BaseAsyncOpenLogContainer;
                OverlayManager::AsyncQueryLogIdOverlay::SPtr _BaseAsyncQueryLogIdContainer;
        };

        friend KtlLogManagerKernel::AsyncOpenLogContainerKernel;

        ktl::StatusCode
        CreateAsyncOpenLogContainerContext(/* [out] */ AsyncOpenLogContainer::SPtr& Context) override ;

        class AsyncDeleteLogContainerKernel : public AsyncDeleteLogContainer
        {
            private:
                friend void ::_delete<AsyncDeleteLogContainerKernel>(AsyncDeleteLogContainerKernel*);
                AsyncDeleteLogContainerKernel();
                ~AsyncDeleteLogContainerKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncDeleteLogContainerKernel>;
                using CSPtr = KSharedPtr<AsyncDeleteLogContainerKernel const>;

                friend KtlLogManagerKernel;

            void
            StartDeleteLogContainer(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            void
            StartDeleteLogContainer(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            ktl::Awaitable<ktl::StatusCode>
            DeleteLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode status
                    );

                void DeleteLogContainerCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                enum { Initial, LookupLogId, DeleteBaseLogContainer } _State;
                void DeleteLogContainerFSM(
                    /* [in] */ ktl::StatusCode Status
                    );

            private:
                //
                // General members
                //
                KtlLogManagerKernel::SPtr _LogManager;

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                KtlLogContainerId _LogContainerId;

                //
                // Members needed for functionality
                //
                OverlayManager::AsyncDeleteLog::SPtr _BaseAsyncDeleteLogContainer;
                OverlayManager::AsyncQueryLogIdOverlay::SPtr _BaseAsyncQueryLogIdContainer;
        };

        friend KtlLogManagerKernel::AsyncDeleteLogContainerKernel;

        ktl::StatusCode
        CreateAsyncDeleteLogContainerContext(/* [out] */ AsyncDeleteLogContainer::SPtr& Context) override;

        class AsyncEnumerateLogContainersKernel : public AsyncEnumerateLogContainers
        {
            private:
                friend void ::_delete<AsyncEnumerateLogContainersKernel>(AsyncEnumerateLogContainersKernel*);
                AsyncEnumerateLogContainersKernel();
                ~AsyncEnumerateLogContainersKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncEnumerateLogContainersKernel>;
                using CSPtr = KSharedPtr<AsyncEnumerateLogContainersKernel const>;

                friend KtlLogManagerKernel;

            void
            StartEnumerateLogContainers(
                /* [in] */ const KGuid& DiskId,
                /* [out] */ KArray<KtlLogContainerId>& LogIdArray,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void LogContainersEnumerated(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerKernel::SPtr _LogManager;

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KArray<KtlLogContainerId>* _LogIdArray;

                //
                // Members needed for functionality
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                OverlayManager::AsyncEnumerateLogsOverlay::SPtr _BaseAsyncEnumerateLogs;
        };

        friend KtlLogManagerKernel::AsyncEnumerateLogContainersKernel;

        ktl::StatusCode
        CreateAsyncEnumerateLogContainersContext(/* [out] */ AsyncEnumerateLogContainers::SPtr& Context) override;

        class AsyncConfigureContextKernel : public AsyncConfigureContext
        {
            protected:
                friend void ::_delete<AsyncConfigureContextKernel>(AsyncConfigureContextKernel*);
                AsyncConfigureContextKernel();
                ~AsyncConfigureContextKernel() override;

            public:
                using SPtr = KSharedPtr<AsyncConfigureContextKernel>;
                using CSPtr = KSharedPtr<AsyncConfigureContextKernel const>;

                friend KtlLogManagerKernel;

                void
                StartConfigure(
                    /* [in] */ std::uint32_t Code,
                    /* [in][optional] */ KBuffer* const InBuffer,
                    /* [out] */ std::uint32_t& Result,
                    /* [out] */ KBuffer::SPtr& OutBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void ConfigureCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerKernel::SPtr _LogManager;

                //
                // Parameters to api
                //
                std::uint32_t _Code;
                KBuffer::SPtr _InBuffer;
                std::uint32_t* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality
                //
                OverlayManager::AsyncConfigureContextOverlay::SPtr _BaseAsyncConfigureContext;
        };

        friend KtlLogManagerKernel::AsyncConfigureContextKernel;

        ktl::StatusCode
        CreateAsyncConfigureContext(/* [out] */ AsyncConfigureContext::SPtr& Context) override ;

    protected:
        using KAsyncContextBase::Cancel;

        void OnServiceOpen() override ;   // StartOpen() was called and accepted; default: calls CompleteOpen(STATUS_SUCCESS)
        void OnServiceClose() override ;  // StartClose() was called and accepted; default: calls CompleteClose(STATUS_SUCCESS)
        void OnServiceReuse() override ;  // Reuse() was called; default: nothing

    public:
        static constexpr std::wstring_view _LogContainerType = L"Winfab Logical Log";

    private:
        ktl::StatusCode _FinalStatus;

        OverlayManager::SPtr _OverlayManager;

};

export class FileObjectTable
{
    FileObjectTable() = delete;

    public:
        static ktl::StatusCode CreateAndRegisterOverlayManager(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        static ktl::StatusCode StopAndUnregisterOverlayManager(
            /* [in] */ KAllocator& Allocator,
            /* [in][optional] */ OverlayManager* OM = nullptr
        );

        static ktl::Awaitable<ktl::StatusCode> CreateAndRegisterOverlayManagerAsync(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [out] */ OverlayManager::SPtr& Result
        );

        static ktl::Awaitable<ktl::StatusCode> StopAndUnregisterOverlayManagerAsync(
            /* [in] */ KAllocator& Allocator,
            /* [in][optional] */ OverlayManager* OM = nullptr
        );
    private:
        static ktl::StatusCode CreateAndRegisterOverlayManagerInternal(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [out] */ OverlayManager::SPtr &OM,
            /* [out] */ KAsyncEvent::WaitContext::SPtr& Wait
        );

        static void LookupOverlayManager(
            /* [in] */ KAllocator& Allocator,
            /* [out] */ OverlayManager::SPtr& GlobalOverlayManager
        );

        static std::mutex      gs_CreateStopOverlayManagerLock;

};
