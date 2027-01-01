// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <mutex>
#include <ktl.h>
#include <ktrace.h>
#include <minmax.h>
#include <kinstrumentop.h>

#include "KtlPhysicalLog.h"
#include "../../inc/ktllogger.h"
#include "../../inc/KLogicalLog.h"


#include "KtlLogMarshal.h"
#include "DevIoUmKm.h"

class FileObjectTable;

class RequestMarshallerUser : public RequestMarshaller
{
    K_FORCE_SHARED(RequestMarshallerUser);
        
    public:
        static ktl::StatusCode Create(
            /* [out] */ RequestMarshallerUser::SPtr& Result,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [in] */ std::uint32_t InKBufferSize = _InitialInBufferSize,
            /* [in] */ std::uint32_t OutKBufferSize = _InitialOutBufferSize
        );

        static const std::uint32_t _InitialInBufferSize = 512;
        static const std::uint32_t _InitialOutBufferSize = 512;
        
        ktl::StatusCode InitializeRequest(
            /* [in] */ REQUEST_TYPE RequestType,
            /* [in] */ std::uint32_t RequestVersion,
            /* [in] */ std::uint64_t RequestId,
            /* [in] */ OBJECT_TYPE ObjectType,
            /* [in] */ std::uint64_t ObjectId
        );
        
        ktl::StatusCode InitializeForCreateObject(
            OBJECT_TYPE ObjectType
            );        

        ktl::StatusCode InitializeForDeleteObject(
            /* [in] */ OBJECT_TYPE ObjectType,
            /* [in] */ std::uint64_t ObjectId
            );

        ktl::StatusCode InitializeForObjectMethod(
            /* [in] */ OBJECT_TYPE ObjectType,
            /* [in] */ std::uint64_t RequestId,
            /* [in] */ std::uint64_t ObjectId,
            /* [in] */ OBJECT_METHOD ObjectMethod
            );        

        ktl::StatusCode InitializeForResponse(
            /* [in] */ std::uint32_t OutBufferSize
        );
        
        void Reset();

        ktl::StatusCode ReadObject(
            /* [in] */ OBJECT_TYPE ObjectTypeExpected,
            /* [out] */ std::uint64_t& ObjectId
        );
        
        ktl::StatusCode ReadKIoBufferPreAlloc(
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [in] */ KIoBuffer::SPtr& PreAllocIoBuffer,
            /* [out] */ std::uint32_t& Size
        );

        ktl::StatusCode WriteKIoBufferElement(
            /* [in] */ KIoBufferElement& IoBufferElement,
            /* [in] */ bool MakeReadOnly
            );
            
        ktl::StatusCode WriteKIoBuffer(
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ bool MakeReadOnly
        );

        KBuffer::SPtr& GetInKBuffer()
        {
            return(_InKBuffer);
        }

        KBuffer::SPtr& GetOutKBuffer()
        {
            return(_OutKBuffer);
        }

        std::uint32_t GetMaxOutBufferSize()
        {
            return(_OutKBuffer->QuerySize());
        }
        
    private:
        KBuffer::SPtr _InKBuffer;
        KBuffer::SPtr _OutKBuffer;                  
};

class KtlLogManagerUser;
class KtlLogContainerUser;
class KtlLogStreamUser;

//************************************************************************************
//
// KtlLogStream Implementation
//
//************************************************************************************
class KtlLogStreamUser : public KtlLogStream
{
    K_FORCE_SHARED(KtlLogStreamUser);

    friend KtlLogContainerUser;

    public:
        KtlLogStreamUser(
            /* [in] */ OpenCloseDriver::SPtr DeviceHandle
        );

        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(RequestMarshaller::LogStream);
        }
        
        std::uint64_t GetObjectId()
        {
            return(_ObjectId);
        }

        inline KActivityId GetActivityId()
        {
            return((KActivityId)(_LogStreamId.Get().Data1));
        }

#ifdef UDRIVER
        void* GetKernelPointer();
