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
        static NTSTATUS Create(
            RequestMarshallerUser::SPtr& Result,
            KAllocator& Allocator,
            ULONG AllocationTag,
            ULONG InKBufferSize = _InitialInBufferSize,
            ULONG OutKBufferSize = _InitialOutBufferSize
        );

        static const ULONG _InitialInBufferSize = 512;
        static const ULONG _InitialOutBufferSize = 512;
        
        NTSTATUS InitializeRequest(
            REQUEST_TYPE RequestType,
            ULONG RequestVersion,
            ULONGLONG RequestId,
            OBJECT_TYPE ObjectType,
            ULONGLONG ObjectId
        );
        
        NTSTATUS InitializeForCreateObject(
            OBJECT_TYPE ObjectType
            );        

        NTSTATUS InitializeForDeleteObject(
            OBJECT_TYPE ObjectType,
            ULONGLONG ObjectId
            );

        NTSTATUS InitializeForObjectMethod(
            OBJECT_TYPE ObjectType,
            ULONGLONG RequestId,
            ULONGLONG ObjectId,
            OBJECT_METHOD ObjectMethod
            );        

        NTSTATUS InitializeForResponse(
            ULONG OutBufferSize
        );
        
        VOID Reset();

        NTSTATUS ReadObject(
            OBJECT_TYPE ObjectTypeExpected,
            ULONGLONG& ObjectId
        );
        
        NTSTATUS ReadKIoBufferPreAlloc(
            KIoBuffer::SPtr& IoBuffer,
            KIoBuffer::SPtr& PreAllocIoBuffer,
            ULONG& Size
        );

        NTSTATUS WriteKIoBufferElement(
            KIoBufferElement& IoBufferElement,
            BOOLEAN MakeReadOnly
            );
            
        NTSTATUS WriteKIoBuffer(
            KIoBuffer& IoBuffer,
            BOOLEAN MakeReadOnly
        );

        KBuffer::SPtr& GetInKBuffer()
        {
            return(_InKBuffer);
        }

        KBuffer::SPtr& GetOutKBuffer()
        {
            return(_OutKBuffer);
        }

        ULONG GetMaxOutBufferSize()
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
        
        ULONGLONG GetObjectId()
        {
            return(_ObjectId);
        }

        inline KActivityId GetActivityId()
        {
            return((KActivityId)(_LogStreamId.Get().Data1));
        }

#ifdef UDRIVER
        PVOID GetKernelPointer();
