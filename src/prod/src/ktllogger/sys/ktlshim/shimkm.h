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
        ActiveListNoSpinlock(std::uint32_t LinkOffset) :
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

        ktl::StatusCode CreateWaitContext(
            KAllocator& Allocator,
            std::uint32_t AllocationTag,
            KAsyncEvent::WaitContext::SPtr& WaitContext
            )
        {
            ktl::StatusCode status;
            
            status = _EmptyAsyncEvent.CreateWaitContext(AllocationTag, Allocator, WaitContext);
            
            return(status);
        }
        
        ktl::StatusCode Add(
            T* Entry
        )
        {
            ktl::StatusCode status;
            
            if (! _SignalWhenEmpty)
            {            
                _List.AppendTail(Entry);
                status = STATUS_SUCCESS;
            } else {
                status = STATUS_FILE_CLOSED;
            }
            
            return(status);
        }

        bool Remove(
            T* Entry
        )
        {
            bool b = false;
            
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
        
        bool IsListEmpty(
        )
        {
            bool b = false;
            
            b = _List.IsEmpty();
            
            return(b);
        }
        
        bool IsOnList(
          T* Entry
        )
        {
            bool b = false;
            
            b = _List.IsOnList(Entry);
            
            return(b);
        }
        
        void WaitForEmpty(
        )
        {
            KInvariant(_SignalWhenEmpty == true);

            if (_List.IsEmpty())
            {
                return;
            }

            _EmptyEvent.WaitUntilSet();
        }

        void SignalWhenEmpty(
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
        bool _SignalWhenEmpty;
};

template <class T, class KeyType>
class ActiveList : public ActiveListNoSpinlock<T, KeyType>
{
    public:
        ActiveList(std::uint32_t LinkOffset) :
            ActiveListNoSpinlock<T, KeyType>(LinkOffset)
        {
        }

        ~ActiveList()
        {
        }

        ktl::StatusCode Add(
            T* Entry
        )
        {
            ktl::StatusCode status = STATUS_SUCCESS;
            
            K_LOCK_BLOCK(_Lock)
            {
                status = __super::Add(Entry);
            }

            return(status);
        }

        bool Remove(
            T* Entry
        )
        {
            bool b = false;
            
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
        
        bool IsListEmpty(
        )
        {
            bool b = false;
            
            K_LOCK_BLOCK(_Lock)
            {
                b = __super::IsListEmpty();
            }
            
            return(b);
        }
        
        bool IsOnList(
          T* Entry
        )
        {
            bool b = false;
            
            K_LOCK_BLOCK(_Lock)
            {
                b = __super::IsOnList(Entry);
            }
            
            return(b);
        }
        
        void WaitForEmpty(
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

        void SignalWhenEmpty(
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
    
        void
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
            
                std::uint64_t GetRequestId() { return(0); };
                
                RequestMarshaller::OBJECT_METHOD GetObjectMethod()
                {
                    return(_ObjectMethod);
                }

                void SetObjectMethod(RequestMarshaller::OBJECT_METHOD ObjectMethod) { _ObjectMethod = ObjectMethod; };
            private:
                RequestMarshaller::OBJECT_METHOD _ObjectMethod;
                
        };

        DummyMarshaller _DummyMarshaller;
        DummyMarshaller* GetMarshaller()
        {
            return(&_DummyMarshaller);
        }
#endif
        
        void SetParent(
            void* Parent
        )
        {
            _Parent = Parent;
        }

        void*& GetParent()
        {
            return(_Parent);
        }

        bool IsCancelled()
        {
            return(_IsCancelled);
        }
        
        void SetCancelFlag()
        {
            _IsCancelled = true;
        }
        
    public:
        static const std::uint32_t _LinkOffset;
        
    private:
        KListEntry _ListEntry;
        bool _IsCancelled;
        bool _IsStarted;
        RequestMarshallerKernel* _Marshaller;
        void* _Parent;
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
            std::uint32_t CoreLoggerMetadataOverhead
                           
        );

#if defined(UDRIVER) || defined(KDRIVER)
        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(RequestMarshaller::LogStream);
        }

        void SetObjectId(
            std::uint64_t ObjectId
            )
        {
            KInvariant(_ObjectId == 0);
            _ObjectId = ObjectId;
        }
        
        std::uint64_t GetObjectId()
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
        
        static const std::uint32_t OverlayLinkageOffset;

    public:
        bool IsFunctional() override ;

        void
        QueryLogStreamId(KtlLogStreamId& LogStreamId) override;


        std::uint32_t
        QueryReservedMetadataSize() override ;

        class AsyncQueryRecordRangeContextKernel : public AsyncQueryRecordRangeContext
        {
            K_FORCE_SHARED(AsyncQueryRecordRangeContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        ktl::StatusCode
        CreateAsyncQueryRecordRangeContext(AsyncQueryRecordRangeContext::SPtr& Context) override ;
        
        class AsyncReservationContextKernel : public AsyncReservationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReservationContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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

                void
                StartUpdateReservation(
                    std::int64_t ReservationDelta,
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
                OnCompleted(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void ReservationSizeChanged(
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
                std::int64_t _ReservationDelta;
                
                //
                // Members needed for functionality
                //
                OverlayStream::AsyncReservationContext::SPtr _BaseAsyncReservation;
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReservationContextKernel;
        
        ktl::StatusCode
        CreateAsyncReservationContext(AsyncReservationContext::SPtr& Context) override ;

        std::uint64_t
        QueryReservationSpace();
        
        class AsyncWriteContextKernel : public AsyncWriteContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
    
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncWriteContextKernel;

        ktl::StatusCode
        CreateAsyncWriteContext(AsyncWriteContext::SPtr& Context) override ;
        
        class AsyncReadContextKernel : public AsyncReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReadContextKernel;

        ktl::StatusCode
        CreateAsyncReadContext(AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextKernel : public AsyncMultiRecordReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncMultiRecordReadContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartRead(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<ktl::StatusCode>
                ReadAsync(
                    KtlLogAsn RecordAsn,
                    KIoBuffer& MetaDataBuffer,
                    KIoBuffer& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncMultiRecordReadContextKernel;

        ktl::StatusCode
        CreateAsyncMultiRecordReadContext(KtlLogStream::AsyncMultiRecordReadContext::SPtr& Context);
        
        class AsyncQueryRecordContextKernel : public AsyncQueryRecordContext
        {
            K_FORCE_SHARED(AsyncQueryRecordContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        ktl::StatusCode
        CreateAsyncQueryRecordContext(AsyncQueryRecordContext::SPtr& Context) override ;
                

        class AsyncQueryRecordsContextKernel : public AsyncQueryRecordsContext
        {
            K_FORCE_SHARED(AsyncQueryRecordsContextKernel);

            friend RequestMarshallerKernel;
            friend KtlLogStreamKernel;
            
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
#ifdef USE_RVDLOGGER_OBJECTS
                KArray<RvdLogStream::RecordMetadata>* _ResultsArray;
#else
                KArray<RecordMetadata>* _ResultsArray;     
#endif

                //
                // Members needed for functionality
                //
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        ktl::StatusCode
        CreateAsyncQueryRecordsContext(AsyncQueryRecordsContext::SPtr& Context) override ;

        
        class AsyncTruncateContextKernel : public AsyncTruncateContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncTruncateContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                Truncate(
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint) override ;

                void
                StartTruncate(
                    KtlLogAsn TruncationPoint,
                    KtlLogAsn PreferredTruncationPoint,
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncTruncateContextKernel;
        
        ktl::StatusCode
        CreateAsyncTruncateContext(AsyncTruncateContext::SPtr& Context);

        
        class AsyncWriteMetadataContextKernel : public AsyncWriteMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteMetadataContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartWriteMetadata(
                    const KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncWriteMetadataContextKernel;
        
        ktl::StatusCode
        CreateAsyncWriteMetadataContext(AsyncWriteMetadataContext::SPtr& Context) override;

        class AsyncReadMetadataContextKernel : public AsyncReadMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadMetadataContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartReadMetadata(
                    KIoBuffer::SPtr& MetadataBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReadMetadataContextKernel;
        
        ktl::StatusCode
        CreateAsyncReadMetadataContext(AsyncReadMetadataContext::SPtr& Context) override ;

        class AsyncIoctlContextKernel : public AsyncIoctlContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncIoctlContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
                std::uint32_t _ControlCode;
                KBuffer::SPtr _InBuffer;
                std::uint32_t* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality
                //
                OverlayStream::AsyncIoctlContextOverlay::SPtr _AsyncIoctlContext;
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
                
        };

        friend KtlLogStreamKernel::AsyncIoctlContextKernel;
        
        ktl::StatusCode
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
                
                void
                StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

#ifdef UPASSTHROUGH
                void StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                );              
#endif
                
#if defined(K_UseResumable)   
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
                    );
#endif
                
            private:
                enum { Initial, StartOperationDrain, CloseOverlayStream, Completed, CompletedWithError } _State;
                
                void FSMContinue(
                    ktl::StatusCode Status
                    );
                
                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
#ifdef UPASSTHROUGH
                CloseCompletionCallback _CloseCallbackPtr;
                KAsyncContextBase* _ParentAsyncContext;             
#endif
                //
                // Members needed for functionality
                //
        };

        friend KtlLogStreamKernel::AsyncCloseContextKernel;
        
        ktl::StatusCode
        CreateAsyncCloseContext(AsyncCloseContextKernel::SPtr& Context);
        
        ktl::StatusCode StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        );
        
#if defined(K_UseResumable)
        // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
        // TODO: when kernel supports coroutines, actually implement this
        ktl::Awaitable<ktl::StatusCode>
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
                ThresholdTypeEnum _ThresholdType;
                std::uint64_t _ThresholdValue;

                //
                // Members needed for functionality
                //
        };

        friend KtlLogStreamKernel::AsyncStreamNotificationContextKernel;
        
        ktl::StatusCode
        CreateAsyncStreamNotificationContext(AsyncStreamNotificationContext::SPtr& Context);

        
    private:
#ifdef UPASSTHROUGH
        ktl::StatusCode
        AdjustReservationSpace(std::int64_t ReservationDelta)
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
#endif
        
        ktl::StatusCode GenerateMetadataFileName(
            KWString& FileName
            );

        //
        // General routine for including an async as one running under
        // this stream. This should be called within the context's
        // Start(). It checks if the stream is still open and also
        // checks if the request had been previously cancelled.
        //
        ktl::StatusCode AddActiveContext(
            ActiveContext& Context
        );

        //
        // This is called when the request is ready to be completed. If
        // the routine returns TRUE then the thread calling has the
        // exclusive right to complete it. If FALSE then the thread may
        // not complete it as it has been completed by another thread
        //
        bool RemoveActiveContext(
            ActiveContext& Context
        );

        bool RemoveActiveContextNoSpinLock(
            ActiveContext& Context
        );

        //
        // This sets the cancel flag associated with the active
        // context. If the context has not been added to the list then
        // AddActiveContext will see the flag and cancel the context.
        //
        void SetCancelFlag(
            ActiveContext& Context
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
            std::uint32_t Percentage,
            ktl::StatusCode CompletionStatus = STATUS_SUCCESS
        );
                    
    private:
        KtlLogStreamId _LogStreamId;        // Cached value of the log stream id
        KGuid _DiskId;                      // Disk Id on which the stream lies
        OverlayStream::SPtr _BaseLogStream;
#if defined(UDRIVER) || defined(KDRIVER)
        std::uint64_t _ObjectId;
#endif
        
#ifdef UPASSTHROUGH
        std::mutex _Lock;
        std::int64_t _ReservationSpaceHeld;
#endif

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
        
        void SetObjectId(
            std::uint64_t ObjectId
            )
        {
            KInvariant(_ObjectId == 0);
            _ObjectId = ObjectId;
        }
        
        std::uint64_t GetObjectId()
        {
            KInvariant(_ObjectId != 0);
            return(_ObjectId);
        }
#endif
        
        static const std::uint32_t OverlayLinkageOffset;
        
    public:     
        bool IsFunctional() override;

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

                void
                StartAssignAlias(
                    KString::CSPtr& Alias,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            AssignAliasAsync(
                KString::CSPtr& Alias,
                KtlLogStreamId LogStreamId,
                KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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
                bool _IsOnActiveList;
#endif
        };
        
        friend KtlLogContainerKernel::AsyncAssignAliasContextKernel;

        ktl::StatusCode
        CreateAsyncAssignAliasContext(AsyncAssignAliasContext::SPtr& Context) override ;

        class AsyncRemoveAliasContextKernel : public AsyncRemoveAliasContext
        {
            K_FORCE_SHARED(AsyncRemoveAliasContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartRemoveAlias(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<ktl::StatusCode>
                RemoveAliasAsync(
                    KString::CSPtr& Alias,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncRemoveAliasContextKernel;
        
        ktl::StatusCode
        CreateAsyncRemoveAliasContext(AsyncRemoveAliasContext::SPtr& Context) override ;
        
        class AsyncResolveAliasContextKernel : public AsyncResolveAliasContext
        {
            K_FORCE_SHARED(AsyncResolveAliasContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartResolveAlias(
                    KString::CSPtr& Alias,
                    KtlLogStreamId* LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            ResolveAliasAsync(
                KString::CSPtr& Alias,
                KtlLogStreamId* LogStreamId,
                KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };
        
        friend KtlLogContainerKernel::AsyncAssignAliasContextKernel;
        
        ktl::StatusCode
        CreateAsyncResolveAliasContext(AsyncResolveAliasContext::SPtr& Context) override ;
        
        
        class AsyncCreateLogStreamContextKernel : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
                    ktl::StatusCode Status
                    );
                
                void LogStreamCreateCompletion(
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncCreateLogStreamContextKernel;
        
        ktl::StatusCode
        CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context) override;

        class AsyncDeleteLogStreamContextKernel : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartDeleteLogStream(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<ktl::StatusCode>
                DeleteLogStreamAsync(
                    const KtlLogStreamId& LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext) override;
#endif
                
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
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel;
        
        ktl::StatusCode
        CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context) override;

        class AsyncOpenLogStreamContextKernel : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncOpenLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartOpenLogStream(
                    const KtlLogStreamId& LogStreamId,
                    std::uint32_t* MaximumMetaDataSize,
                    KtlLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
                std::uint32_t* _MaximumMetaDataLength;
                KtlLogStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality
                //
                KtlLogStreamKernel::SPtr _LogStream;
                OverlayLog::AsyncOpenLogStreamContextOverlay::SPtr _BaseAsyncOpenLogStream;
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncOpenLogStreamContextKernel;
        
        ktl::StatusCode
        CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context) override;


        class AsyncEnumerateStreamsContextKernel : public AsyncEnumerateStreamsContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncEnumerateStreamsContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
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
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel;
        
        ktl::StatusCode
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
                
                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                                
                void
                StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

#ifdef UPASSTHROUGH
                void
                AsyncCloseContextKernel::StartClose(
                    KAsyncContextBase* const ParentAsyncContext,
                    CloseCompletionCallback CloseCallbackPtr
                    );
#endif              
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    KAsyncContextBase* const ParentAsyncContext
                    );
#endif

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
                    ktl::StatusCode Status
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
        
        ktl::StatusCode
        CreateAsyncCloseContext(AsyncCloseContextKernel::SPtr& Context);
        
        ktl::StatusCode StartClose(
            KAsyncContextBase* const ParentAsyncContext,
            CloseCompletionCallback CloseCallbackPtr
        );

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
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
        ktl::StatusCode AddActiveContext(
            ActiveContext& Context
        );

        //
        // This is called when the request is ready to be completed. If
        // the routine returns TRUE then the thread calling has the
        // exclusive right to complete it. If FALSE then the thread may
        // not complete it as it has been completed by another thread
        //
        bool RemoveActiveContext(
            ActiveContext& Context
        );

        bool RemoveActiveContextNoSpinLock(
            ActiveContext& Context
        );

        //
        // This sets the cancel flag associated with the active
        // context. If the context has not been added to the list then
        // AddActiveContext will see the flag and cancel the context.
        //
        void SetCancelFlag(
            ActiveContext& Context
        );                         
                
    private:
        KtlLogContainerId _LogContainerId;
        KGuid _DiskId;         // Disk Id on which the container lies
        OverlayLog::SPtr _BaseLogContainer;
#if defined(UDRIVER) || defined(KDRIVER)
        std::uint64_t _ObjectId;
#endif

        KListEntry _OverlayContainerEntry;
        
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
        
        void SetObjectId(
            std::uint64_t ObjectId
            )
        {
            KInvariant(_ObjectId == 0);
            _ObjectId = ObjectId;
        }
        
        std::uint64_t GetObjectId()
        {
            KInvariant(_ObjectId != 0);
            return(_ObjectId);
        }

#endif
        //
        // Service stubs
        //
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

#if defined(UPASSTHROUGH)
        ktl::Task OpenTask();
        ktl::Task CloseTask();
#endif
        
        class AsyncCreateLogContainerKernel : public AsyncCreateLogContainer
        {
            K_FORCE_SHARED(AsyncCreateLogContainerKernel);

            friend KtlLogManagerKernel;
            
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
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartCreateLogContainer(
                    KString const & Path,
                    KtlLogContainerId const& LogContainerId,
                    std::int64_t LogSize,
                    std::uint32_t MaximumNumberStreams,
                    std::uint32_t MaximumRecordSize,
                    KtlLogContainer::SPtr& LogContainer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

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
        CreateAsyncCreateLogContainerContext(AsyncCreateLogContainer::SPtr& Context) override ;

        
        class AsyncOpenLogContainerKernel : public AsyncOpenLogContainer
        {
            K_FORCE_SHARED(AsyncOpenLogContainerKernel);

            friend KtlLogManagerKernel;
            
        public:
            void
            StartOpenLogContainer(
                const KGuid& DiskId,
                const KtlLogContainerId& LogId,
                KtlLogContainer::SPtr& LogContainer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                const KGuid& DiskId,
                const KtlLogContainerId& LogContainerId,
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
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext,
                KtlLogContainer::SPtr& LogContainer) override;
#endif
            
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
                    ktl::StatusCode status
                    );
                        
                void OpenLogContainerCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                enum { Initial, LookupLogId, OpenBaseLogContainer } _State;
                void OpenLogContainerFSM(
                    ktl::StatusCode Status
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
        CreateAsyncOpenLogContainerContext(AsyncOpenLogContainer::SPtr& Context) override ;


        class AsyncDeleteLogContainerKernel : public AsyncDeleteLogContainer
        {
            K_FORCE_SHARED(AsyncDeleteLogContainerKernel);

            friend KtlLogManagerKernel;
            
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
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            DeleteLogContainerAsync(
                KString const & Path,
                const KtlLogContainerId& LogContainerId,
                KAsyncContextBase* const ParentAsyncContext) override;
#endif   
            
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
                    ktl::StatusCode status
                    );
                        
                void DeleteLogContainerCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                enum { Initial, LookupLogId, DeleteBaseLogContainer } _State;
                void DeleteLogContainerFSM(
                    ktl::StatusCode Status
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
        CreateAsyncDeleteLogContainerContext(AsyncDeleteLogContainer::SPtr& Context) override;

        class AsyncEnumerateLogContainersKernel : public AsyncEnumerateLogContainers
        {
            K_FORCE_SHARED(AsyncEnumerateLogContainersKernel);

            friend KtlLogManagerKernel;
            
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
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;
                
            private:
                void LogContainersEnumerated(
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

        ktl::StatusCode
        CreateAsyncEnumerateLogContainersContext(AsyncEnumerateLogContainers::SPtr& Context) override;

        
        class AsyncConfigureContextKernel : public AsyncConfigureContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncConfigureContextKernel);

            friend KtlLogManagerKernel;
            friend RequestMarshallerKernel;
            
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
                    ) override ;

                void
                OnReuse(
                    ) override ;

                void
                OnCancel(
                    ) override ;

            private:
                void ConfigureCompleted(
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
        CreateAsyncConfigureContext(AsyncConfigureContext::SPtr& Context) override ;
        

        
    protected:
        using KAsyncContextBase::Cancel;

        void OnServiceOpen() override ;   // StartOpen() was called and accepted; default: calls CompleteOpen(STATUS_SUCCESS)
        void OnServiceClose() override ;  // StartClose() was called and accepted; default: calls CompleteClose(STATUS_SUCCESS)
        void OnServiceReuse() override ;  // Reuse() was called; default: nothing

    public:
        static constexpr std::wstring_view _LogContainerType = L"Winfab Logical Log";
        
    private:
        ktl::StatusCode _FinalStatus;
#if defined(UDRIVER) || defined(KDRIVER)
        std::uint64_t _ObjectId;
#endif
        
        OverlayManager::SPtr _OverlayManager;

#if defined(UDRIVER) || defined(KDRIVER)
    // TODO: FOR DEBUGGING PURPOSES, REMOVE WHEN FIXED
    public:     
        FileObjectTable* _FileObjectTable;
        bool _CleanupCalled;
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

        void* GetObjectPointer()
        {
            return(_ObjectPtr.RawPtr());
        }

        RequestMarshaller::OBJECT_TYPE GetObjectType()
        {
            return(_ObjectType);
        }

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

        void ResetCloseContext(
        )
        {
            _CloseContext = nullptr;
        }
        
        void ClearObject(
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
        
        void SetObject(
            RequestMarshaller::OBJECT_TYPE ObjectType,
            std::uint64_t ObjectId,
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
        std::uint64_t _ObjectId;
        KSharedBase::SPtr _ObjectPtr;
        KSharedBase::SPtr _CloseContext;
};

class FileObjectTable;

class KIoBufferElementKernel : public KIoBufferElement
{
    K_FORCE_SHARED(KIoBufferElementKernel);

    friend FileObjectTable;
    
    public:
        static ktl::StatusCode Create(
            FileObjectTable& FOT,
            bool IsReadOnly,
#ifdef UDRIVER
            KIoBufferElement& IoBufferElementUser,
#endif
            void* Src,
            std::uint32_t Size,
            KIoBufferElement::SPtr& IoBufferElement,
            KAllocator& Allocator,
            std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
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

        static ktl::StatusCode Create(
            RequestMarshallerKernel::SPtr& Result,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );

    public:     
        ktl::StatusCode ReadKIoBuffer(
            KIoBuffer::SPtr& IoBuffer,
            bool IsReadOnly
        );

        ktl::StatusCode ReadKIoBufferElement(
            KIoBufferElement::SPtr& IoBufferElement,
            bool IsReadOnly
            );
        
        ktl::StatusCode WriteObject(
            OBJECT_TYPE ObjectType,
            std::uint64_t ObjectId
        );

        ktl::StatusCode WriteKIoBuffer(
            KIoBuffer& IoBuffer
        );
        
        ktl::StatusCode WriteKIoBufferPreAlloc(
            KIoBuffer& IoBuffer,
            KIoBuffer& UserIoBuffer
        );

        ktl::StatusCode InitializeRequestFromUser(
            FileObjectTable::SPtr& FOT,
            KtlLogObjectHolder& Object
            );

        ktl::StatusCode VerifyOutBufferSize(
            std::uint32_t OutBufferSizeNeeded
        );

        void SetOutBufferSizeNeeded(
            std::uint32_t OutBufferSizeNeeded
        )
        {
            _WriteIndex = OutBufferSizeNeeded;
        }
                                     
        
        void FormatCreateObjectResponseToUser(
            OBJECT_TYPE ObjectType,
            std::uint64_t ObjectId
            );            

        void FormatResponseToUser(
            );            
        
        void Reset(
        );

        ktl::StatusCode MarshallRequest(
            void* WdfRequest,
            FileObjectTable::SPtr& FOT,
            DevIoControlKernel::SPtr& DevIoCtl,
            bool* CompleteRequest,
            std::uint32_t* OutBufferSize
            );

        ktl::StatusCode PerformRequest(
            FileObjectTable::SPtr& FOT,
            DevIoControlKernel::SPtr& DevIoCtl
            );

        void FormatOutputBuffer(
            std::uint32_t& OutBufferSize,
            ktl::StatusCode& Status
        );
        
        void PerformCancel(
            );
        
        static void Cleanup(
            FileObjectTable& FOT
#ifdef UDRIVER
          , KAllocator& Allocator
#endif
            );

        RequestMarshaller::OBJECT_METHOD GetObjectMethod()
        {
            return(_ObjectMethod);
        }

        std::uint64_t GetRequestId()
        {
            return(_RequestId);
        }
        
    private:

        void
        CloseLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncServiceBase& Async,
            ktl::StatusCode Status
            );
        
        void CreateLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncServiceBase& Async,
            ktl::StatusCode Status
            );

        ktl::StatusCode CreateLogManagerMethod(
            );

        ktl::StatusCode CreateLogManagerCancel(
            );

        void CreateLogContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode CreateLogContainerMethod(
        );

        ktl::StatusCode CreateLogContainerMarshall(
        );
        
        void OpenLogContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode OpenLogContainerMethod(
         );

        ktl::StatusCode OpenLogContainerMarshall(
         );

        void DeleteLogContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode DeleteLogContainerMethod(
            );

        ktl::StatusCode DeleteLogContainerMarshall(
            );
        
        void EnumerateLogContainersCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode EnumerateLogContainersMethod(
            );

        ktl::StatusCode EnumerateLogContainersMarshall(
            );

        void ConfigureLogManagerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode ConfigureLogManagerMethod(
            );

        ktl::StatusCode ConfigureLogManagerMarshall(
            );

        
        ktl::StatusCode
        LogManagerObjectMethodRequest(
            OBJECT_METHOD ObjectMethod
            );

        void CreateLogStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode CreateLogStreamMethod(
            );

        ktl::StatusCode CreateLogStreamMarshall(
            );

        void DeleteLogStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode DeleteLogStreamMethod(
            );

        ktl::StatusCode DeleteLogStreamMarshall(
            );

        void OpenLogStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode OpenLogStreamMethod(
            );

        ktl::StatusCode OpenLogStreamMarshall(
            );

        void CloseContainerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode CloseContainerMethod(
            );

        ktl::StatusCode CloseContainerMarshall(
            );

        void AssignAliasCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode AssignAliasMethod(
            );

        ktl::StatusCode AssignAliasMarshall(
            );

        void RemoveAliasCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        ktl::StatusCode RemoveAliasMethod(
            );
        
        ktl::StatusCode RemoveAliasMarshall(
            );
        
        void ResolveAliasCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
                
        ktl::StatusCode ResolveAliasMethod(
            );
                
        ktl::StatusCode ResolveAliasMarshall(
            );
                
        void EnumerateStreamsCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
                
        ktl::StatusCode EnumerateStreamsMethod(
            );
                
        ktl::StatusCode EnumerateStreamsMarshall(
            );
                
        ktl::StatusCode
        LogContainerObjectMethodRequest(
            OBJECT_METHOD ObjectMethod
            );


        void QueryRecordRangeCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode QueryRecordRangeMethod(
            );

        ktl::StatusCode QueryRecordRangeMarshall(
            );

        void QueryRecordCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode QueryRecordMethod(
            );

        ktl::StatusCode QueryRecordMarshall(
            );

        void QueryRecordsCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode QueryRecordsMethod(
            );

        ktl::StatusCode QueryRecordsMarshall(
            );

        void WriteCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode WriteMethod(
            );

        ktl::StatusCode WriteMarshall(
            );

        void ReadCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode ReadMethod(
            );

        ktl::StatusCode ReadMarshall(
            );

        void MultiRecordReadCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode MultiRecordReadMethod(
            );

        ktl::StatusCode MultiRecordReadMarshall(
            );

        void TruncateCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode TruncateMethod(
            );

        ktl::StatusCode TruncateMarshall(
            );

        void WriteMetadataCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode WriteMetadataMethod(
            );

        ktl::StatusCode WriteMetadataMarshall(
            );

        void ReservationCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode ReservationMethod(
            );

        ktl::StatusCode ReservationMarshall(
            );

        void ReadMetadataCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        ktl::StatusCode ReadMetadataMethod(
            );
        
        ktl::StatusCode ReadMetadataMarshall(
            );
        
        void IoctlCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );
        
        ktl::StatusCode IoctlMethod(
            );
        
        ktl::StatusCode IoctlMarshall(
            );
        
        void CloseStreamCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode CloseStreamMethod(
            );

        ktl::StatusCode CloseStreamMarshall(
            );

        void StreamNotificationCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode StreamNotificationMethod(
            );

        ktl::StatusCode StreamNotificationMarshall(
            );

        ktl::StatusCode
        LogStreamObjectMethodRequest(
            OBJECT_METHOD ObjectMethod
            );
                
        ktl::StatusCode CreateObjectRequest(
            );
        
        ktl::StatusCode DeleteObjectMethod(
            );
        
        ktl::StatusCode DeleteObjectRequest(
            );
        
        ktl::StatusCode ObjectMethodRequest(
            );

        ktl::StatusCode
        SingleContextCancel(
            );      
        
        void CompleteRequest(
            ktl::StatusCode Status
            );

        typedef KDelegate<ktl::StatusCode(
            )> ObjectMethodCallback;

        typedef KDelegate<ktl::StatusCode(
            )> ObjectCancelCallback;

    public:

        bool IsMyKey(
            std::uint64_t& Key
            )
        {
            return(_RequestId == Key);
        }
        
    private:
        //
        // General members
        //
        void* _WdfRequest;
        KListEntry _ListEntry;
        std::uint64_t _RequestId;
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
        std::int64_t _LogSize;
        std::uint32_t _MaximumRecordSize;
        std::uint32_t _MaximumNumberStreams;
        std::uint32_t _Flags;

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
        std::uint32_t _Code;
        KBuffer::SPtr _InBuffer;
        std::uint32_t _Result;
        KBuffer::SPtr _OutBuffer;
        
        //
        // CreateLogStream
        //
        KtlLogStreamId _LogStreamId;
        KtlLogStreamType _LogStreamType;
        KString::CSPtr _Alias;
        KString::CSPtr _Path;
        std::uint32_t _MaximumMetaDataLength;
        std::int64_t _MaximumStreamSize;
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
        
        std::uint64_t _Version;
#ifdef USE_RVDLOGGER_OBJECTS
        RvdLogStream::RecordDisposition _Disposition;
#else
        KtlLogStream::RecordDisposition _Disposition;
#endif
        std::uint32_t _IoBufferSize;
        std::uint64_t _DebugInfo;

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
        std::uint32_t _MetaDataLength;
        std::uint64_t _ReservationSpace;
        KIoBuffer::SPtr _MetaDataBuffer;
        KIoBuffer::SPtr _IoBuffer;
        KIoBuffer::SPtr _PreAllocMetaDataBuffer;
        KIoBuffer::SPtr _PreAllocIoBuffer;
        std::uint64_t _CurrentLogSize;
        std::uint64_t _CurrentLogSpaceRemaining;

        //
        // LogStream::Reservation
        //
        std::int64_t _ReservationDelta;
        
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
        std::uint32_t _ControlCode;
//        KBuffer::SPtr _InBuffer;
//        ULONG _Result;
//        KBuffer::SPtr _OutBuffer;
        
        //
        // StreamNotification
        //
        KtlLogStream::AsyncStreamNotificationContext::ThresholdTypeEnum _ThresholdType;
        std::uint64_t _ThresholdValue;
};
#endif