#endif
        
    protected:
        static void DeleteObjectCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
        
        void SetObjectId(
            std::uint64_t ObjectId
            )
        {
            _ObjectId = ObjectId;
        }

    private:
        std::uint64_t _ObjectId;

    public:     
        
        bool IsFunctional() override ;

        void
        QueryLogStreamId(/* [out] */ KtlLogStreamId& LogStreamId) override;


        std::uint32_t
        QueryReservedMetadataSize() override ;

        class AsyncQueryRecordRangeContextUser : public AsyncQueryRecordRangeContext
        {
            K_FORCE_SHARED(AsyncQueryRecordRangeContextUser);

            friend KtlLogStreamUser;
            
            public:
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
                    );

                void
                OnReuse(
                    );

            private:
                void RecordRangeQueried(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                KtlLogAsn* _LowestAsn;
                KtlLogAsn* _HighestAsn;
                KtlLogAsn* _LogTruncationAsn;
                                
                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        ktl::StatusCode
        CreateAsyncQueryRecordRangeContext(/* [out] */ AsyncQueryRecordRangeContext::SPtr& Context) override ;

        class AsyncReservationContextUser : public AsyncReservationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReservationContextUser);

            friend KtlLogStreamUser;
            
            public:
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
            
            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void ReservationSizeChanged(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                std::int64_t _ReservationDelta;
                
                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncReservationContextUser;
        
        ktl::StatusCode
        CreateAsyncReservationContext(/* [out] */ AsyncReservationContext::SPtr& Context) override ;

        std::uint64_t
        QueryReservationSpace();
        
        
        class AsyncWriteContextUser : public AsyncWriteContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteContextUser);

            friend KtlLogStreamUser;
    
            public:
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

