// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

class FileObjectTable;

class KtlLogManagerKernel;
class KtlLogContainerKernel;
class KtlLogStreamKernel;

template <class T, class KeyType>
class ActiveListNoSpinlock
{
    public:
        ActiveListNoSpinlock(ULONG LinkOffset) :
                _List(LinkOffset),
                _EmptyEvent(true,         // Manual Reset
                            false),       // Initial state
                _EmptyAsyncEvent(true,    // Manual Reset
                                 false),  // Initial state
                _SignalWhenEmpty(false)
        {
        }

        ~ActiveListNoSpinlock()
        {
        }

        NTSTATUS CreateWaitContext(
            KAllocator& Allocator,
            ULONG AllocationTag,
            KAsyncEvent::WaitContext::SPtr& WaitContext
            )
        {
            NTSTATUS status;
            
            status = _EmptyAsyncEvent.CreateWaitContext(AllocationTag, Allocator, WaitContext);
            
            return(status);
        }
        
        NTSTATUS Add(
            T* Entry
        )
        {
            NTSTATUS status;
            
            if (! _SignalWhenEmpty)
            {            
                _List.AppendTail(Entry);
                status = STATUS_SUCCESS;
            } else {
                status = STATUS_FILE_CLOSED;
            }
            
            return(status);
        }

        BOOLEAN Remove(
            T* Entry
        )
        {
            BOOLEAN b = false;
            
            b = (_List.Remove(Entry) != NULL);

            if (b)
            {
                if (_SignalWhenEmpty && (_List.IsEmpty()))
                {
                    _EmptyEvent.SetEvent();
                    _EmptyAsyncEvent.SetEvent();
                }
            }
            
            return(b);
        }

        T* RemoveHead(
        )
        {
            T* entry = NULL;
            
            entry = _List.RemoveHead();

            if (_SignalWhenEmpty && (_List.IsEmpty()))
            {
                _EmptyEvent.SetEvent();
                _EmptyAsyncEvent.SetEvent();
            }
            
            return(entry);
        }

        T*
        PeekHead(
            )
        {
            return(_List.PeekHead());
        }

        T*
        Next(
            T* Previous
            )
        {
            T* entry = _List.Successor(Previous);
            return(entry);
        }

        T*
        Find(
            KeyType* Key
        )
        {
            T* entry = NULL;

            entry = _List.PeekHead();
            while (entry)
            {
                if (entry->IsMyKey(*Key))
                {
                    return(entry);
                }

                entry = _List.Successor(entry);
            }
            
            return(NULL);
        }
        
        BOOLEAN IsListEmpty(
        )
        {
            BOOLEAN b = false;
            
            b = _List.IsEmpty();
            
            return(b);
        }
        
        BOOLEAN IsOnList(
          T* Entry
        )
        {
            BOOLEAN b = false;
            
            b = _List.IsOnList(Entry);
            
            return(b);
        }
        
        VOID WaitForEmpty(
        )
        {
            KInvariant(_SignalWhenEmpty == true);

            if (_List.IsEmpty())
            {
                return;
            }

            _EmptyEvent.WaitUntilSet();
        }

        VOID SignalWhenEmpty(
        )
        {
            _SignalWhenEmpty = true;
            
            if (_List.IsEmpty())
            {
                _EmptyEvent.SetEvent();
                _EmptyAsyncEvent.SetEvent();
            }
        }
        
    protected:
        KNodeList<T> _List;
        KEvent _EmptyEvent;
        KAsyncEvent _EmptyAsyncEvent;
        BOOLEAN _SignalWhenEmpty;
};

template <class T, class KeyType>
class ActiveList : public ActiveListNoSpinlock<T, KeyType>
{
    public:
        ActiveList(ULONG LinkOffset) :
            ActiveListNoSpinlock<T, KeyType>(LinkOffset)
        {
        }

        ~ActiveList()
        {
        }

        NTSTATUS Add(
            T* Entry
        )
        {
            NTSTATUS status = STATUS_SUCCESS;
            
            K_LOCK_BLOCK(_Lock)
            {
                status = __super::Add(Entry);
            }

            return(status);
        }

        BOOLEAN Remove(
            T* Entry
        )
        {
            BOOLEAN b = false;
            
            K_LOCK_BLOCK(_Lock)
            {
                b = __super::Remove(Entry);
            }
            return(b);
        }

        T* RemoveHead(
        )
        {
            T* entry = NULL;
            
            K_LOCK_BLOCK(_Lock)
            {
                entry = __super::RemoveHead();
            }
            
            return(entry);
        }

        T*
        PeekHead(
            )
        {
            T* entry = NULL;
            
            K_LOCK_BLOCK(_Lock)
            {
                entry = __super::PeekHead();
            }
            
            return(entry);
        }

        T*
        Next(
            T* Previous
            )
        {
            T* entry = NULL;
            
            K_LOCK_BLOCK(_Lock)
            {
                entry = __super::Next(Previous);
            }
            
            return(entry);
        }

        T*
        Find(
            KeyType* Key
        )
        {
            T* entry = NULL;

            K_LOCK_BLOCK(_Lock)
            {
                entry = __super::Find(Key);
            }
            
            return(entry);
        }
        
        BOOLEAN IsListEmpty(
        )
        {
            BOOLEAN b = false;
            
            K_LOCK_BLOCK(_Lock)
            {
                b = __super::IsListEmpty();
            }
            
            return(b);
        }
        
        BOOLEAN IsOnList(
          T* Entry
        )
        {
            BOOLEAN b = false;
            
            K_LOCK_BLOCK(_Lock)
            {
                b = __super::IsOnList(Entry);
            }
            
            return(b);
        }
        
        VOID WaitForEmpty(
        )
        {
            KInvariant((this->_SignalWhenEmpty) == true);

            K_LOCK_BLOCK(_Lock)
            {
                if (__super::IsListEmpty())
                {
                    return;
                }
            }

            this->_EmptyEvent.WaitUntilSet();
        }

        VOID SignalWhenEmpty(
        )
        {
            K_LOCK_BLOCK(_Lock)
            {
                __super::SignalWhenEmpty();
            }
        }
        
    private:
        std::mutex _Lock;
};

//
// This class allows contexts to be kept on an ActiveList and managed
// by the active list
//
class RequestMarshallerKernel;

class ActiveContext : public KObject<ActiveContext>
{
    public:        
        ActiveContext(
            );
        
        ~ActiveContext(
            );
    
