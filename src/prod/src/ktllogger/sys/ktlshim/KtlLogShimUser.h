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
#include "../inc/ktllogger.h"
#include "../inc/KLogicalLog.h"


#include "KtlLogMarshal.h"
#include "DevIoUmKm.h"

class FileObjectTable;

class RequestMarshallerUser : public RequestMarshaller
{
    K_FORCE_SHARED(RequestMarshallerUser);
        
    public:
        static ktl::StatusCode Create(
            RequestMarshallerUser::SPtr& Result,
            KAllocator& Allocator,
            std::uint32_t AllocationTag,
            std::uint32_t InKBufferSize = _InitialInBufferSize,
            std::uint32_t OutKBufferSize = _InitialOutBufferSize
        );

        static const std::uint32_t _InitialInBufferSize = 512;
        static const std::uint32_t _InitialOutBufferSize = 512;
        
        ktl::StatusCode InitializeRequest(
            REQUEST_TYPE RequestType,
            std::uint32_t RequestVersion,
            std::uint64_t RequestId,
            OBJECT_TYPE ObjectType,
            std::uint64_t ObjectId
        );
        
        ktl::StatusCode InitializeForCreateObject(
            OBJECT_TYPE ObjectType
            );        

        ktl::StatusCode InitializeForDeleteObject(
            OBJECT_TYPE ObjectType,
            std::uint64_t ObjectId
            );

        ktl::StatusCode InitializeForObjectMethod(
            OBJECT_TYPE ObjectType,
            std::uint64_t RequestId,
            std::uint64_t ObjectId,
            OBJECT_METHOD ObjectMethod
            );        

        ktl::StatusCode InitializeForResponse(
            std::uint32_t OutBufferSize
        );
        
        void Reset();

        ktl::StatusCode ReadObject(
            OBJECT_TYPE ObjectTypeExpected,
            std::uint64_t& ObjectId
        );
        
        ktl::StatusCode ReadKIoBufferPreAlloc(
            KIoBuffer::SPtr& IoBuffer,
            KIoBuffer::SPtr& PreAllocIoBuffer,
            std::uint32_t& Size
        );

        ktl::StatusCode WriteKIoBufferElement(
            KIoBufferElement& IoBufferElement,
            bool MakeReadOnly
            );
            