#if defined(K_UseResumable)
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
#endif

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                
                void WriteCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;
				KInstrumentedOperation _InstrumentedOperation;
                
                //
                // Parameters to api
                //
                KtlLogAsn _RecordAsn;
                std::uint64_t _Version;
                std::uint32_t _MetaDataLength;
                KIoBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                std::uint64_t _ReservationSpace;
                std::uint64_t* _LogSize;
                std::uint64_t* _LogSpaceRemaining;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncWriteContextUser;

        ktl::StatusCode
        CreateAsyncWriteContext(/* [out] */ AsyncWriteContext::SPtr& Context) override ;
        
        class AsyncReadContextUser : public AsyncReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadContextUser);

            friend KtlLogStreamUser;
            
            public:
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

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                ReadContainingAsync(
                    /* [in] */ KtlLogAsn ContainingRecordAsn,
                    /* [out][optional] */ KtlLogAsn* RecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ std::uint32_t& MetaDataLength,
                    /* [out] */ KIoBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );
                
                void ReadCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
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

                KIoBuffer::SPtr _PreAllocDataBuffer;
                KIoBuffer::SPtr _PreAllocMetadataBuffer;
                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncReadContextUser;

        ktl::StatusCode
        CreateAsyncReadContext(/* [out] */ AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextUser : public AsyncMultiRecordReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncMultiRecordReadContextUser);

            friend KtlLogStreamUser;
            
            public:

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                ReadAsync(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in][out] */ KIoBuffer& MetaDataBuffer,
                    /* [in][out] */ KIoBuffer& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif

                void
                StartRead(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in][out] */ KIoBuffer& MetaDataBuffer,
                    /* [in][out] */ KIoBuffer& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );
                
                void ReadCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                KtlLogAsn _RecordAsn;
                KIoBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncMultiRecordReadContextUser;

        ktl::StatusCode
        CreateAsyncMultiRecordReadContext(/* [out] */ AsyncMultiRecordReadContext::SPtr& Context);

        
        class AsyncQueryRecordContextUser : public AsyncQueryRecordContext
        {
            K_FORCE_SHARED(AsyncQueryRecordContextUser);

            friend KtlLogStreamUser;
            
        public:
            void
            StartQueryRecord(
                /* [in] */ KtlLogAsn RecordAsn,
                /* [out][optional] */ std::uint64_t* const Version,
#ifdef USE_RVDLOGGER_OBJECTS
                /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
#else
                /* [out][optional] */ KtlLogStream::RecordDisposition* const Disposition,
#endif
                /* [out][optional] */ std::uint32_t* const IoBufferSize,
                /* [out][optional] */ std::uint64_t* const DebugInfo,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void QueryRecordCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //              
                KtlLogAsn _RecordAsn;
                std::uint64_t* _Version;
#ifdef USE_RVDLOGGER_OBJECTS
                RvdLogStream::RecordDisposition* _Disposition;
#else
                KtlLogStream::RecordDisposition* _Disposition;
#endif
                std::uint32_t* _IoBufferSize;
                std::uint64_t* _DebugInfo;
                

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        ktl::StatusCode
        CreateAsyncQueryRecordContext(/* [out] */ AsyncQueryRecordContext::SPtr& Context) override ;
                

        class AsyncQueryRecordsContextUser : public AsyncQueryRecordsContext
        {
            K_FORCE_SHARED(AsyncQueryRecordsContextUser);

            friend KtlLogStreamUser;
            
        public:
            void
            StartQueryRecords(
                /* [in] */ KtlLogAsn LowestAsn,
                /* [in] */ KtlLogAsn HighestAsn,
#ifdef USE_RVDLOGGER_OBJECTS
                /* [in] */ KArray<RvdLogStream::RecordMetadata>& ResultsArray,
#else
                /* [in] */ KArray<RecordMetadata>& ResultsArray,
#endif
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);


            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void QueryRecordsCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                KtlLogAsn _LowestAsn;
                KtlLogAsn _HighestAsn;
#ifdef USE_RVDLOGGER_OBJECTS
                KArray<RvdLogStream::RecordMetadata>* _ResultsArray;
#else
                KArray<RecordMetadata>* _ResultsArray;     
#endif

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        ktl::StatusCode
        CreateAsyncQueryRecordsContext(/* [out] */ AsyncQueryRecordsContext::SPtr& Context) override ;


        class AsyncTruncateContextUser : public AsyncTruncateContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncTruncateContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                Truncate(
                    /* [in] */ KtlLogAsn TruncationPoint,
                    /* [in] */ KtlLogAsn PreferredTruncationPoint
                ) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void
                StartTruncate(
                    /* [in] */ KtlLogAsn TruncationPoint,
                    /* [in] */ KtlLogAsn PreferredTruncationPoint,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);
                
                void TruncationCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                KtlLogAsn _TruncationPoint;
                KtlLogAsn _PreferredTruncationPoint;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncTruncateContextUser;

        
        ktl::StatusCode
        CreateAsyncTruncateContext(/* [out] */ AsyncTruncateContext::SPtr& Context) override ;

        
        class AsyncStreamNotificationContextUser : public AsyncStreamNotificationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncStreamNotificationContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartWaitForNotification(
                    /* [in] */ ThresholdTypeEnum ThresholdType,
                    /* [in] */ std::uint64_t ThresholdValue,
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
                OnCancel(
                    ) override ;

            private:
                void WaitCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
                static void
                CancelWaitCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
            
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                ThresholdTypeEnum _ThresholdType;
                std::uint64_t _ThresholdValue;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;                
        };

        friend KtlLogStreamUser::AsyncStreamNotificationContextUser;
        
        ktl::StatusCode
        CreateAsyncStreamNotificationContext(/* [out] */ AsyncStreamNotificationContext::SPtr& Context);

                
        class AsyncWriteMetadataContextUser : public AsyncWriteMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteMetadataContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartWriteMetadata(
                    /* [in] */ const KIoBuffer::SPtr& MetadataBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void WriteMetadataCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                KIoBuffer::SPtr _MetadataBuffer;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncWriteMetadataContextUser;
        
        ktl::StatusCode
        CreateAsyncWriteMetadataContext(/* [out] */ AsyncWriteMetadataContext::SPtr& Context) override;

        class AsyncReadMetadataContextUser : public AsyncReadMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadMetadataContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartReadMetadata(
                    /* [out] */ KIoBuffer::SPtr& MetadataBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );
                
                void ReadMetadataCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                KIoBuffer::SPtr* _MetadataBuffer;

                //
                // Members needed for functionality
                //
                KIoBuffer::SPtr _PreAllocMetadataBuffer;
                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncReadMetadataContextUser;
        
        ktl::StatusCode
        CreateAsyncReadMetadataContext(/* [out] */ AsyncReadMetadataContext::SPtr& Context) override ;


        class AsyncIoctlContextUser : public AsyncIoctlContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncIoctlContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartIoctl(
                    /* [in] */ std::uint32_t ControlCode,
                    /* [in][optional] */ KBuffer* const InBuffer,
                    /* [out] */ std::uint32_t& Result,
                    /* [out] */ KBuffer::SPtr& OutBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)   
                ktl::Awaitable<ktl::StatusCode>
                IoctlAsync(
                    /* [in] */ std::uint32_t ControlCode,
                    /* [in][optional] */ KBuffer* const InBuffer,
                    /* [out] */ std::uint32_t& Result,
                    /* [out] */ KBuffer::SPtr& OutBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );
                
                void IoctlCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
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
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncIoctlContextUser;
        
        ktl::StatusCode
        CreateAsyncIoctlContext(/* [out] */ AsyncIoctlContext::SPtr& Context) override ;
   
        
        class AsyncCloseContextUser : public KAsyncContextBase
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncCloseContextUser);

            friend KtlLogStreamUser;
            
            public:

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

            private:
                void
                StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
                );
                
#if defined(K_UseResumable)   
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
                    );
#endif
                
                void CloseCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );
                
            private:
                //
                // General members
                //
                KtlLogStreamUser::SPtr _LogStream;         
                
                //
                // Parameters to api
                //
                CloseCompletionCallback _CloseCallbackPtr;
                KAsyncContextBase* _ParentAsyncContext;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncCloseContextUser;
        
        ktl::StatusCode
        CreateAsyncCloseContext(/* [out] */ AsyncCloseContextUser::SPtr& Context);

        ktl::StatusCode StartClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) override;
        