        VOID
        SetMarshaller(RequestMarshallerKernel& Marshaller
            )
        {
            _Marshaller = &Marshaller;
        }

#if defined(UDRIVER) || defined(KDRIVER)
        RequestMarshallerKernel* GetMarshaller()
        {
            return(_Marshaller);
        }
#endif
#ifdef UPASSTHROUGH
        class DummyMarshaller
        {
            public:
                DummyMarshaller() { _ObjectMethod = RequestMarshaller::OBJECT_METHOD::ObjectMethodNone; };
                ~DummyMarshaller() {};
            
                ULONGLONG GetRequestId() { return(0); };
                
                RequestMarshaller::OBJECT_METHOD GetObjectMethod()
                {
                    return(_ObjectMethod);
                }

                VOID SetObjectMethod(RequestMarshaller::OBJECT_METHOD ObjectMethod) { _ObjectMethod = ObjectMethod; };
            private:
                RequestMarshaller::OBJECT_METHOD _ObjectMethod;
                
        };

        DummyMarshaller _DummyMarshaller;
        DummyMarshaller* GetMarshaller()
        {
            return(&_DummyMarshaller);
        }
#endif
        
        VOID SetParent(
            PVOID Parent
        )
        {
            _Parent = Parent;
        }

        PVOID& GetParent()
        {
            return(_Parent);
        }

        BOOLEAN IsCancelled()
        {
            return(_IsCancelled);
        }
        
        VOID SetCancelFlag()
        {
            _IsCancelled = true;
        }
        
    public:
        static const ULONG _LinkOffset;
        
    private:
        KListEntry _ListEntry;
        BOOLEAN _IsCancelled;
        BOOLEAN _IsStarted;
        RequestMarshallerKernel* _Marshaller;
        PVOID _Parent;
};

//************************************************************************************
//
// KtlLogStream Implementation
//
//************************************************************************************
class KtlLogStreamKernel : public KtlLogStream
{
    K_FORCE_SHARED(KtlLogStreamKernel);

    friend FileObjectTable;
    friend KtlLogContainerKernel;
    friend RequestMarshallerKernel;

    public:
        KtlLogStreamKernel(
            KtlLogContainerKernel& LogContainer,
            KGuid DiskId,
            ULONG CoreLoggerMetadataOverhead
                           
        );

#if defined(UDRIVER) || defined(KDRIVER)
        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(RequestMarshaller::LogStream);
        }

        VOID SetObjectId(
            ULONGLONG ObjectId
            )
        {
            KInvariant(_ObjectId == 0);
            _ObjectId = ObjectId;
        }
        
        ULONGLONG GetObjectId()
        {
            KInvariant(_ObjectId != 0);
            return(_ObjectId);
        }