#endif
        
    protected:
        static VOID DeleteObjectCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        VOID SetObjectId(
            ULONGLONG ObjectId
            )
        {
            _ObjectId = ObjectId;
        }

    private:
        ULONGLONG _ObjectId;

    public:     
        
        BOOLEAN IsFunctional() override ;

        VOID
        QueryLogStreamId(KtlLogStreamId& LogStreamId) override;


        ULONG
        QueryReservedMetadataSize() override ;

        class AsyncQueryRecordRangeContextUser : public AsyncQueryRecordRangeContext
        {
            K_FORCE_SHARED(AsyncQueryRecordRangeContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                StartQueryRecordRange(
                    KtlLogAsn* const LowestAsn,
                    KtlLogAsn* const HighestAsn,
                    KtlLogAsn* const LogTruncationAsn,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID RecordRangeQueried(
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

        NTSTATUS
        CreateAsyncQueryRecordRangeContext(AsyncQueryRecordRangeContext::SPtr& Context) override ;

        class AsyncReservationContextUser : public AsyncReservationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReservationContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                StartExtendReservation(
                    ULONGLONG ReservationSize,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                VOID
                StartContractReservation(
                    ULONGLONG ReservationSize,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
            
            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID ReservationSizeChanged(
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
                LONGLONG _ReservationDelta;
                
                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncReservationContextUser;
        
        NTSTATUS
        CreateAsyncReservationContext(AsyncReservationContext::SPtr& Context) override ;

        ULONGLONG
        QueryReservationSpace();
        
        
        class AsyncWriteContextUser : public AsyncWriteContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteContextUser);

            friend KtlLogStreamUser;
    
            public:
                VOID
                StartWrite(
                    KtlLogAsn RecordAsn,
                    ULONGLONG Version,
                    ULONG MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    ULONGLONG ReservationSpace,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartWrite(
                    KtlLogAsn RecordAsn,
                    ULONGLONG Version,
                    ULONG MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    ULONGLONG ReservationSpace,
                    ULONGLONG& LogSize,
                    ULONGLONG& LogSpaceRemaining,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                WriteAsync(
                    KtlLogAsn RecordAsn,
                    ULONGLONG Version,
                    ULONG MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    ULONGLONG ReservationSpace,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<NTSTATUS>
                WriteAsync(
                    KtlLogAsn RecordAsn,
                    ULONGLONG Version,
                    ULONG MetaDataLength,
                    const KIoBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    ULONGLONG ReservationSpace,
                    ULONGLONG& LogSize,
                    ULONGLONG& LogSpaceRemaining,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                
                VOID WriteCompleted(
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
                ULONGLONG _Version;
                ULONG _MetaDataLength;
                KIoBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                ULONGLONG _ReservationSpace;
                ULONGLONG* _LogSize;
                ULONGLONG* _LogSpaceRemaining;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncWriteContextUser;

        NTSTATUS
        CreateAsyncWriteContext(AsyncWriteContext::SPtr& Context) override ;
        
        class AsyncReadContextUser : public AsyncReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                StartRead(
                    KtlLogAsn RecordAsn,
                    ULONGLONG* const Version,
                    ULONG& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;


                VOID
                StartReadPrevious(
                    KtlLogAsn NextRecordAsn,
                    KtlLogAsn* RecordAsn,
                    ULONGLONG* const Version,
                    ULONG& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                VOID
                StartReadNext(
                    KtlLogAsn PreviousRecordAsn,
                    KtlLogAsn* RecordAsn,
                    ULONGLONG* const Version,
                    ULONG& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                VOID
                StartReadContaining(
                    KtlLogAsn ContainingRecordAsn,
                    KtlLogAsn* RecordAsn,
                    ULONGLONG* const Version,
                    ULONG& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                ReadContainingAsync(
                    KtlLogAsn ContainingRecordAsn,
                    KtlLogAsn* RecordAsn,
                    ULONGLONG* const Version,
                    ULONG& MetaDataLength,
                    KIoBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );
                
                VOID ReadCompleted(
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
                ULONGLONG* _Version;
                ULONG* _MetaDataLength;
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

        NTSTATUS
        CreateAsyncReadContext(AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextUser : public AsyncMultiRecordReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncMultiRecordReadContextUser);

            friend KtlLogStreamUser;
            
            public:

#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                ReadAsync(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif

                VOID
                StartRead(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );
                
                VOID ReadCompleted(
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

        NTSTATUS
        CreateAsyncMultiRecordReadContext(AsyncMultiRecordReadContext::SPtr& Context);

        
        class AsyncQueryRecordContextUser : public AsyncQueryRecordContext
        {
            K_FORCE_SHARED(AsyncQueryRecordContextUser);

            friend KtlLogStreamUser;
            
        public:
            VOID
            StartQueryRecord(
                KtlLogAsn RecordAsn,
                ULONGLONG* const Version,
#ifdef USE_RVDLOGGER_OBJECTS
                RvdLogStream::RecordDisposition* const Disposition,
#else
                KtlLogStream::RecordDisposition* const Disposition,
#endif
                ULONG* const IoBufferSize,
                ULONGLONG* const DebugInfo,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override;

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID QueryRecordCompleted(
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
                ULONGLONG* _Version;
#ifdef USE_RVDLOGGER_OBJECTS
                RvdLogStream::RecordDisposition* _Disposition;
#else
                KtlLogStream::RecordDisposition* _Disposition;
#endif
                ULONG* _IoBufferSize;
                ULONGLONG* _DebugInfo;
                

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        NTSTATUS
        CreateAsyncQueryRecordContext(AsyncQueryRecordContext::SPtr& Context) override ;
                

        class AsyncQueryRecordsContextUser : public AsyncQueryRecordsContext
        {
            K_FORCE_SHARED(AsyncQueryRecordsContextUser);

            friend KtlLogStreamUser;
            
        public:
            VOID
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
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID QueryRecordsCompleted(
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

        NTSTATUS
        CreateAsyncQueryRecordsContext(AsyncQueryRecordsContext::SPtr& Context) override ;


        class AsyncTruncateContextUser : public AsyncTruncateContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncTruncateContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                Truncate(
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint
                ) override ;

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID
                StartTruncate(
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);
                
                VOID TruncationCompleted(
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

        
        NTSTATUS
        CreateAsyncTruncateContext(AsyncTruncateContext::SPtr& Context) override ;

        
        class AsyncStreamNotificationContextUser : public AsyncStreamNotificationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncStreamNotificationContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                StartWaitForNotification(
                    ThresholdTypeEnum ThresholdType,
                    ULONGLONG ThresholdValue,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

            protected:
                VOID
                OnStart(
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID WaitCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
                static VOID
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
                ULONGLONG _ThresholdValue;

                //
                // Members needed for functionality
                //
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;                
        };

        friend KtlLogStreamUser::AsyncStreamNotificationContextUser;
        
        NTSTATUS
        CreateAsyncStreamNotificationContext(AsyncStreamNotificationContext::SPtr& Context);

                
        class AsyncWriteMetadataContextUser : public AsyncWriteMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteMetadataContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                StartWriteMetadata(
                    const KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID WriteMetadataCompleted(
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
        
        NTSTATUS
        CreateAsyncWriteMetadataContext(AsyncWriteMetadataContext::SPtr& Context) override;

        class AsyncReadMetadataContextUser : public AsyncReadMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadMetadataContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                StartReadMetadata(
                    KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );
                
                VOID ReadMetadataCompleted(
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
        
        NTSTATUS
        CreateAsyncReadMetadataContext(AsyncReadMetadataContext::SPtr& Context) override ;


        class AsyncIoctlContextUser : public AsyncIoctlContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncIoctlContextUser);

            friend KtlLogStreamUser;
            
            public:
                VOID
                StartIoctl(
                    ULONG ControlCode,
                    KBuffer* const InBuffer,
                    ULONG& Result,
                    KBuffer::SPtr& OutBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)   
                ktl::Awaitable<NTSTATUS>
                IoctlAsync(
                    ULONG ControlCode,
                    KBuffer* const InBuffer,
                    ULONG& Result,
                    KBuffer::SPtr& OutBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );
                
                VOID IoctlCompleted(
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
                ULONG _ControlCode;
                KBuffer::SPtr _InBuffer;
                ULONG* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality
                //                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogStreamUser::AsyncIoctlContextUser;
        
        NTSTATUS
        CreateAsyncIoctlContext(AsyncIoctlContext::SPtr& Context) override ;
   
        
        class AsyncCloseContextUser : public KAsyncContextBase
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncCloseContextUser);

            friend KtlLogStreamUser;
            
            public:

            protected:
                VOID
                OnStart(
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

            private:
                VOID
                StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                );
                
#if defined(K_UseResumable)   
                ktl::Awaitable<NTSTATUS>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
                    );
#endif
                
                VOID CloseCompleted(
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
        
        NTSTATUS
        CreateAsyncCloseContext(AsyncCloseContextUser::SPtr& Context);

        NTSTATUS StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        ) override;
        
#if defined(K_UseResumable)
        ktl::Awaitable<NTSTATUS>
        CloseAsync(KAsyncContextBase* const ParentAsyncContext) override;
#endif
        
        private:
            
        VOID
        AdjustReservationSpace(LONGLONG ReservationDelta)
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

        BOOLEAN IsReservationSpaceAvailable(LONGLONG ReservationSpace)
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
        LONGLONG _ReservationSpaceHeld;

        BOOLEAN _IsClosed;
        
        ULONG _PreAllocDataSize;
        ULONG _PreAllocRecordMetadataSize;
        ULONG _PreAllocMetadataSize;

        ULONG _CoreLoggerMetadataOverhead;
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
        ULONGLONG GetObjectId()
        {
            return(_ObjectId);
        }
        
        VOID SetObjectId(
            ULONGLONG ObjectId
            )
        {
            _ObjectId = ObjectId;
        }

        static VOID DeleteObjectCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
    private:
        ULONGLONG _ObjectId;

    public:     
        BOOLEAN IsFunctional() override;        

        class AsyncAssignAliasContextUser : public AsyncAssignAliasContext
        {
            K_FORCE_SHARED(AsyncAssignAliasContextUser);

            friend KtlLogContainerUser;
            
            public:

                VOID
                StartAssignAlias(
                    KString::CSPtr& Alias,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                AssignAliasAsync(
                    KString::CSPtr& Alias,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
            private:
                VOID AliasAssigned(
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

        NTSTATUS
        CreateAsyncAssignAliasContext(AsyncAssignAliasContext::SPtr& Context) override ;

        class AsyncRemoveAliasContextUser : public AsyncRemoveAliasContext
        {
            K_FORCE_SHARED(AsyncRemoveAliasContextUser);

            friend KtlLogContainerUser;
            
            public:
                VOID
                StartRemoveAlias(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                RemoveAliasAsync(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
            private:
                VOID AliasRemoved(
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
        
        NTSTATUS
        CreateAsyncRemoveAliasContext(AsyncRemoveAliasContext::SPtr& Context) override ;
        
        class AsyncResolveAliasContextUser : public AsyncResolveAliasContext
        {
            K_FORCE_SHARED(AsyncResolveAliasContextUser);

            friend KtlLogContainerUser;
            
            public:
                VOID
                StartResolveAlias(
                    KString::CSPtr& Alias,
                    KtlLogStreamId* LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                ResolveAliasAsync(
                    KString::CSPtr& Alias,
                    KtlLogStreamId* LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
            private:
                VOID AliasResolved(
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
        
        NTSTATUS
        CreateAsyncResolveAliasContext(AsyncResolveAliasContext::SPtr& Context) override ;
        
        
        class AsyncCreateLogStreamContextUser : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                
                VOID
                StartCreateLogStream(
                    const KtlLogStreamId& LogStreamId,
                    const KString::CSPtr& LogStreamAlias,
                    const KString::CSPtr& Path,
                    KBuffer::SPtr& SecurityDescriptor,
                    ULONG MaximumMetaDataLength,
                    LONGLONG MaximumStreamSize,
                    ULONG MaximumRecordSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                
                VOID
                StartCreateLogStream(
                    const KtlLogStreamId& LogStreamId,
                    const KtlLogStreamType& LogStreamType,
                    const KString::CSPtr& LogStreamAlias,
                    const KString::CSPtr& Path,
                    KBuffer::SPtr& SecurityDescriptor,
                    ULONG MaximumMetaDataLength,
                    LONGLONG MaximumStreamSize,
                    ULONG MaximumRecordSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                
                VOID
                StartCreateLogStream(
                    const KtlLogStreamId& LogStreamId,
                    const KtlLogStreamType& LogStreamType,
                    const KString::CSPtr& LogStreamAlias,
                    const KString::CSPtr& Path,
                    KBuffer::SPtr& SecurityDescriptor,
                    ULONG MaximumMetaDataLength,
                    LONGLONG MaximumStreamSize,
                    ULONG MaximumRecordSize,
                    DWORD Flags,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
				ktl::Awaitable<NTSTATUS>
				CreateLogStreamAsync(
					const KtlLogStreamId& LogStreamId,
					const KtlLogStreamType& LogStreamType,
					const KString::CSPtr& LogStreamAlias,
					const KString::CSPtr& Path,
					KBuffer::SPtr& SecurityDescriptor,
					ULONG MaximumMetaDataLength,
					LONGLONG MaximumStreamSize,
					ULONG MaximumRecordSize,
					DWORD Flags,
					KtlLogStream::SPtr& LogStream,
					KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );

                VOID
                OnCompleted(
                    );

                VOID
                OnReuse(
                    );
                
            private:
                VOID LogStreamCreated(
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
                ULONG _MaximumMetaDataLength;
                LONGLONG _MaximumStreamSize;
                ULONG _MaximumRecordSize;
                DWORD _Flags;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamUser::SPtr _LogStream;
                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncCreateLogStreamContextUser;
        
        NTSTATUS
        CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context) override;

        class AsyncDeleteLogStreamContextUser : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                VOID
                StartDeleteLogStream(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                DeleteLogStreamAsync(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
            private:
                VOID LogStreamDeleted(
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
        
        NTSTATUS
        CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context) override;

        class AsyncOpenLogStreamContextUser : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncOpenLogStreamContextUser);

            friend KtlLogContainerUser;
            
            public:
                VOID
                StartOpenLogStream(
                    const KtlLogStreamId& LogStreamId,
                    ULONG* MaximumMetaDataSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
				ktl::Awaitable<NTSTATUS>
				OpenLogStreamAsync(
					const KtlLogStreamId& LogStreamId,
					ULONG* MaximumMetaDataSize,
					KtlLogStream::SPtr& LogStream,
					KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
            private:
                VOID LogStreamOpened(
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
                ULONG* _MaximumMetaDataLength;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamUser::SPtr _LogStream;
                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogContainerUser::AsyncOpenLogStreamContextUser;
        
        NTSTATUS
        CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context) override;

        class AsyncEnumerateStreamsContextUser : public AsyncEnumerateStreamsContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncEnumerateStreamsContextUser);

            friend KtlLogContainerUser;
            
            public:
                VOID
                StartEnumerateStreams(
                    KArray<KtlLogStreamId>& LogStreamIds,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;
                    
#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                EnumerateStreamsAsync(
                    KArray<KtlLogStreamId>& LogStreamIds,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
            private:
                VOID StreamsEnumerated(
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
        
        NTSTATUS
        CreateAsyncEnumerateStreamsContext(AsyncEnumerateStreamsContext::SPtr& Context) override;

        class AsyncCloseContextUser : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCloseContextUser);

            friend KtlLogContainerUser;
            
            public:
                VOID
                StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                );

#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
                );
#endif
                
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
                VOID
                OnCompleted(
                    ) override ;

            private:
                VOID CloseCompleted(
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
        
        NTSTATUS
        CreateAsyncCloseContext(AsyncCloseContextUser::SPtr& Context);

        NTSTATUS StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        );

#if defined(K_UseResumable)
        ktl::Awaitable<NTSTATUS>
        CloseAsync(KAsyncContextBase* const ParentAsyncContext) override;
#endif
        
    private:
        OpenCloseDriver::SPtr _DeviceHandle;       
        DevIoControlUser::SPtr _DevIoCtl;
        RequestMarshallerUser::SPtr _Marshaller;
        BOOLEAN _IsClosed;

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
        
        ULONGLONG GetObjectId()
        {
            return(_ObjectId);
        }
        
    protected:
        VOID SetObjectId(
            ULONGLONG ObjectId
            )
        {
            _ObjectId = ObjectId;
        }

        static VOID DeleteObjectCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
                
    private:
        ULONGLONG _ObjectId;

    public:
        NTSTATUS
        StartOpenLogManager(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;

#if defined(K_UseResumable)
        ktl::Awaitable<NTSTATUS>
        OpenLogManagerAsync(
            KAsyncContextBase* const ParentAsync,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr) override;
#endif

        NTSTATUS
        StartCloseLogManager(
            KAsyncContextBase* const ParentAsync,
            CloseCompletionCallback CloseCallbackPtr) override;

#if defined(K_UseResumable)
        ktl::Awaitable<NTSTATUS>
        CloseLogManagerAsync(
            KAsyncContextBase* const ParentAsync) override;
#endif
                
        class AsyncCreateLogContainerUser : public AsyncCreateLogContainer
        {
            K_FORCE_SHARED(AsyncCreateLogContainerUser);

            friend KtlLogManagerUser;
            
            public:
                VOID
                StartCreateLogContainer(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartCreateLogContainer(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartCreateLogContainer(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    DWORD Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartCreateLogContainer(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    DWORD Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                CreateLogContainerAsync(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<NTSTATUS>
                CreateLogContainerAsync(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<NTSTATUS>
                CreateLogContainerAsync(
                    KGuid const& DiskId,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    DWORD Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;

                ktl::Awaitable<NTSTATUS>
                CreateLogContainerAsync(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    DWORD Flags,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif

            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
                VOID
                OnCompleted(
                    );
            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );

                VOID LogContainerCreated(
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
                LONGLONG _LogSize;
                ULONG _MaximumRecordSize;
                ULONG _MaximumNumberStreams;
                ULONG _Flags;
                KtlLogContainer::SPtr* _ResultLogContainerPtr;

                //
                // Members needed for functionality
                //
                KtlLogContainerUser::SPtr _LogContainer;

                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogManagerUser::AsyncCreateLogContainerUser;
    
        NTSTATUS
        CreateAsyncCreateLogContainerContext(AsyncCreateLogContainer::SPtr& Context) override ;

        
        class AsyncOpenLogContainerUser : public AsyncOpenLogContainer
        {
            K_FORCE_SHARED(AsyncOpenLogContainerUser);

            friend KtlLogManagerUser;
            
        public:
            VOID
            StartOpenLogContainer(
                const KGuid& DiskId,
                const KtlLogContainerId& LogId,
                KtlLogContainer::SPtr& LogContainer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<NTSTATUS>
            OpenLogContainerAsync(
                const KGuid& DiskId,
                const KtlLogContainerId& LogId,
                KAsyncContextBase* const ParentAsyncContext,
                KtlLogContainer::SPtr& LogContainer) override;
#endif

            VOID
            StartOpenLogContainer(
                KString const & Path,
                const KtlLogContainerId& LogId,
                KtlLogContainer::SPtr& LogContainer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<NTSTATUS>
            OpenLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogId,
                KAsyncContextBase* const ParentAsyncContext,
                KtlLogContainer::SPtr& LogContainer) override;
#endif

            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
                VOID
                OnCompleted(
                    );
            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );

                VOID OpenLogContainerCompletion(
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

        NTSTATUS
        CreateAsyncOpenLogContainerContext(AsyncOpenLogContainer::SPtr& Context) override ;


        class AsyncDeleteLogContainerUser : public AsyncDeleteLogContainer
        {
            K_FORCE_SHARED(AsyncDeleteLogContainerUser);

            friend KtlLogManagerUser;
            
        public:
            VOID
            StartDeleteLogContainer(
                const KGuid& DiskId,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;
            
            VOID
            StartDeleteLogContainer(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
            ktl::Awaitable<NTSTATUS>
            DeleteLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext) override;
#endif   
            
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
                VOID
                OnCompleted(
                    );
            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );

                VOID LogContainerDeleted(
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
 
        NTSTATUS
        CreateAsyncDeleteLogContainerContext(AsyncDeleteLogContainer::SPtr& Context) override;

        class AsyncEnumerateLogContainersUser : public AsyncEnumerateLogContainers
        {
            K_FORCE_SHARED(AsyncEnumerateLogContainersUser);

            friend KtlLogManagerUser;
            
        public:
            VOID
            StartEnumerateLogContainers(
                const KGuid& DiskId,
                KArray<KtlLogContainerId>& LogIdArray,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;
            
            protected:
                VOID
                OnStart(
                    );
                
                VOID
                OnReuse(
                    );
                
                VOID
                OnCompleted(
                    );
            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );

                VOID LogContainersEnumerated(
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
 
        NTSTATUS
        CreateAsyncEnumerateLogContainersContext(AsyncEnumerateLogContainers::SPtr& Context) override;

        
        class AsyncConfigureContextUser : public AsyncConfigureContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncConfigureContextUser);

            friend KtlLogManagerUser;
            
            public:
                VOID
                StartConfigure(
                    ULONG Code,
                    KBuffer* const InBuffer,
                    ULONG& Result,
                    KBuffer::SPtr& OutBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

            protected:
                VOID
                OnStart(
                    );

                VOID
                OnReuse(
                    );

            private:
                VOID DoComplete(
                    NTSTATUS Status
                    );
                
                VOID ConfigureCompleted(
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
                ULONG _Code;
                KBuffer::SPtr _InBuffer;
                ULONG* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality
                //                
                DevIoControlUser::SPtr _DevIoCtl;
                RequestMarshallerUser::SPtr _Marshaller;
        };

        friend KtlLogManagerUser::AsyncConfigureContextUser;
        
        NTSTATUS
        CreateAsyncConfigureContext(AsyncConfigureContext::SPtr& Context) override ;
        
        
    protected:
        using KAsyncContextBase::Cancel;

        VOID OnServiceOpen() override ;   // StartOpen() was called and accepted; default: calls CompleteOpen(STATUS_SUCCESS)
        VOID OnServiceClose() override ;  // StartClose() was called and accepted; default: calls CompleteClose(STATUS_SUCCESS)
        VOID OnServiceReuse() override ;  // Reuse() was called; default: nothing 

    private:

        typedef enum { Initial, OpenDeviceHandle, CreateLogManager, CloseDeviceHandle, Completed, CompletedWithError } FSMState;
        
        FSMState _CloseState;
        VOID CloseLogManagerFSM(
            NTSTATUS Status
        );

        VOID CloseLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        FSMState _OpenState;
        VOID OpenLogManagerFSM(
            NTSTATUS Status
        );

        VOID OpenLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID DoCompleteOpen(
            NTSTATUS Status
        );
        
        VOID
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