#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
        
        private:
            
        void
        AdjustReservationSpace(/* [in] */ std::int64_t ReservationDelta)
        {
            K_LOCK_BLOCK(_Lock)
            {
                if ((ReservationDelta < 0) && (_ReservationSpaceHeld < (-1 * ReservationDelta)))
                {
                    //
                    // Assert if removing more than is being held
                    //
                    KInvariant(false);
                }

                _ReservationSpaceHeld += ReservationDelta;
            }
        }

        bool IsReservationSpaceAvailable(/* [in] */ std::int64_t ReservationSpace)
        {
            K_LOCK_BLOCK(_Lock)
            {
                if (ReservationSpace > _ReservationSpaceHeld)
                {
                    return(false);
                }
            }

            return(true);
        }
        
    private:
        OpenCloseDriver::SPtr _DeviceHandle;       
        DevIoControlUser::SPtr _DevIoCtl;
        RequestMarshallerUser::SPtr _Marshaller;
        
        KtlLogStreamId _LogStreamId;   // Cached value of the log stream id
        KAsyncEvent _DummyTruncationEvent;         // AutomaticReset, InitialStateFalse

        std::mutex _Lock;
        std::int64_t _ReservationSpaceHeld;

        bool _IsClosed;
        
        std::uint32_t _PreAllocDataSize;
        std::uint32_t _PreAllocRecordMetadataSize;
        std::uint32_t _PreAllocMetadataSize;

        std::uint32_t _CoreLoggerMetadataOverhead;
		KInstrumentedComponent::SPtr _InstrumentedComponent;
};

//************************************************************************************
//
// KtlLogContainer Implementation
//
//************************************************************************************

class KtlLogContainerUser : public KtlLogContainer
{
    K_FORCE_SHARED(KtlLogContainerUser);

    friend KtlLogManagerUser;
    