        ktl::StatusCode WriteKIoBuffer(
            KIoBuffer& IoBuffer,
            bool MakeReadOnly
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
            OpenCloseDriver::SPtr DeviceHandle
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
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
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
        QueryLogStreamId(KtlLogStreamId& LogStreamId) override;


        std::uint32_t
        QueryReservedMetadataSize() override ;

        class AsyncQueryRecordRangeContextUser : public AsyncQueryRecordRangeContext
        {
            K_FORCE_SHARED(AsyncQueryRecordRangeContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartQueryRecordRange(
                    KtlLogAsn* const LowestAsn,
                    KtlLogAsn* const HighestAsn,
                    KtlLogAsn* const LogTruncationAsn,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void RecordRangeQueried(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncQueryRecordRangeContext(AsyncQueryRecordRangeContext::SPtr& Context) override ;

        class AsyncReservationContextUser : public AsyncReservationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReservationContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartExtendReservation(
                    std::uint64_t ReservationSize,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartContractReservation(
                    std::uint64_t ReservationSize,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
            
            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void ReservationSizeChanged(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncReservationContext(AsyncReservationContext::SPtr& Context) override ;

        std::uint64_t
        QueryReservationSpace();
        
        
        class AsyncWriteContextUser : public AsyncWriteContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteContextUser);

            friend KtlLogStreamUser;
    
            public:
                void
                StartWrite(
                    KtlLogAsn RecordAsn,
                    std::uint64_t Version,
                    std::uint32_t MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    std::uint64_t ReservationSpace,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartWrite(
                    KtlLogAsn RecordAsn,
                    std::uint64_t Version,
                    std::uint32_t MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    std::uint64_t ReservationSpace,
                    std::uint64_t& LogSize,
                    std::uint64_t& LogSpaceRemaining,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                WriteAsync(
                    KtlLogAsn RecordAsn,
                    std::uint64_t Version,
                    std::uint32_t MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    std::uint64_t ReservationSpace,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                WriteAsync(
                    KtlLogAsn RecordAsn,
                    std::uint64_t Version,
                    std::uint32_t MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    std::uint64_t ReservationSpace,
                    std::uint64_t& LogSize,
                    std::uint64_t& LogSpaceRemaining,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncWriteContext(AsyncWriteContext::SPtr& Context) override ;
        
        class AsyncReadContextUser : public AsyncReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartRead(
                    KtlLogAsn RecordAsn,
                    std::uint64_t* const Version,
                    std::uint32_t& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;


                void
                StartReadPrevious(
                    KtlLogAsn NextRecordAsn,
                    KtlLogAsn* RecordAsn,
                    std::uint64_t* const Version,
                    std::uint32_t& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartReadNext(
                    KtlLogAsn PreviousRecordAsn,
                    KtlLogAsn* RecordAsn,
                    std::uint64_t* const Version,
                    std::uint32_t& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartReadContaining(
                    KtlLogAsn ContainingRecordAsn,
                    KtlLogAsn* RecordAsn,
                    std::uint64_t* const Version,
                    std::uint32_t& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                ReadContainingAsync(
                    KtlLogAsn ContainingRecordAsn,
                    KtlLogAsn* RecordAsn,
                    std::uint64_t* const Version,
                    std::uint32_t& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    ktl::StatusCode Status
                    );
                
                void ReadCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncReadContext(AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextUser : public AsyncMultiRecordReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncMultiRecordReadContextUser);

            friend KtlLogStreamUser;
            
            public:

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                ReadAsync(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif

                void
                StartRead(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    ktl::StatusCode Status
                    );
                
                void ReadCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncMultiRecordReadContext(AsyncMultiRecordReadContext::SPtr& Context);

        
        class AsyncQueryRecordContextUser : public AsyncQueryRecordContext
        {
            K_FORCE_SHARED(AsyncQueryRecordContextUser);

            friend KtlLogStreamUser;
            
        public:
            void
            StartQueryRecord(
                KtlLogAsn RecordAsn,
                std::uint64_t* const Version,
#ifdef USE_RVDLOGGER_OBJECTS
                RvdLogStream::RecordDisposition* const Disposition,
#else
                KtlLogStream::RecordDisposition* const Disposition,
#endif
                std::uint32_t* const IoBufferSize,
                std::uint64_t* const DebugInfo,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void QueryRecordCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncQueryRecordContext(AsyncQueryRecordContext::SPtr& Context) override ;
                

        class AsyncQueryRecordsContextUser : public AsyncQueryRecordsContext
        {
            K_FORCE_SHARED(AsyncQueryRecordsContextUser);

            friend KtlLogStreamUser;
            
        public:
            void
            StartQueryRecords(
                KtlLogAsn LowestAsn,
                KtlLogAsn HighestAsn,
#ifdef USE_RVDLOGGER_OBJECTS
                KArray<RvdLogStream::RecordMetadata>& ResultsArray,
#else
                KArray<RecordMetadata>& ResultsArray,
#endif
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr);


            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void QueryRecordsCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncQueryRecordsContext(AsyncQueryRecordsContext::SPtr& Context) override ;


        class AsyncTruncateContextUser : public AsyncTruncateContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncTruncateContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                Truncate(
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint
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
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);
                
                void TruncationCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncTruncateContext(AsyncTruncateContext::SPtr& Context) override ;

        
        class AsyncStreamNotificationContextUser : public AsyncStreamNotificationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncStreamNotificationContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartWaitForNotification(
                    ThresholdTypeEnum ThresholdType,
                    std::uint64_t ThresholdValue,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
                static void
                CancelWaitCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncStreamNotificationContext(AsyncStreamNotificationContext::SPtr& Context);

                
        class AsyncWriteMetadataContextUser : public AsyncWriteMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteMetadataContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartWriteMetadata(
                    const KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void WriteMetadataCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncWriteMetadataContext(AsyncWriteMetadataContext::SPtr& Context) override;

        class AsyncReadMetadataContextUser : public AsyncReadMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadMetadataContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartReadMetadata(
                    KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    ktl::StatusCode Status
                    );
                
                void ReadMetadataCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncReadMetadataContext(AsyncReadMetadataContext::SPtr& Context) override ;


        class AsyncIoctlContextUser : public AsyncIoctlContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncIoctlContextUser);

            friend KtlLogStreamUser;
            
            public:
                void
                StartIoctl(
                    std::uint32_t ControlCode,
                    KBuffer* const InBuffer,
                    std::uint32_t& Result,
                    KBuffer::SPtr& OutBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)   
                ktl::Awaitable<ktl::StatusCode>
                IoctlAsync(
                    std::uint32_t ControlCode,
                    KBuffer* const InBuffer,
                    std::uint32_t& Result,
                    KBuffer::SPtr& OutBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    ktl::StatusCode Status
                    );
                
                void IoctlCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncIoctlContext(AsyncIoctlContext::SPtr& Context) override ;
   
        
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
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                );
                
#if defined(K_UseResumable)   
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
                    );
#endif
                
                void CloseCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncCloseContext(AsyncCloseContextUser::SPtr& Context);

        ktl::StatusCode StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        ) override;
        
#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(KAsyncContextBase* const ParentAsyncContext) override;
#endif
        
        private:
            
        void
        AdjustReservationSpace(std::int64_t ReservationDelta)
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

        bool IsReservationSpaceAvailable(std::int64_t ReservationSpace)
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
            KtlLogContainerId LogContainerId,
            OpenCloseDriver& DeviceHandle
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
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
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
                    KString::CSPtr& Alias,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                AssignAliasAsync(
                    KString::CSPtr& Alias,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncAssignAliasContext(AsyncAssignAliasContext::SPtr& Context) override ;

        class AsyncRemoveAliasContextUser : public AsyncRemoveAliasContext
        {
            K_FORCE_SHARED(AsyncRemoveAliasContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartRemoveAlias(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                RemoveAliasAsync(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncRemoveAliasContext(AsyncRemoveAliasContext::SPtr& Context) override ;
        
        class AsyncResolveAliasContextUser : public AsyncResolveAliasContext
        {
            K_FORCE_SHARED(AsyncResolveAliasContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartResolveAlias(
                    KString::CSPtr& Alias,
                    KtlLogStreamId* LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                ResolveAliasAsync(
                    KString::CSPtr& Alias,
                    KtlLogStreamId* LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncResolveAliasContext(AsyncResolveAliasContext::SPtr& Context) override ;
        
        
        class AsyncCreateLogStreamContextUser : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                
                void
                StartCreateLogStream(
                    const KtlLogStreamId& LogStreamId,
                    const KString::CSPtr& LogStreamAlias,
                    const KString::CSPtr& Path,
                    KBuffer::SPtr& SecurityDescriptor,
                    std::uint32_t MaximumMetaDataLength,
                    std::int64_t MaximumStreamSize,
                    std::uint32_t MaximumRecordSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                
                void
                StartCreateLogStream(
                    const KtlLogStreamId& LogStreamId,
                    const KtlLogStreamType& LogStreamType,
                    const KString::CSPtr& LogStreamAlias,
                    const KString::CSPtr& Path,
                    KBuffer::SPtr& SecurityDescriptor,
                    std::uint32_t MaximumMetaDataLength,
                    std::int64_t MaximumStreamSize,
                    std::uint32_t MaximumRecordSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                
                void
                StartCreateLogStream(
                    const KtlLogStreamId& LogStreamId,
                    const KtlLogStreamType& LogStreamType,
                    const KString::CSPtr& LogStreamAlias,
                    const KString::CSPtr& Path,
                    KBuffer::SPtr& SecurityDescriptor,
                    std::uint32_t MaximumMetaDataLength,
                    std::int64_t MaximumStreamSize,
                    std::uint32_t MaximumRecordSize,
                    std::uint32_t Flags,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
				ktl::Awaitable<ktl::StatusCode>
				CreateLogStreamAsync(
					const KtlLogStreamId& LogStreamId,
					const KtlLogStreamType& LogStreamType,
					const KString::CSPtr& LogStreamAlias,
					const KString::CSPtr& Path,
					KBuffer::SPtr& SecurityDescriptor,
					std::uint32_t MaximumMetaDataLength,
					std::int64_t MaximumStreamSize,
					std::uint32_t MaximumRecordSize,
					std::uint32_t Flags,
					KtlLogStream::SPtr& LogStream,
					KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context) override;

        class AsyncDeleteLogStreamContextUser : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartDeleteLogStream(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                DeleteLogStreamAsync(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context) override;

        class AsyncOpenLogStreamContextUser : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncOpenLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartOpenLogStream(
                    const KtlLogStreamId& LogStreamId,
                    std::uint32_t* MaximumMetaDataSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
				ktl::Awaitable<ktl::StatusCode>
				OpenLogStreamAsync(
					const KtlLogStreamId& LogStreamId,
					std::uint32_t* MaximumMetaDataSize,
					KtlLogStream::SPtr& LogStream,
					KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context) override;

        class AsyncEnumerateStreamsContextUser : public AsyncEnumerateStreamsContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncEnumerateStreamsContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartEnumerateStreams(
                    KArray<KtlLogStreamId>& LogStreamIds,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                EnumerateStreamsAsync(
                    KArray<KtlLogStreamId>& LogStreamIds,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncEnumerateStreamsContext(AsyncEnumerateStreamsContext::SPtr& Context) override;

        class AsyncCloseContextUser : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCloseContextUser);

            friend KtlLogContainerUser;
            
            public:
                void
                StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                );

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncCloseContext(AsyncCloseContextUser::SPtr& Context);

        ktl::StatusCode StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        );

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(KAsyncContextBase* const ParentAsyncContext) override;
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
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
                
    private:
        std::uint64_t _ObjectId;

    public:
        ktl::StatusCode
        StartOpenLogManager(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        OpenLogManagerAsync(
            KAsyncContextBase* const ParentAsync,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;
#endif

        ktl::StatusCode
        StartCloseLogManager(
            KAsyncContextBase* const ParentAsync,
            CloseCompletionCallback CloseCallbackPtr) override;

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        CloseLogManagerAsync(
            KAsyncContextBase* const ParentAsync) override;
#endif
                
        class AsyncCreateLogContainerUser : public AsyncCreateLogContainer
        {
            K_FORCE_SHARED(AsyncCreateLogContainerUser);

            friend KtlLogManagerUser;
            
            public:
                void
                StartCreateLogContainer(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartCreateLogContainer(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartCreateLogContainer(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    std::uint32_t Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartCreateLogContainer(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    std::uint32_t Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    std::uint32_t Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<ktl::StatusCode>
                CreateLogContainerAsync(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    std::uint32_t Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;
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
                    ktl::StatusCode Status
                    );

                void LogContainerCreated(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncCreateLogContainerContext(AsyncCreateLogContainer::SPtr& Context) override ;

        
        class AsyncOpenLogContainerUser : public AsyncOpenLogContainer
        {
            K_FORCE_SHARED(AsyncOpenLogContainerUser);

            friend KtlLogManagerUser;
            
        public:
            void
            StartOpenLogContainer(
                const KGuid& DiskId,
                const KtlLogContainerId& LogId,
                KtlLogContainer::SPtr& LogContainer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                const KGuid& DiskId,
                const KtlLogContainerId& LogId,
                KAsyncContextBase* const ParentAsyncContext,
                KtlLogContainer::SPtr& LogContainer) override;
#endif

            void
            StartOpenLogContainer(
                KString const & Path,
                const KtlLogContainerId& LogId,
                KtlLogContainer::SPtr& LogContainer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogId,
                KAsyncContextBase* const ParentAsyncContext,
                KtlLogContainer::SPtr& LogContainer) override;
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
                    ktl::StatusCode Status
                    );

                void OpenLogContainerCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncOpenLogContainerContext(AsyncOpenLogContainer::SPtr& Context) override ;


        class AsyncDeleteLogContainerUser : public AsyncDeleteLogContainer
        {
            K_FORCE_SHARED(AsyncDeleteLogContainerUser);

            friend KtlLogManagerUser;
            
        public:
            void
            StartDeleteLogContainer(
                const KGuid& DiskId,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;
            
            void
            StartDeleteLogContainer(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<ktl::StatusCode>
            DeleteLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext) override;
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
                    ktl::StatusCode Status
                    );

                void LogContainerDeleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncDeleteLogContainerContext(AsyncDeleteLogContainer::SPtr& Context) override;

        class AsyncEnumerateLogContainersUser : public AsyncEnumerateLogContainers
        {
            K_FORCE_SHARED(AsyncEnumerateLogContainersUser);

            friend KtlLogManagerUser;
            
        public:
            void
            StartEnumerateLogContainers(
                const KGuid& DiskId,
                KArray<KtlLogContainerId>& LogIdArray,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;
            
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
                    ktl::StatusCode Status
                    );

                void LogContainersEnumerated(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncEnumerateLogContainersContext(AsyncEnumerateLogContainers::SPtr& Context) override;

        
        class AsyncConfigureContextUser : public AsyncConfigureContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncConfigureContextUser);

            friend KtlLogManagerUser;
            
            public:
                void
                StartConfigure(
                    std::uint32_t Code,
                    KBuffer* const InBuffer,
                    std::uint32_t& Result,
                    KBuffer::SPtr& OutBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                void
                OnStart(
                    );

                void
                OnReuse(
                    );

            private:
                void DoComplete(
                    ktl::StatusCode Status
                    );
                
                void ConfigureCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
        CreateAsyncConfigureContext(AsyncConfigureContext::SPtr& Context) override ;
        
        
    protected:
        using KAsyncContextBase::Cancel;

        void OnServiceOpen() override ;   // StartOpen() was called and accepted; default: calls CompleteOpen(STATUS_SUCCESS)
        void OnServiceClose() override ;  // StartClose() was called and accepted; default: calls CompleteClose(STATUS_SUCCESS)
        void OnServiceReuse() override ;  // Reuse() was called; default: nothing

    private:

        typedef enum { Initial, OpenDeviceHandle, CreateLogManager, CloseDeviceHandle, Completed, CompletedWithError } FSMState;
        
        FSMState _CloseState;
        void CloseLogManagerFSM(
            ktl::StatusCode Status
        );

        void CloseLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        FSMState _OpenState;
        void OpenLogManagerFSM(
            ktl::StatusCode Status
        );

        void OpenLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void DoCompleteOpen(
            ktl::StatusCode Status
        );
        
        void
        BaseLogManagerDeactivated(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async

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