#endif
        
        KtlLogStreamId GetLogStreamId()
        {
            return(_LogStreamId);
        }

        OverlayStream* GetOverlayStream()
        {
            return(_BaseLogStream.RawPtr());
        }
        
        static const ULONG OverlayLinkageOffset;

    public:
        BOOLEAN IsFunctional() override ;

        VOID
        QueryLogStreamId(KtlLogStreamId& LogStreamId) override;


        ULONG
        QueryReservedMetadataSize() override ;

        class AsyncQueryRecordRangeContextKernel : public AsyncQueryRecordRangeContext
        {
            K_FORCE_SHARED(AsyncQueryRecordRangeContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        NTSTATUS
        CreateAsyncQueryRecordRangeContext(AsyncQueryRecordRangeContext::SPtr& Context) override ;
        
        class AsyncReservationContextKernel : public AsyncReservationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReservationContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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

                VOID
                StartUpdateReservation(
                    LONGLONG ReservationDelta,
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
                OnCompleted(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID ReservationSizeChanged(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                LONGLONG _ReservationDelta;
                
                //
                // Members needed for functionality
                //
                OverlayStream::AsyncReservationContext::SPtr _BaseAsyncReservation;
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReservationContextKernel;
        
        NTSTATUS
        CreateAsyncReservationContext(AsyncReservationContext::SPtr& Context) override ;

        ULONGLONG
        QueryReservationSpace();
        
        class AsyncWriteContextKernel : public AsyncWriteContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
    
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;

            private:
                
                VOID WriteCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONGLONG _Version;
                ULONG _MetaDataLength;
                ULONGLONG _ReservationSpace;
                KIoBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                ULONGLONG* _LogSize;
                ULONGLONG* _LogSpaceRemaining;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncWriteContext::SPtr _BaseAsyncWrite;              
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncWriteContextKernel;

        NTSTATUS
        CreateAsyncWriteContext(AsyncWriteContext::SPtr& Context) override ;
        
        class AsyncReadContextKernel : public AsyncReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID ReadCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONGLONG* _Version;
                ULONG* _MetaDataLength;
                KIoBuffer::SPtr* _MetaDataBuffer;
                KIoBuffer::SPtr* _IoBuffer;

                //
                // Members needed for functionality
                //
                RvdLogStream::AsyncReadContext::ReadType _ReadType;
                KBuffer::SPtr _MetaDataKBuffer;
                OverlayStream::AsyncReadContext::SPtr _BaseAsyncRead;                
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReadContextKernel;

        NTSTATUS
        CreateAsyncReadContext(AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextKernel : public AsyncMultiRecordReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncMultiRecordReadContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                StartRead(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<NTSTATUS>
                ReadAsync(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID ReadCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncMultiRecordReadContextKernel;

        NTSTATUS
        CreateAsyncMultiRecordReadContext(KtlLogStream::AsyncMultiRecordReadContext::SPtr& Context);
        
        class AsyncQueryRecordContextKernel : public AsyncQueryRecordContext
        {
            K_FORCE_SHARED(AsyncQueryRecordContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        NTSTATUS
        CreateAsyncQueryRecordContext(AsyncQueryRecordContext::SPtr& Context) override ;
                

        class AsyncQueryRecordsContextKernel : public AsyncQueryRecordsContext
        {
            K_FORCE_SHARED(AsyncQueryRecordsContextKernel);

            friend RequestMarshallerKernel;
            friend KtlLogStreamKernel;
            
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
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
#ifdef USE_RVDLOGGER_OBJECTS
                KArray<RvdLogStream::RecordMetadata>* _ResultsArray;
#else
                KArray<RecordMetadata>* _ResultsArray;     
#endif

                //
                // Members needed for functionality
                //
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        NTSTATUS
        CreateAsyncQueryRecordsContext(AsyncQueryRecordsContext::SPtr& Context) override ;

        
        class AsyncTruncateContextKernel : public AsyncTruncateContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncTruncateContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                Truncate(
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint) override ;

                VOID
                StartTruncate(
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint,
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
                OnCompleted(
                    ) override ;

                VOID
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncTruncateContextKernel;
        
        NTSTATUS
        CreateAsyncTruncateContext(AsyncTruncateContext::SPtr& Context);

        
        class AsyncWriteMetadataContextKernel : public AsyncWriteMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteMetadataContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                StartWriteMetadata(
                    const KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID WriteMetadataCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncWriteMetadataContextKernel;
        
        NTSTATUS
        CreateAsyncWriteMetadataContext(AsyncWriteMetadataContext::SPtr& Context) override;

        class AsyncReadMetadataContextKernel : public AsyncReadMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadMetadataContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                StartReadMetadata(
                    KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID ReadMetadataCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReadMetadataContextKernel;
        
        NTSTATUS
        CreateAsyncReadMetadataContext(AsyncReadMetadataContext::SPtr& Context) override ;

        class AsyncIoctlContextKernel : public AsyncIoctlContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncIoctlContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID IoctlCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONG _ControlCode;
                KBuffer::SPtr _InBuffer;
                ULONG* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncIoctlContextOverlay::SPtr _AsyncIoctlContext;
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
                
        };

        friend KtlLogStreamKernel::AsyncIoctlContextKernel;
        
        NTSTATUS
        CreateAsyncIoctlContext(AsyncIoctlContext::SPtr& Context) override ;
   
        class AsyncCloseContextKernel : public KAsyncContextBase
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncCloseContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                void BindToParent(
                    KtlLogStreamKernel& LogStream
                    )
                {
                    KInvariant(_LogStream == nullptr);
                    _LogStream = &LogStream;
                }
                
                KtlLogStreamKernel::SPtr GetLogStream()
                {
                    return(_LogStream);
                }
                
                VOID
                StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

#ifdef UPASSTHROUGH
                VOID StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                );              
#endif
                
#if defined(K_UseResumable)   
                ktl::Awaitable<NTSTATUS>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
                    );
#endif
                
            private:
                enum { Initial, StartOperationDrain, CloseOverlayStream, Completed, CompletedWithError } _State;
                
                VOID FSMContinue(
                    NTSTATUS Status
                    );
                
                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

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

                VOID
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
#ifdef UPASSTHROUGH
                CloseCompletionCallback _CloseCallbackPtr;
                KAsyncContextBase* _ParentAsyncContext;             
#endif
                //
                // Members needed for functionality
                //
        };

        friend KtlLogStreamKernel::AsyncCloseContextKernel;
        
        NTSTATUS
        CreateAsyncCloseContext(AsyncCloseContextKernel::SPtr& Context);
        
        NTSTATUS StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        );
        
#if defined(K_UseResumable)
        // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
        // TODO: when kernel supports coroutines, actually implement this
        ktl::Awaitable<NTSTATUS>
        CloseAsync(KAsyncContextBase* const ParentAsyncContext) override;
#endif

        AsyncCloseContextKernel::SPtr& GetAutoCloseContext()
        {
            return(_AutoCloseContext);
        }

        class AsyncStreamNotificationContextKernel : public AsyncStreamNotificationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncStreamNotificationContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                OnCompleted(
                    ) override ;

                VOID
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
                ThresholdTypeEnum _ThresholdType;
                ULONGLONG _ThresholdValue;

                //
                // Members needed for functionality
                //
        };

        friend KtlLogStreamKernel::AsyncStreamNotificationContextKernel;
        
        NTSTATUS
        CreateAsyncStreamNotificationContext(AsyncStreamNotificationContext::SPtr& Context);

        
    private:
#ifdef UPASSTHROUGH
        NTSTATUS
        AdjustReservationSpace(LONGLONG ReservationDelta)
        {
            K_LOCK_BLOCK(_Lock)
            {
                if ((ReservationDelta < 0) && (_ReservationSpaceHeld < (-1 * ReservationDelta)))
                {
                    //
                    // Assert if removing more than is being held
                    //
                    return(STATUS_INVALID_PARAMETER);
                }

                _ReservationSpaceHeld += ReservationDelta;
            }
            return(STATUS_SUCCESS);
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
#endif
        
        NTSTATUS GenerateMetadataFileName(
            KWString& FileName
            );

        //
        // General routine for including an async as one running under
        // this stream. This should be called within the context's
        // Start(). It checks if the stream is still open and also
        // checks if the request had been previously cancelled.
        //
        NTSTATUS AddActiveContext(
            ActiveContext& Context
        );

        //
        // This is called when the request is ready to be completed. If
        // the routine returns TRUE then the thread calling has the
        // exclusive right to complete it. If FALSE then the thread may
        // not complete it as it has been completed by another thread
        //
        BOOLEAN RemoveActiveContext(
            ActiveContext& Context
        );

        BOOLEAN RemoveActiveContextNoSpinLock(
            ActiveContext& Context
        );

        //
        // This sets the cancel flag associated with the active
        // context. If the context has not been added to the list then
        // AddActiveContext will see the flag and cancel the context.
        //
        VOID SetCancelFlag(
            ActiveContext& Context
        );                         
        
        //
        // This will cancel all threshold contexts that are outstanding
        // with STATUS_CANCELLED
        //
        VOID CancelAllThresholdContexts(
        );

    public:
        //
        // This will perform a check of the threshold contexts for a
        // stream and complete those that are triggered based upon the
        // passed percentage
        //
        VOID CheckThresholdContexts(
            ULONG Percentage,
            NTSTATUS CompletionStatus = STATUS_SUCCESS
        );
                    
    private:
        KtlLogStreamId _LogStreamId;        // Cached value of the log stream id
        KGuid _DiskId;                      // Disk Id on which the stream lies
        OverlayStream::SPtr _BaseLogStream;
#if defined(UDRIVER) || defined(KDRIVER)
        ULONGLONG _ObjectId;
#endif
        
#ifdef UPASSTHROUGH
        std::mutex _Lock;
        LONGLONG _ReservationSpaceHeld;
#endif

        KSharedPtr<KtlLogContainerKernel> _LogContainer;        
        ActiveContext _ActiveContext;

        KListEntry _OverlayStreamEntry;
        
        ActiveListNoSpinlock<ActiveContext, ULONGLONG> _ContextList;
        std::mutex _ThisLock;
        BOOLEAN _IsClosed;
        BOOLEAN _IsOnContainerActiveList;
        
        ULONG _CoreLoggerMetadataOverhead;
        
        AsyncCloseContextKernel::SPtr _AutoCloseContext;        
		KInstrumentedComponent::SPtr _WriteIC;
};

//************************************************************************************
//
// KtlLogContainer Implementation
//
//************************************************************************************

class KtlLogContainerKernel : public KtlLogContainer
{
    K_FORCE_SHARED(KtlLogContainerKernel);

    friend FileObjectTable;
    friend KtlLogManagerKernel;
    
    public:
        KtlLogContainerKernel(
            KtlLogContainerId LogContainerId,
            KGuid DiskId
        );                         

#if defined(UDRIVER) || defined(KDRIVER)
        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(RequestMarshaller::LogContainer);
        }
        
        VOID SetObjectId(
            ULONGLONG ObjectId
            )
        {
            KInvariant(_ObjectId == 0);
            _ObjectId = ObjectId;
        }
        
        ULONGLONG GetObjectId()
        {
            KInvariant(_ObjectId != 0);
            return(_ObjectId);
        }
#endif
        
        static const ULONG OverlayLinkageOffset;
        
    public:     
        BOOLEAN IsFunctional() override;        

        KtlLogContainerId& GetLogContainerId()
        {
            return(_LogContainerId);
        }
        
        class AsyncAssignAliasContextKernel : public AsyncAssignAliasContext
        {
            K_FORCE_SHARED(AsyncAssignAliasContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:

                VOID
                StartAssignAlias(
                    KString::CSPtr& Alias,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<NTSTATUS>
            AssignAliasAsync(
                KString::CSPtr& Alias,
                KtlLogStreamId LogStreamId,
                KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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

                VOID
                OnCancel(
                    ) override ;
                
            private:
                VOID AliasAssigned(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };
        
        friend KtlLogContainerKernel::AsyncAssignAliasContextKernel;

        NTSTATUS
        CreateAsyncAssignAliasContext(AsyncAssignAliasContext::SPtr& Context) override ;

        class AsyncRemoveAliasContextKernel : public AsyncRemoveAliasContext
        {
            K_FORCE_SHARED(AsyncRemoveAliasContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                StartRemoveAlias(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<NTSTATUS>
                RemoveAliasAsync(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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

                VOID
                OnCancel(
                    ) override ;
                
            private:
                VOID AliasRemoved(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncRemoveAliasContextKernel;
        
        NTSTATUS
        CreateAsyncRemoveAliasContext(AsyncRemoveAliasContext::SPtr& Context) override ;
        
        class AsyncResolveAliasContextKernel : public AsyncResolveAliasContext
        {
            K_FORCE_SHARED(AsyncResolveAliasContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                StartResolveAlias(
                    KString::CSPtr& Alias,
                    KtlLogStreamId* LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<NTSTATUS>
            ResolveAliasAsync(
                KString::CSPtr& Alias,
                KtlLogStreamId* LogStreamId,
                KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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

                VOID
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };
        
        friend KtlLogContainerKernel::AsyncAssignAliasContextKernel;
        
        NTSTATUS
        CreateAsyncResolveAliasContext(AsyncResolveAliasContext::SPtr& Context) override ;
        
        
        class AsyncCreateLogStreamContextKernel : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;
                
            private:
                enum { Initial, CreateStream } _State;
                
                VOID LogStreamCreateFSM(
                    NTSTATUS Status
                    );
                
                VOID LogStreamCreateCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONG _MaximumMetaDataLength;
                LONGLONG _MaximumStreamSize;
                ULONG _MaximumRecordSize;
                DWORD _Flags;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamKernel::SPtr _LogStream;
                OverlayLog::AsyncCreateLogStreamContextOverlay::SPtr _BaseAsyncCreateLogStream;
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncCreateLogStreamContextKernel;
        
        NTSTATUS
        CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context) override;

        class AsyncDeleteLogStreamContextKernel : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                StartDeleteLogStream(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<NTSTATUS>
                DeleteLogStreamAsync(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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

                VOID
                OnCancel(
                    ) override ;
                
            private:
                VOID LogStreamDeleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel;
        
        NTSTATUS
        CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context) override;

        class AsyncOpenLogStreamContextKernel : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncOpenLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                VOID
                StartOpenLogStream(
                    const KtlLogStreamId& LogStreamId,
                    ULONG* MaximumMetaDataSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;
                
            private:
                VOID LogStreamOpened(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONG* _MaximumMetaDataLength;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamKernel::SPtr _LogStream;
                OverlayLog::AsyncOpenLogStreamContextOverlay::SPtr _BaseAsyncOpenLogStream;
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncOpenLogStreamContextKernel;
        
        NTSTATUS
        CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context) override;


        class AsyncEnumerateStreamsContextKernel : public AsyncEnumerateStreamsContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncEnumerateStreamsContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCompleted(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;
                
            private:
                VOID Completion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                BOOLEAN _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel;
        
        NTSTATUS
        CreateAsyncEnumerateStreamsContext(AsyncEnumerateStreamsContext::SPtr& Context) override;

        
        class AsyncCloseContextKernel : public KAsyncContextBase
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncCloseContextKernel);

            friend KtlLogContainerKernel;
            
            public:
                void BindToParent(
                    KtlLogContainerKernel& LogContainer
                    )
                {
                    KInvariant(_LogContainer == nullptr);
                    _LogContainer = &LogContainer;
                }
                
                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                                
                VOID
                StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

#ifdef UPASSTHROUGH
                VOID
                AsyncCloseContextKernel::StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                    );
#endif              
#if defined(K_UseResumable)
                ktl::Awaitable<NTSTATUS>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
                    );
#endif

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

                VOID
                OnCancel(
                    ) override ;

            private:
                enum { Initial, StartOperationDrain, CloseOverlayLog,
                       Completed, CompletedWithError } _State;
                
                VOID
                FSMContinue(
                    NTSTATUS Status
                    );
                
                
            private:
                //
                // General members
                //
                KtlLogContainerKernel::SPtr _LogContainer;         
                
                //
                // Parameters to api
                //
#ifdef UPASSTHROUGH
                CloseCompletionCallback _CloseCallbackPtr;
                KAsyncContextBase* _ParentAsyncContext;             
#endif

                //
                // Members needed for functionality
                //
                OverlayManager::AsyncCloseLogOverlay::SPtr _BaseAsyncCloseLog;
                KAsyncEvent::WaitContext::SPtr _WaitContext;
        };

        friend KtlLogContainerKernel::AsyncCloseContextKernel;
        
        NTSTATUS
        CreateAsyncCloseContext(AsyncCloseContextKernel::SPtr& Context);
        
        NTSTATUS StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        );

#if defined(K_UseResumable)
        ktl::Awaitable<NTSTATUS>
        CloseAsync(KAsyncContextBase* const ParentAsyncContext) override;
#endif

        AsyncCloseContextKernel::SPtr& GetAutoCloseContext()
        {
            return(_AutoCloseContext);
        }

        //
        // General routine for including an async as one running under
        // this container. This should be called within the context's
        // Start(). It checks if the container is still open and also
        // checks if the request had been previously cancelled.
        //
        // This is also used by streams that are created under this
        // container. If the container is closed then this will fail
        // and the stream unable to be added to the list and the stream
        // creation/open will fail.
        //
        NTSTATUS AddActiveContext(
            ActiveContext& Context
        );

        //
        // This is called when the request is ready to be completed. If
        // the routine returns TRUE then the thread calling has the
        // exclusive right to complete it. If FALSE then the thread may
        // not complete it as it has been completed by another thread
        //
        BOOLEAN RemoveActiveContext(
            ActiveContext& Context
        );

        BOOLEAN RemoveActiveContextNoSpinLock(
            ActiveContext& Context
        );

        //
        // This sets the cancel flag associated with the active
        // context. If the context has not been added to the list then
        // AddActiveContext will see the flag and cancel the context.
        //
        VOID SetCancelFlag(
            ActiveContext& Context
        );                         
                
    private:
        KtlLogContainerId _LogContainerId;
        KGuid _DiskId;         // Disk Id on which the container lies
        OverlayLog::SPtr _BaseLogContainer;
#if defined(UDRIVER) || defined(KDRIVER)
        ULONGLONG _ObjectId;
#endif

        KListEntry _OverlayContainerEntry;
        
        std::mutex _ThisLock;
        BOOLEAN _IsClosed;
        ActiveListNoSpinlock<ActiveContext, ULONGLONG> _ContextList;

        AsyncCloseContextKernel::SPtr _AutoCloseContext;
};

//************************************************************************************
//
// KtlLogManager Implementation
//
//************************************************************************************
class KtlLogManagerKernel : public KtlLogManager
{
    K_FORCE_SHARED(KtlLogManagerKernel);

    friend KtlLogManager;
    friend RequestMarshallerKernel;
    friend FileObjectTable;
    friend KtlLogStreamKernel;
    
    public:
#if defined(KDRIVER) || defined(UDRIVER) || defined(DAEMON)
        KtlLogManagerKernel(OverlayManager& GlobalOverlayManager);
#endif
        
#if defined(UDRIVER) || defined(KDRIVER)
        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(RequestMarshaller::LogManager);
        }
        
        VOID SetObjectId(
            ULONGLONG ObjectId
            )
        {
            KInvariant(_ObjectId == 0);
            _ObjectId = ObjectId;
        }
        
        ULONGLONG GetObjectId()
        {
            KInvariant(_ObjectId != 0);
            return(_ObjectId);
        }

#endif
        //
        // Service stubs
        //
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

#if defined(UPASSTHROUGH)
        ktl::Task OpenTask();
        ktl::Task CloseTask();
#endif
        
        class AsyncCreateLogContainerKernel : public AsyncCreateLogContainer
        {
            K_FORCE_SHARED(AsyncCreateLogContainerKernel);

            friend KtlLogManagerKernel;
            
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
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                VOID
                StartCreateLogContainer(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    LONGLONG LogSize,
                    ULONG MaximumNumberStreams,
                    ULONG MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
                OnCompleted(
                    ) override ;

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
                VOID LogContainerCreated(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                LONGLONG _LogSize;
                ULONG _MaximumRecordSize;
                ULONG _MaximumNumberStreams;
                ULONG _Flags;
                KtlLogContainer::SPtr* _ResultLogContainerPtr;

                //
                // Members needed for functionality
                //
                KtlLogContainerKernel::SPtr _LogContainer;
                OverlayManager::AsyncCreateLogOverlay::SPtr _BaseAsyncCreateLogContainer;
        };

        friend KtlLogManagerKernel::AsyncCreateLogContainerKernel;
    
        NTSTATUS
        CreateAsyncCreateLogContainerContext(AsyncCreateLogContainer::SPtr& Context) override ;

        
        class AsyncOpenLogContainerKernel : public AsyncOpenLogContainer
        {
            K_FORCE_SHARED(AsyncOpenLogContainerKernel);

            friend KtlLogManagerKernel;
            
        public:
            VOID
            StartOpenLogContainer(
                const KGuid& DiskId,
                const KtlLogContainerId& LogId,
                KtlLogContainer::SPtr& LogContainer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<NTSTATUS>
            OpenLogContainerAsync(
                const KGuid& DiskId,
                const KtlLogContainerId& LogContainerId,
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
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<NTSTATUS>
            OpenLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext,
                KtlLogContainer::SPtr& LogContainer) override;
#endif
            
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
                VOID DoComplete(
                    NTSTATUS status
                    );
                        
                VOID OpenLogContainerCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                enum { Initial, LookupLogId, OpenBaseLogContainer } _State;
                VOID OpenLogContainerFSM(
                    NTSTATUS Status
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

        NTSTATUS
        CreateAsyncOpenLogContainerContext(AsyncOpenLogContainer::SPtr& Context) override ;


        class AsyncDeleteLogContainerKernel : public AsyncDeleteLogContainer
        {
            K_FORCE_SHARED(AsyncDeleteLogContainerKernel);

            friend KtlLogManagerKernel;
            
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
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<NTSTATUS>
            DeleteLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext) override;
#endif   
            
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
                VOID DoComplete(
                    NTSTATUS status
                    );
                        
                VOID DeleteLogContainerCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                enum { Initial, LookupLogId, DeleteBaseLogContainer } _State;
                VOID DeleteLogContainerFSM(
                    NTSTATUS Status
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

        NTSTATUS
        CreateAsyncDeleteLogContainerContext(AsyncDeleteLogContainer::SPtr& Context) override;

        class AsyncEnumerateLogContainersKernel : public AsyncEnumerateLogContainers
        {
            K_FORCE_SHARED(AsyncEnumerateLogContainersKernel);

            friend KtlLogManagerKernel;
            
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;
                
            private:
                VOID LogContainersEnumerated(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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

        NTSTATUS
        CreateAsyncEnumerateLogContainersContext(AsyncEnumerateLogContainers::SPtr& Context) override;

        
        class AsyncConfigureContextKernel : public AsyncConfigureContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncConfigureContextKernel);

            friend KtlLogManagerKernel;
            friend RequestMarshallerKernel;
            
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
                    ) override ;

                VOID
                OnReuse(
                    ) override ;

                VOID
                OnCancel(
                    ) override ;

            private:
                VOID ConfigureCompleted(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                KtlLogManagerKernel::SPtr _LogManager;         
                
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
                OverlayManager::AsyncConfigureContextOverlay::SPtr _BaseAsyncConfigureContext;
        };

        friend KtlLogManagerKernel::AsyncConfigureContextKernel;
        
        NTSTATUS
        CreateAsyncConfigureContext(AsyncConfigureContext::SPtr& Context) override ;
        

        
    protected:
        using KAsyncContextBase::Cancel;

        VOID OnServiceOpen() override ;   // StartOpen() was called and accepted; default: calls CompleteOpen(STATUS_SUCCESS)
        VOID OnServiceClose() override ;  // StartClose() was called and accepted; default: calls CompleteClose(STATUS_SUCCESS)
        VOID OnServiceReuse() override ;  // Reuse() was called; default: nothing 

    public:
        static constexpr std::wstring_view _LogContainerType = L"Winfab Logical Log";
        
    private:
        NTSTATUS _FinalStatus;
#if defined(UDRIVER) || defined(KDRIVER)
        ULONGLONG _ObjectId;
#endif
        
        OverlayManager::SPtr _OverlayManager;

#if defined(UDRIVER) || defined(KDRIVER)
    // TODO: FOR DEBUGGING PURPOSES, REMOVE WHEN FIXED
    public:     
        FileObjectTable* _FileObjectTable;
        BOOLEAN _CleanupCalled;
    // TODO: FOR DEBUGGING PURPOSES, REMOVE WHEN FIXED
#endif
};

#if defined(UDRIVER) || defined(KDRIVER)
class KtlLogObjectHolder
{
    public:
        KtlLogObjectHolder() :
                _ObjectPtr(nullptr),
                _ObjectType(RequestMarshaller::NullObject),
                _ObjectId(0)
        {
        }
                
        ~KtlLogObjectHolder()
        {
        }
        
        KtlLogManager* GetLogManager()
        {
            KInvariant((_ObjectType == RequestMarshaller::LogManager));
            return(static_cast<KtlLogManager*>(_ObjectPtr.RawPtr()));
        }
        
        KtlLogContainer* GetLogContainer()
        {
            KInvariant((_ObjectType == RequestMarshaller::LogContainer));
            return(static_cast<KtlLogContainer*>(_ObjectPtr.RawPtr()));
        }
        
        KtlLogStream* GetLogStream()
        {
            KInvariant((_ObjectType == RequestMarshaller::LogStream));
            return(static_cast<KtlLogStream*>(_ObjectPtr.RawPtr()));
        }

        PVOID GetObjectPointer()
        {
            return(_ObjectPtr.RawPtr());
        }

        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(_ObjectType);
        }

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

        VOID ResetCloseContext(
        )
        {
            _CloseContext = nullptr;
        }
        
        VOID ClearObject(
        )
        {
            //
            // Force close any log containers or log streams
            //
            if (_ObjectType == RequestMarshaller::LogContainer)
            {
                if (_CloseContext)
                {
                    KtlLogContainerKernel::AsyncCloseContextKernel::SPtr closeContext;
                    closeContext = down_cast<KtlLogContainerKernel::AsyncCloseContextKernel>(_CloseContext);
                    
                    KDbgPrintfInformational("ClearContainerObject %p\n", closeContext.RawPtr());
                    
                    closeContext->StartClose(nullptr,
                                             nullptr);
                    _CloseContext = nullptr;
                }
            }

            if (_ObjectType == RequestMarshaller::LogStream)
            {
                if (_CloseContext)
                {
                    
                    KtlLogStreamKernel::AsyncCloseContextKernel::SPtr closeContext;
                    closeContext = down_cast<KtlLogStreamKernel::AsyncCloseContextKernel>(_CloseContext);
                    
                    KDbgPrintfInformational("ClearStreamObject %x %p\n", closeContext->GetLogStream() ? closeContext->GetLogStream()->GetLogStreamId().Get().Data1 : 0,
                                             closeContext.RawPtr());

                    closeContext->StartClose(nullptr,
                                             nullptr);
                    _CloseContext = nullptr;
                }
            }

            _ObjectPtr = nullptr;
        }
        
        VOID SetObject(
            RequestMarshaller::OBJECT_TYPE ObjectType,
            ULONGLONG ObjectId,
            KSharedBase* ObjectPtr,
            KSharedBase::SPtr& CloseContext
        )                          
        {
            KInvariant(_ObjectType == RequestMarshaller::NullObject);
            KInvariant(_ObjectPtr == nullptr);
            
            KInvariant((ObjectType == RequestMarshaller::NullObject) ||
                    (ObjectType == RequestMarshaller::LogManager) ||
                    (ObjectType == RequestMarshaller::LogContainer) ||
                    (ObjectType == RequestMarshaller::LogStream));
    
            
            _ObjectId = ObjectId;
            _ObjectType = ObjectType;
            _ObjectPtr = ObjectPtr;
            _CloseContext = CloseContext;
        }
        
    private:
        RequestMarshaller::OBJECT_TYPE _ObjectType;
        ULONGLONG _ObjectId;        
        KSharedBase::SPtr _ObjectPtr;
        KSharedBase::SPtr _CloseContext;
};

class FileObjectTable;

class KIoBufferElementKernel : public KIoBufferElement
{
    K_FORCE_SHARED(KIoBufferElementKernel);

    friend FileObjectTable;
    
    public:
        static NTSTATUS Create(
            FileObjectTable& FOT,
            BOOLEAN IsReadOnly,
#ifdef UDRIVER
            KIoBufferElement& IoBufferElementUser,
#endif
            PVOID Src,
            ULONG Size,
            KIoBufferElement::SPtr& IoBufferElement,
            KAllocator& Allocator,
            ULONG AllocationTag = KTL_TAG_IO_BUFFER
        );
            
    private:
        KListEntry _ListEntry;
        KSharedPtr<FileObjectTable> _FOT;
#ifdef UDRIVER
        KIoBufferElement::SPtr _IoBufferElementUser;
#endif
#ifdef KDRIVER
        PMDL _Mdl;
#endif

};
#endif   

#include "FileObjectTable.h"


#if defined(UDRIVER) || defined(KDRIVER)
//
// This is a struct that is used by the top layer to dispatch
// requests received from user mode. 
//
class RequestMarshallerKernel : public RequestMarshaller
{
    K_FORCE_SHARED(RequestMarshallerKernel);

    friend FileObjectTable;
    
    public:

        static NTSTATUS Create(
            RequestMarshallerKernel::SPtr& Result,
            KAllocator& Allocator,
            ULONG AllocationTag
        );

    public:     
        NTSTATUS ReadKIoBuffer(
            KIoBuffer::SPtr& IoBuffer,
            BOOLEAN IsReadOnly
        );

        NTSTATUS ReadKIoBufferElement(
            KIoBufferElement::SPtr& IoBufferElement,
            BOOLEAN IsReadOnly
            );
        
        NTSTATUS WriteObject(
            OBJECT_TYPE ObjectType,
            ULONGLONG ObjectId
        );

        NTSTATUS WriteKIoBuffer(
            KIoBuffer& IoBuffer
        );
        
        NTSTATUS WriteKIoBufferPreAlloc(
            KIoBuffer& IoBuffer,
            KIoBuffer& UserIoBuffer
        );

        NTSTATUS InitializeRequestFromUser(
            FileObjectTable::SPtr& FOT,
            KtlLogObjectHolder& Object
            );

        NTSTATUS VerifyOutBufferSize(
            ULONG OutBufferSizeNeeded
        );

        VOID SetOutBufferSizeNeeded(
            ULONG OutBufferSizeNeeded
        )
        {
            _WriteIndex = OutBufferSizeNeeded;
        }
                                     
        
        VOID FormatCreateObjectResponseToUser(
            OBJECT_TYPE ObjectType,
            ULONGLONG ObjectId
            );            

        VOID FormatResponseToUser(
            );            
        
        VOID Reset(
        );

        NTSTATUS MarshallRequest(
            PVOID WdfRequest,
            FileObjectTable::SPtr& FOT,
            DevIoControlKernel::SPtr& DevIoCtl,
            BOOLEAN* CompleteRequest,
            ULONG* OutBufferSize
            );

        NTSTATUS PerformRequest(
            FileObjectTable::SPtr& FOT,
            DevIoControlKernel::SPtr& DevIoCtl
            );

        VOID FormatOutputBuffer(
            ULONG& OutBufferSize,
            NTSTATUS& Status
        );
        
        VOID PerformCancel(
            );
        
        static VOID Cleanup(
            FileObjectTable& FOT
#ifdef UDRIVER
          , KAllocator& Allocator
#endif
            );

        RequestMarshaller::OBJECT_METHOD GetObjectMethod()
        {
            return(_ObjectMethod);
        }

        ULONGLONG GetRequestId()
        {
            return(_RequestId);
        }
        
    private:

        VOID
        CloseLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncServiceBase& Async,
            NTSTATUS Status
            );
        
        VOID CreateLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncServiceBase& Async,
            NTSTATUS Status
            );

        NTSTATUS CreateLogManagerMethod(
            );

        NTSTATUS CreateLogManagerCancel(
            );

        VOID CreateLogContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS CreateLogContainerMethod(
        );

        NTSTATUS CreateLogContainerMarshall(
        );
        
        VOID OpenLogContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS OpenLogContainerMethod(
         );

        NTSTATUS OpenLogContainerMarshall(
         );

        VOID DeleteLogContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS DeleteLogContainerMethod(
            );

        NTSTATUS DeleteLogContainerMarshall(
            );
        
        VOID EnumerateLogContainersCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS EnumerateLogContainersMethod(
            );

        NTSTATUS EnumerateLogContainersMarshall(
            );

        VOID ConfigureLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS ConfigureLogManagerMethod(
            );

        NTSTATUS ConfigureLogManagerMarshall(
            );

        
        NTSTATUS
        LogManagerObjectMethodRequest(
            OBJECT_METHOD ObjectMethod
            );

        VOID CreateLogStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS CreateLogStreamMethod(
            );

        NTSTATUS CreateLogStreamMarshall(
            );

        VOID DeleteLogStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS DeleteLogStreamMethod(
            );

        NTSTATUS DeleteLogStreamMarshall(
            );

        VOID OpenLogStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS OpenLogStreamMethod(
            );

        NTSTATUS OpenLogStreamMarshall(
            );

        VOID CloseContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS CloseContainerMethod(
            );

        NTSTATUS CloseContainerMarshall(
            );

        VOID AssignAliasCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS AssignAliasMethod(
            );

        NTSTATUS AssignAliasMarshall(
            );

        VOID RemoveAliasCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        NTSTATUS RemoveAliasMethod(
            );
        
        NTSTATUS RemoveAliasMarshall(
            );
        
        VOID ResolveAliasCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
                
        NTSTATUS ResolveAliasMethod(
            );
                
        NTSTATUS ResolveAliasMarshall(
            );
                
        VOID EnumerateStreamsCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
                
        NTSTATUS EnumerateStreamsMethod(
            );
                
        NTSTATUS EnumerateStreamsMarshall(
            );
                
        NTSTATUS
        LogContainerObjectMethodRequest(
            OBJECT_METHOD ObjectMethod
            );


        VOID QueryRecordRangeCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS QueryRecordRangeMethod(
            );

        NTSTATUS QueryRecordRangeMarshall(
            );

        VOID QueryRecordCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS QueryRecordMethod(
            );

        NTSTATUS QueryRecordMarshall(
            );

        VOID QueryRecordsCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS QueryRecordsMethod(
            );

        NTSTATUS QueryRecordsMarshall(
            );

        VOID WriteCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS WriteMethod(
            );

        NTSTATUS WriteMarshall(
            );

        VOID ReadCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS ReadMethod(
            );

        NTSTATUS ReadMarshall(
            );

        VOID MultiRecordReadCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS MultiRecordReadMethod(
            );

        NTSTATUS MultiRecordReadMarshall(
            );

        VOID TruncateCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS TruncateMethod(
            );

        NTSTATUS TruncateMarshall(
            );

        VOID WriteMetadataCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS WriteMetadataMethod(
            );

        NTSTATUS WriteMetadataMarshall(
            );

        VOID ReservationCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS ReservationMethod(
            );

        NTSTATUS ReservationMarshall(
            );

        VOID ReadMetadataCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        NTSTATUS ReadMetadataMethod(
            );
        
        NTSTATUS ReadMetadataMarshall(
            );
        
        VOID IoctlCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        NTSTATUS IoctlMethod(
            );
        
        NTSTATUS IoctlMarshall(
            );
        
        VOID CloseStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS CloseStreamMethod(
            );

        NTSTATUS CloseStreamMarshall(
            );

        VOID StreamNotificationCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS StreamNotificationMethod(
            );

        NTSTATUS StreamNotificationMarshall(
            );

        NTSTATUS
        LogStreamObjectMethodRequest(
            OBJECT_METHOD ObjectMethod
            );
                
        NTSTATUS CreateObjectRequest(
            );
        
        NTSTATUS DeleteObjectMethod(
            );
        
        NTSTATUS DeleteObjectRequest(
            );
        
        NTSTATUS ObjectMethodRequest(
            );

        NTSTATUS
        SingleContextCancel(
            );      
        
        VOID CompleteRequest(
            NTSTATUS Status
            );

        typedef KDelegate<NTSTATUS(
            )> ObjectMethodCallback;

        typedef KDelegate<NTSTATUS(
            )> ObjectCancelCallback;

    public:

        BOOLEAN IsMyKey(
            ULONGLONG& Key
            )
        {
            return(_RequestId == Key);
        }
        
    private:
        //
        // General members
        //
        PVOID _WdfRequest;      
        KListEntry _ListEntry;
        ULONGLONG _RequestId;
        RequestMarshallerKernel::ObjectCancelCallback _ObjectCancelCallback;
        RequestMarshaller::OBJECT_METHOD _ObjectMethod;

        //
        // Parameters to api
        //
        FileObjectTable::SPtr _FOT;
        DevIoControlKernel::SPtr _DevIoCtl;
        
        //
        // Members needed for functionality
        //        
        RequestMarshaller::REQUEST_BUFFER* _Request;
        
        KtlLogObjectHolder _ParentObject;

        KtlLogManagerKernel::SPtr _LogManager;
        KtlLogContainerKernel::SPtr _LogContainer;
        KtlLogStreamKernel::SPtr _LogStream;


        FileObjectEntry::SPtr _FileObjectEntry;
        
        //
        // Parameters to the various methods that need to be invoked
        //
        KAsyncContextBase::SPtr _Context;       
        ObjectMethodCallback _ObjectMethodCallback;


        // CONSIDER: Unionize these parameters
        
        //
        // CreateLogManager
        //
        OBJECT_TYPEANDID _ObjectTypeAndId;

        //
        // DeleteObject
        //

        //
        // CreateLogContainer
        //
        KGuid _DiskId;
        KtlLogContainerId _LogContainerId;
        LONGLONG _LogSize;
        ULONG _MaximumRecordSize;
        ULONG _MaximumNumberStreams;
        DWORD _Flags;

        //
        // OpenLogContainer
        //
//      KGuid _DiskId;
//      KtlLogContainerId _LogContainerId;
        
        //
        // DeleteLogContainer
        //
//      KGuid _DiskId;
//      KtlLogContainerId _LogContainerId;

        //
        // EnumerateLogContainers
        //
//      KGuid _DiskId;
        KArray<KtlLogContainerId> _LogIdArray;

        //
        // ConfigureLogManager
        //
        ULONG _Code;
        KBuffer::SPtr _InBuffer;
        ULONG _Result;
        KBuffer::SPtr _OutBuffer;
        
        //
        // CreateLogStream
        //
        KtlLogStreamId _LogStreamId;
        KtlLogStreamType _LogStreamType;
        KString::CSPtr _Alias;
        KString::CSPtr _Path;
        ULONG _MaximumMetaDataLength;
        LONGLONG _MaximumStreamSize;
//        ULONG _MaximumRecordSize;
//      DWORD _Flags;
        KBuffer::SPtr _SecurityDescriptor;
        
        //
        // DeleteLogStream
        //
//      KtlLogStreamId _LogStreamId;

        //
        // AssignAlias
        //
//      KtlLogStreamId _LogStreamId;
//      KString::CSPtr _Alias;

        //
        // RemoveAlias
        //
//      KString::CSPtr _Alias;

        //
        // ResolveAlias
        //
//      KString::CSPtr _Alias;

        //
        // EnumerateStreams
        //
        KArray<KtlLogStreamId> _LogStreamIdArray;

        //
        // LogStream::QueryRecordRange
        //
        KtlLogAsn _LowestAsn;
        KtlLogAsn _HighestAsn;
        KtlLogAsn _LogTruncationAsn;

        //
        // LogStream::QueryRecord
        //
        KtlLogAsn _Asn;
        
        ULONGLONG _Version;
#ifdef USE_RVDLOGGER_OBJECTS
        RvdLogStream::RecordDisposition _Disposition;
#else
        KtlLogStream::RecordDisposition _Disposition;
#endif
        ULONG _IoBufferSize;
        ULONGLONG _DebugInfo;

        //
        // LogStream::QueryRecords
        //
//      KtlLogAsn _LowestAsn;
//      KtlLogAsn _HighestAsn;
        
#ifdef USE_RVDLOGGER_OBJECTS
        KArray<RvdLogStream::RecordMetadata> _ResultsArray;
#else
        KArray<RecordMetadata> _ResultsArray;
#endif

        //
        // LogStream::Write
        //
        KtlLogAsn _RecordAsn;
//      ULONGLONG _Version;
        ULONG _MetaDataLength;
        ULONGLONG _ReservationSpace;
        KIoBuffer::SPtr _MetaDataBuffer;
        KIoBuffer::SPtr _IoBuffer;
        KIoBuffer::SPtr _PreAllocMetaDataBuffer;
        KIoBuffer::SPtr _PreAllocIoBuffer;
        ULONGLONG _CurrentLogSize;
        ULONGLONG _CurrentLogSpaceRemaining;

        //
        // LogStream::Reservation
        //
        LONGLONG _ReservationDelta;
        
        //
        // LogStream::Read
        //
        RvdLogStream::AsyncReadContext::ReadType _ReadType;
//      KtlLogAsn _RecordAsn;
        KtlLogAsn _ActualAsn;
//      ULONGLONG _Version;
//      ULONG _MetaDataLength;
//        KIoBuffer::SPtr _MetaDataBuffer;
//        KIoBuffer::SPtr _IoBuffer;

        //
        // LogStream::MultiRecordRead
        //
        //        KtlLogAsn _RecordAsn;
        //        KIoBuffer::SPtr _MetaDataBuffer;
        //        KIoBuffer::SPtr _IoBuffer;


        //
        // LogStream:Truncate
        //
        KtlLogAsn _TruncateAsn;
        KtlLogAsn _PreferredTruncateAsn;

        //
        // WriteMetadata
        //
//      KIoBuffer::SPtr _MetaDataBuffer;

        //
        // ReadMetadata
        //
//      KIoBuffer::SPtr _PreAllocMetaDataBuffer;
//      KIoBuffer::SPtr _MetaDataBuffer;

        //
        // Ioctl
        //
        ULONG _ControlCode;
//        KBuffer::SPtr _InBuffer;
//        ULONG _Result;
//        KBuffer::SPtr _OutBuffer;
        
        //
        // StreamNotification
        //
        KtlLogStream::AsyncStreamNotificationContext::ThresholdTypeEnum _ThresholdType;
        ULONGLONG _ThresholdValue;      
};
#endif