    public:
        KtlLogContainerUser(
            /* [in] */ KtlLogContainerId LogContainerId,
            /* [in] */ OpenCloseDriver& DeviceHandle
        );
        
        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(RequestMarshaller::LogContainer);
        }
        
    protected:
        std::uint64_t GetObjectId()
        {
            return(_ObjectId);
        }
        
        void SetObjectId(
            std::uint64_t ObjectId
            )
        {
            _ObjectId = ObjectId;
        }

        static void DeleteObjectCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
        
    private:
        std::uint64_t _ObjectId;

    public:     
        bool IsFunctional() override;

        class AsyncAssignAliasContextUser : public AsyncAssignAliasContext
        {
            K_FORCE_SHARED(AsyncAssignAliasContextUser);

            friend KtlLogContainerUser;
            
            public:

                void
                StartAssignAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in] */ KtlLogStreamId LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                AssignAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in] */ KtlLogStreamId LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
            private:
                void AliasAssigned(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
                KtlLogStreamId _LogStreamId;
                KString::CSPtr _Alias;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };
        
        friend KtlLogContainerUser::AsyncAssignAliasContextUser;

        ktl::StatusCode
        CreateAsyncAssignAliasContext(/* [out] */ AsyncAssignAliasContext::SPtr& Context) override ;

        class AsyncRemoveAliasContextUser : public AsyncRemoveAliasContext
        {
            K_FORCE_SHARED(AsyncRemoveAliasContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartRemoveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                RemoveAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
            private:
                void AliasRemoved(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
                KString::CSPtr _Alias;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncRemoveAliasContextUser;
        
        ktl::StatusCode
        CreateAsyncRemoveAliasContext(/* [out] */ AsyncRemoveAliasContext::SPtr& Context) override ;
        
        class AsyncResolveAliasContextUser : public AsyncResolveAliasContext
        {
            K_FORCE_SHARED(AsyncResolveAliasContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartResolveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [out] */ KtlLogStreamId* LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                ResolveAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [out] */ KtlLogStreamId* LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
            private:
                void AliasResolved(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
                KString::CSPtr _Alias;
                KtlLogStreamId* _LogStreamId;
                
                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };
        
        friend KtlLogContainerUser::AsyncResolveAliasContextUser;
        
        ktl::StatusCode
        CreateAsyncResolveAliasContext(/* [out] */ AsyncResolveAliasContext::SPtr& Context) override ;
        
        
        class AsyncCreateLogStreamContextUser : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                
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

#if defined(K_UseResumable)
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
#endif
                
            protected:
                void
                OnStart(
                    );

                void
                OnCompleted(
                    );

                void
                OnReuse(
                    );
                
            private:
                void LogStreamCreated(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;
                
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
                KtlLogStreamUser::SPtr _LogStream;
                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncCreateLogStreamContextUser;
        
        ktl::StatusCode
        CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) override;

        class AsyncDeleteLogStreamContextUser : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartDeleteLogStream(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                DeleteLogStreamAsync(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
            private:
                void LogStreamDeleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
                KtlLogStreamId _LogStreamId;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncDeleteLogStreamContextUser;
        
        ktl::StatusCode
        CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) override;

        class AsyncOpenLogStreamContextUser : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncOpenLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartOpenLogStream(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [out] */ std::uint32_t* MaximumMetaDataSize,
                    /* [out] */ KtlLogStream::SPtr& LogStream,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
				ktl::Awaitable<ktl::StatusCode>
				OpenLogStreamAsync(
					/* [in] */ const KtlLogStreamId& LogStreamId,
					/* [out] */ std::uint32_t* MaximumMetaDataSize,
					/* [out] */ KtlLogStream::SPtr& LogStream,
					/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
            private:
                void LogStreamOpened(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
                KtlLogStreamId _LogStreamId;
                std::uint32_t* _MaximumMetaDataLength;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamUser::SPtr _LogStream;
                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncOpenLogStreamContextUser;
        
        ktl::StatusCode
        CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) override;

        class AsyncEnumerateStreamsContextUser : public AsyncEnumerateStreamsContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncEnumerateStreamsContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartEnumerateStreams(
                    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                EnumerateStreamsAsync(
                    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
            private:
                void StreamsEnumerated(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
                KArray<KtlLogStreamId>* _LogStreamIdArray;

                //
                // Members needed for functionality
                //                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncEnumerateStreamsContextUser;
        
        ktl::StatusCode
        CreateAsyncEnumerateStreamsContext(/* [out] */ AsyncEnumerateStreamsContext::SPtr& Context) override;

        class AsyncCloseContextUser : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCloseContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
                );

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
                );
#endif
                
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
                void
                OnCompleted(
                    ) override ;

            private:
                void CloseCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogContainerUser::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
                CloseCompletionCallback _CloseCallbackPtr;
                KAsyncContextBase* _ParentAsyncContext;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncCloseContextUser;
        
        ktl::StatusCode
        CreateAsyncCloseContext(/* [out] */ AsyncCloseContextUser::SPtr& Context);

        ktl::StatusCode StartClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        );

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif
        
    private:
        OpenCloseDriver::SPtr _DeviceHandle;       
        DevIoControlUser::SPtr _DevIoCtl;
        RequestMarshallerUser::SPtr _Marshaller;
        bool _IsClosed;

        KtlLogContainerId _LogContainerId;
};

//************************************************************************************
//
// KtlLogManager Implementation
//
//************************************************************************************
class KtlLogManagerUser : public KtlLogManager
{
    K_FORCE_SHARED(KtlLogManagerUser);

    friend KtlLogManager;
    friend KtlLogStreamUser;
    
    public:
        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(RequestMarshaller::LogManager);
        }
        
        std::uint64_t GetObjectId()
        {
            return(_ObjectId);
        }
        
    protected:
        void SetObjectId(
            std::uint64_t ObjectId
            )
        {
            _ObjectId = ObjectId;
        }

        static void DeleteObjectCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
                
    private:
        std::uint64_t _ObjectId;

    public:
        ktl::StatusCode
        StartOpenLogManager(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        OpenLogManagerAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;
#endif

        ktl::StatusCode
        StartCloseLogManager(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr) override;

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        CloseLogManagerAsync(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync) override;
#endif
                
        class AsyncCreateLogContainerUser : public AsyncCreateLogContainer
        {
            K_FORCE_SHARED(AsyncCreateLogContainerUser);

            friend KtlLogManagerUser;
            
            public:
                void
                StartCreateLogContainer(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartCreateLogContainer(
                    /* [in] */ KString const & Path,
                    /* [in] */ KtlLogContainerId const& LogContainerId,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaximumNumberStreams,
                    /* [in] */ std::uint32_t MaximumRecordSize,
                    /* [out] */ KtlLogContainer::SPtr& LogContainer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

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
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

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
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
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
#endif

            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
                void
                OnCompleted(
                    );
            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                void LogContainerCreated(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );


            private:
                //
                // General members
                //
                KtlLogManagerUser::SPtr _LogManager;         
                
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
                KtlLogContainerUser::SPtr _LogContainer;

                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogManagerUser::AsyncCreateLogContainerUser;
    
        ktl::StatusCode
        CreateAsyncCreateLogContainerContext(/* [out] */ AsyncCreateLogContainer::SPtr& Context) override ;

        
        class AsyncOpenLogContainerUser : public AsyncOpenLogContainer
        {
            K_FORCE_SHARED(AsyncOpenLogContainerUser);

            friend KtlLogManagerUser;
            
        public:
            void
            StartOpenLogContainer(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [out] */ KtlLogContainer::SPtr& LogContainer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [out] */ KtlLogContainer::SPtr& LogContainer) override;
#endif

            void
            StartOpenLogContainer(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [out] */ KtlLogContainer::SPtr& LogContainer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [out] */ KtlLogContainer::SPtr& LogContainer) override;
#endif

            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
                void
                OnCompleted(
                    );
            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OpenLogContainerCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerUser::SPtr _LogManager;         
                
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
                KtlLogContainerUser::SPtr _LogContainer;

                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };
        
        friend KtlLogManagerUser::AsyncOpenLogContainerUser;

        ktl::StatusCode
        CreateAsyncOpenLogContainerContext(/* [out] */ AsyncOpenLogContainer::SPtr& Context) override ;


        class AsyncDeleteLogContainerUser : public AsyncDeleteLogContainer
        {
            K_FORCE_SHARED(AsyncDeleteLogContainerUser);

            friend KtlLogManagerUser;
            
        public:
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

#if defined(K_UseResumable)
            ktl::Awaitable<ktl::StatusCode>
            DeleteLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
#endif   
            
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
                void
                OnCompleted(
                    );
            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                void LogContainerDeleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerUser::SPtr _LogManager;         
                
                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                KtlLogContainerId _LogContainerId;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;

        };
        
        friend KtlLogManagerUser::AsyncDeleteLogContainerUser;
 
        ktl::StatusCode
        CreateAsyncDeleteLogContainerContext(/* [out] */ AsyncDeleteLogContainer::SPtr& Context) override;

        class AsyncEnumerateLogContainersUser : public AsyncEnumerateLogContainers
        {
            K_FORCE_SHARED(AsyncEnumerateLogContainersUser);

            friend KtlLogManagerUser;
            
        public:
            void
            StartEnumerateLogContainers(
                /* [in] */ const KGuid& DiskId,
                /* [out] */ KArray<KtlLogContainerId>& LogIdArray,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
            
            protected:
                void
                OnStart(
                    );
                
                void
                OnReuse(
                    );
                
                void
                OnCompleted(
                    );
            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                void LogContainersEnumerated(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerUser::SPtr _LogManager;         
                
                //
                // Parameters to api
                //
                KGuid _DiskId;
                KArray<KtlLogContainerId>* _LogIdArray;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;

        };
        
        friend KtlLogManagerUser::AsyncEnumerateLogContainersUser;
 
        ktl::StatusCode
        CreateAsyncEnumerateLogContainersContext(/* [out] */ AsyncEnumerateLogContainers::SPtr& Context) override;

        
        class AsyncConfigureContextUser : public AsyncConfigureContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncConfigureContextUser);

            friend KtlLogManagerUser;
            
            public:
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
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );
                
                void ConfigureCompleted(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerUser::SPtr _LogManager;         
                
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
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogManagerUser::AsyncConfigureContextUser;
        
        ktl::StatusCode
        CreateAsyncConfigureContext(/* [out] */ AsyncConfigureContext::SPtr& Context) override ;
        
        
    protected:
        using KAsyncContextBase::Cancel;

        void OnServiceOpen() override ;   // StartOpen() was called and accepted; default: calls CompleteOpen(STATUS_SUCCESS)
        void OnServiceClose() override ;  // StartClose() was called and accepted; default: calls CompleteClose(STATUS_SUCCESS)
        void OnServiceReuse() override ;  // Reuse() was called; default: nothing

    private:

        typedef enum { Initial, OpenDeviceHandle, CreateLogManager, CloseDeviceHandle, Completed, CompletedWithError } FSMState;
        
        FSMState _CloseState;
        void CloseLogManagerFSM(
            /* [in] */ ktl::StatusCode Status
        );

        void CloseLogManagerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
        
        FSMState _OpenState;
        void OpenLogManagerFSM(
            /* [in] */ ktl::StatusCode Status
        );

        void OpenLogManagerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void DoCompleteOpen(
            /* [in] */ ktl::StatusCode Status
        );
        
        void
        BaseLogManagerDeactivated(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async

            );        

    public:
        FileObjectTable* GetFileObjectTable()
        {
            return(_DeviceHandle->GetFileObjectTable());
        }

    private:
        OpenCloseDriver::SPtr _DeviceHandle;
        DevIoControlUser::SPtr _DevIoCtl;
        RequestMarshallerUser::SPtr _Marshaller;
};

