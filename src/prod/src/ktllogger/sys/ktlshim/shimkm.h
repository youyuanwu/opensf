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
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [out] */ KAsyncEvent::WaitContext::SPtr& WaitContext
            )
        {
            ktl::StatusCode status;
            
            status = _EmptyAsyncEvent.CreateWaitContext(AllocationTag, Allocator, WaitContext);
            
            return(status);
        }
        
        ktl::StatusCode Add(
            /* [in] */ T* Entry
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
            /* [in] */ T* Entry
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
          /* [in] */ T* Entry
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
            /* [in] */ T* Entry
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
            /* [in] */ T* Entry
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
          /* [in] */ T* Entry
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
        SetMarshaller(/* [in] */ RequestMarshallerKernel& Marshaller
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

                void SetObjectMethod(/* [in] */ RequestMarshaller::OBJECT_METHOD ObjectMethod) { _ObjectMethod = ObjectMethod; };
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
            /* [in] */ KtlLogContainerKernel& LogContainer,
            /* [in] */ KGuid DiskId,
            /* [in] */ std::uint32_t CoreLoggerMetadataOverhead
                           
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
        QueryLogStreamId(/* [out] */ KtlLogStreamId& LogStreamId) override;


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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        ktl::StatusCode
        CreateAsyncQueryRecordRangeContext(/* [out] */ AsyncQueryRecordRangeContext::SPtr& Context) override ;
        
        class AsyncReservationContextKernel : public AsyncReservationContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReservationContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReservationContextKernel;
        
        ktl::StatusCode
        CreateAsyncReservationContext(/* [out] */ AsyncReservationContext::SPtr& Context) override ;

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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncWriteContextKernel;

        ktl::StatusCode
        CreateAsyncWriteContext(/* [out] */ AsyncWriteContext::SPtr& Context) override ;
        
        class AsyncReadContextKernel : public AsyncReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReadContextKernel;

        ktl::StatusCode
        CreateAsyncReadContext(/* [out] */ AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextKernel : public AsyncMultiRecordReadContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncMultiRecordReadContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartRead(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in][out] */ KIoBuffer& MetaDataBuffer,
                    /* [in][out] */ KIoBuffer& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<ktl::StatusCode>
                ReadAsync(
                    /* [in] */ KtlLogAsn RecordAsn,
                    /* [in][out] */ KIoBuffer& MetaDataBuffer,
                    /* [in][out] */ KIoBuffer& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncMultiRecordReadContextKernel;

        ktl::StatusCode
        CreateAsyncMultiRecordReadContext(/* [out] */ KtlLogStream::AsyncMultiRecordReadContext::SPtr& Context);
        
        class AsyncQueryRecordContextKernel : public AsyncQueryRecordContext
        {
            K_FORCE_SHARED(AsyncQueryRecordContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
        CreateAsyncQueryRecordContext(/* [out] */ AsyncQueryRecordContext::SPtr& Context) override ;
                

        class AsyncQueryRecordsContextKernel : public AsyncQueryRecordsContext
        {
            K_FORCE_SHARED(AsyncQueryRecordsContextKernel);

            friend RequestMarshallerKernel;
            friend KtlLogStreamKernel;
            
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
        CreateAsyncQueryRecordsContext(/* [out] */ AsyncQueryRecordsContext::SPtr& Context) override ;

        
        class AsyncTruncateContextKernel : public AsyncTruncateContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncTruncateContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncTruncateContextKernel;
        
        ktl::StatusCode
        CreateAsyncTruncateContext(/* [out] */ AsyncTruncateContext::SPtr& Context);

        
        class AsyncWriteMetadataContextKernel : public AsyncWriteMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncWriteMetadataContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncWriteMetadataContextKernel;
        
        ktl::StatusCode
        CreateAsyncWriteMetadataContext(/* [out] */ AsyncWriteMetadataContext::SPtr& Context) override;

        class AsyncReadMetadataContextKernel : public AsyncReadMetadataContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncReadMetadataContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogStreamKernel::AsyncReadMetadataContextKernel;
        
        ktl::StatusCode
        CreateAsyncReadMetadataContext(/* [out] */ AsyncReadMetadataContext::SPtr& Context) override ;

        class AsyncIoctlContextKernel : public AsyncIoctlContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncIoctlContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
                
        };

        friend KtlLogStreamKernel::AsyncIoctlContextKernel;
        
        ktl::StatusCode
        CreateAsyncIoctlContext(/* [out] */ AsyncIoctlContext::SPtr& Context) override ;
   
        class AsyncCloseContextKernel : public KAsyncContextBase
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncCloseContextKernel);

            friend KtlLogStreamKernel;
            friend RequestMarshallerKernel;
            
            public:
                void BindToParent(
                    /* [in] */ KtlLogStreamKernel& LogStream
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
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

#ifdef UPASSTHROUGH
                void StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
                );              
#endif
                
#if defined(K_UseResumable)   
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
                    );
#endif
                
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
        CreateAsyncCloseContext(/* [out] */ AsyncCloseContextKernel::SPtr& Context);
        
        ktl::StatusCode StartClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        );
        
#if defined(K_UseResumable)
        // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
        // TODO: when kernel supports coroutines, actually implement this
        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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
        CreateAsyncStreamNotificationContext(/* [out] */ AsyncStreamNotificationContext::SPtr& Context);

        
    private:
#ifdef UPASSTHROUGH
        ktl::StatusCode
        AdjustReservationSpace(/* [in] */ std::int64_t ReservationDelta)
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
#endif
        
        ktl::StatusCode GenerateMetadataFileName(
            /* [out] */ KWString& FileName
            );

        //
        // General routine for including an async as one running under
        // this stream. This should be called within the context's
        // Start(). It checks if the stream is still open and also
        // checks if the request had been previously cancelled.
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

        bool RemoveActiveContextNoSpinLock(
            /* [in] */ ActiveContext& Context
        );

        //
        // This sets the cancel flag associated with the active
        // context. If the context has not been added to the list then
        // AddActiveContext will see the flag and cancel the context.
        //
        void SetCancelFlag(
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
            /* [in] */ ktl::StatusCode CompletionStatus = STATUS_SUCCESS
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
            /* [in] */ KtlLogContainerId LogContainerId,
            /* [in] */ KGuid DiskId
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
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in] */ KtlLogStreamId LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            AssignAliasAsync(
                /* [in] */ KString::CSPtr& Alias,
                /* [in] */ KtlLogStreamId LogStreamId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };
        
        friend KtlLogContainerKernel::AsyncAssignAliasContextKernel;

        ktl::StatusCode
        CreateAsyncAssignAliasContext(/* [out] */ AsyncAssignAliasContext::SPtr& Context) override ;

        class AsyncRemoveAliasContextKernel : public AsyncRemoveAliasContext
        {
            K_FORCE_SHARED(AsyncRemoveAliasContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartRemoveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<ktl::StatusCode>
                RemoveAliasAsync(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncRemoveAliasContextKernel;
        
        ktl::StatusCode
        CreateAsyncRemoveAliasContext(/* [out] */ AsyncRemoveAliasContext::SPtr& Context) override ;
        
        class AsyncResolveAliasContextKernel : public AsyncResolveAliasContext
        {
            K_FORCE_SHARED(AsyncResolveAliasContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartResolveAlias(
                    /* [in] */ KString::CSPtr& Alias,
                    /* [out] */ KtlLogStreamId* LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                    
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            ResolveAliasAsync(
                /* [in] */ KString::CSPtr& Alias,
                /* [out] */ KtlLogStreamId* LogStreamId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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
        CreateAsyncResolveAliasContext(/* [out] */ AsyncResolveAliasContext::SPtr& Context) override ;
        
        
        class AsyncCreateLogStreamContextKernel : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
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
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncCreateLogStreamContextKernel;
        
        ktl::StatusCode
        CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) override;

        class AsyncDeleteLogStreamContextKernel : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartDeleteLogStream(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
                ktl::Awaitable<ktl::StatusCode>
                DeleteLogStreamAsync(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncDeleteLogStreamContextKernel;
        
        ktl::StatusCode
        CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) override;

        class AsyncOpenLogStreamContextKernel : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncOpenLogStreamContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
            public:
                void
                StartOpenLogStream(
                    /* [in] */ const KtlLogStreamId& LogStreamId,
                    /* [out] */ std::uint32_t* MaximumMetaDataSize,
                    /* [out] */ KtlLogStream::SPtr& LogStream,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

#if defined(K_UseResumable)
                // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
                // TODO: when kernel supports coroutines, actually implement this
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncOpenLogStreamContextKernel;
        
        ktl::StatusCode
        CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) override;


        class AsyncEnumerateStreamsContextKernel : public AsyncEnumerateStreamsContext
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncEnumerateStreamsContextKernel);

            friend KtlLogContainerKernel;
            friend RequestMarshallerKernel;
            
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
#ifdef UPASSTHROUGH
                bool _IsOnActiveList;
#endif
        };

        friend KtlLogContainerKernel::AsyncEnumerateStreamsContextKernel;
        
        ktl::StatusCode
        CreateAsyncEnumerateStreamsContext(/* [out] */ AsyncEnumerateStreamsContext::SPtr& Context) override;

        
        class AsyncCloseContextKernel : public KAsyncContextBase
        {
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncCloseContextKernel);

            friend KtlLogContainerKernel;
            
            public:
                void BindToParent(
                    /* [in] */ KtlLogContainerKernel& LogContainer
                    )
                {
                    KInvariant(_LogContainer == nullptr);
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

#ifdef UPASSTHROUGH
                void
                AsyncCloseContextKernel::StartClose(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
                    );
#endif              
#if defined(K_UseResumable)
                ktl::Awaitable<ktl::StatusCode>
                CloseAsync(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext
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
        CreateAsyncCloseContext(/* [out] */ AsyncCloseContextKernel::SPtr& Context);
        
        ktl::StatusCode StartClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        );

#if defined(K_UseResumable)
        ktl::Awaitable<ktl::StatusCode>
        CloseAsync(/* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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

        bool RemoveActiveContextNoSpinLock(
            /* [in] */ ActiveContext& Context
        );

        //
        // This sets the cancel flag associated with the active
        // context. If the context has not been added to the list then
        // AddActiveContext will see the flag and cancel the context.
        //
        void SetCancelFlag(
            /* [in] */ ActiveContext& Context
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
        KtlLogManagerKernel(/* [in] */ OverlayManager& GlobalOverlayManager);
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
            K_FORCE_SHARED(AsyncOpenLogContainerKernel);

            friend KtlLogManagerKernel;
            
        public:
            void
            StartOpenLogContainer(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogId,
                /* [out] */ KtlLogContainer::SPtr& LogContainer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;
                
#if defined(K_UseResumable)
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ const KGuid& DiskId,
                /* [in] */ const KtlLogContainerId& LogContainerId,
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
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            OpenLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [out] */ KtlLogContainer::SPtr& LogContainer) override;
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
            K_FORCE_SHARED(AsyncDeleteLogContainerKernel);

            friend KtlLogManagerKernel;
            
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
            // Only included here to satisfy the compiler when compiling UDRIVER project.  Should never be called today.
            // TODO: when kernel supports coroutines, actually implement this
            ktl::Awaitable<ktl::StatusCode>
            DeleteLogContainerAsync(
                /* [in] */ KString const & Path,
                /* [in] */ const KtlLogContainerId& LogContainerId,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext) override;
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
            K_FORCE_SHARED(AsyncEnumerateLogContainersKernel);

            friend KtlLogManagerKernel;
            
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
            K_FORCE_SHARED_WITH_INHERITANCE(AsyncConfigureContextKernel);

            friend KtlLogManagerKernel;
            friend RequestMarshallerKernel;
            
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
            /* [in] */ RequestMarshaller::OBJECT_TYPE ObjectType,
            /* [in] */ std::uint64_t ObjectId,
            /* [in] */ KSharedBase* ObjectPtr,
            /* [in] */ KSharedBase::SPtr& CloseContext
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
            /* [in] */ FileObjectTable& FOT,
            /* [in] */ bool IsReadOnly,
#ifdef UDRIVER
            /* [in] */ KIoBufferElement& IoBufferElementUser,
#endif
            /* [in] */ void* Src,
            /* [in] */ std::uint32_t Size,
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag = KTL_TAG_IO_BUFFER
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
            /* [out] */ RequestMarshallerKernel::SPtr& Result,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

    public:     
        ktl::StatusCode ReadKIoBuffer(
            /* [out] */ KIoBuffer::SPtr& IoBuffer,
            /* [in] */ bool IsReadOnly
        );

        ktl::StatusCode ReadKIoBufferElement(
            /* [out] */ KIoBufferElement::SPtr& IoBufferElement,
            /* [in] */ bool IsReadOnly
            );
        
        ktl::StatusCode WriteObject(
            /* [in] */ OBJECT_TYPE ObjectType,
            /* [in] */ std::uint64_t ObjectId
        );

        ktl::StatusCode WriteKIoBuffer(
            /* [in] */ KIoBuffer& IoBuffer
        );
        
        ktl::StatusCode WriteKIoBufferPreAlloc(
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KIoBuffer& UserIoBuffer
        );

        ktl::StatusCode InitializeRequestFromUser(
            /* [in] */ FileObjectTable::SPtr& FOT,
            /* [out] */ KtlLogObjectHolder& Object
            );

        ktl::StatusCode VerifyOutBufferSize(
            /* [in] */ std::uint32_t OutBufferSizeNeeded
        );

        void SetOutBufferSizeNeeded(
            /* [in] */ std::uint32_t OutBufferSizeNeeded
        )
        {
            _WriteIndex = OutBufferSizeNeeded;
        }
                                     
        
        void FormatCreateObjectResponseToUser(
            /* [in] */ OBJECT_TYPE ObjectType,
            /* [in] */ std::uint64_t ObjectId
            );            

        void FormatResponseToUser(
            );            
        
        void Reset(
        );

        ktl::StatusCode MarshallRequest(
            /* [in] */ void* WdfRequest,
            /* [in] */ FileObjectTable::SPtr& FOT,
            /* [in] */ DevIoControlKernel::SPtr& DevIoCtl,
            /* [out] */ bool* CompleteRequest,
            /* [out] */ std::uint32_t* OutBufferSize
            );

        ktl::StatusCode PerformRequest(
            /* [in] */ FileObjectTable::SPtr& FOT,
            /* [in] */ DevIoControlKernel::SPtr& DevIoCtl
            );

        void FormatOutputBuffer(
            /* [out] */ std::uint32_t& OutBufferSize,
            /* [in][out] */ ktl::StatusCode& Status
        );
        
        void PerformCancel(
            );
        
        static void Cleanup(
            /* [in] */ FileObjectTable& FOT
#ifdef UDRIVER
          , /* [in] */ KAllocator& Allocator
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
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncServiceBase& Async,
            /* [in] */ ktl::StatusCode Status
            );
        
        void CreateLogManagerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncServiceBase& Async,
            /* [in] */ ktl::StatusCode Status
            );

        ktl::StatusCode CreateLogManagerMethod(
            );

        ktl::StatusCode CreateLogManagerCancel(
            );

        void CreateLogContainerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode CreateLogContainerMethod(
        );

        ktl::StatusCode CreateLogContainerMarshall(
        );
        
        void OpenLogContainerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode OpenLogContainerMethod(
         );

        ktl::StatusCode OpenLogContainerMarshall(
         );

        void DeleteLogContainerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode DeleteLogContainerMethod(
            );

        ktl::StatusCode DeleteLogContainerMarshall(
            );
        
        void EnumerateLogContainersCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode EnumerateLogContainersMethod(
            );

        ktl::StatusCode EnumerateLogContainersMarshall(
            );

        void ConfigureLogManagerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode ConfigureLogManagerMethod(
            );

        ktl::StatusCode ConfigureLogManagerMarshall(
            );

        
        ktl::StatusCode
        LogManagerObjectMethodRequest(
            /* [in] */ OBJECT_METHOD ObjectMethod
            );

        void CreateLogStreamCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode CreateLogStreamMethod(
            );

        ktl::StatusCode CreateLogStreamMarshall(
            );

        void DeleteLogStreamCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode DeleteLogStreamMethod(
            );

        ktl::StatusCode DeleteLogStreamMarshall(
            );

        void OpenLogStreamCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode OpenLogStreamMethod(
            );

        ktl::StatusCode OpenLogStreamMarshall(
            );

        void CloseContainerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode CloseContainerMethod(
            );

        ktl::StatusCode CloseContainerMarshall(
            );

        void AssignAliasCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode AssignAliasMethod(
            );

        ktl::StatusCode AssignAliasMarshall(
            );

        void RemoveAliasCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
        
        ktl::StatusCode RemoveAliasMethod(
            );
        
        ktl::StatusCode RemoveAliasMarshall(
            );
        
        void ResolveAliasCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
                
        ktl::StatusCode ResolveAliasMethod(
            );
                
        ktl::StatusCode ResolveAliasMarshall(
            );
                
        void EnumerateStreamsCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
                
        ktl::StatusCode EnumerateStreamsMethod(
            );
                
        ktl::StatusCode EnumerateStreamsMarshall(
            );
                
        ktl::StatusCode
        LogContainerObjectMethodRequest(
            /* [in] */ OBJECT_METHOD ObjectMethod
            );


        void QueryRecordRangeCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode QueryRecordRangeMethod(
            );

        ktl::StatusCode QueryRecordRangeMarshall(
            );

        void QueryRecordCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode QueryRecordMethod(
            );

        ktl::StatusCode QueryRecordMarshall(
            );

        void QueryRecordsCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode QueryRecordsMethod(
            );

        ktl::StatusCode QueryRecordsMarshall(
            );

        void WriteCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode WriteMethod(
            );

        ktl::StatusCode WriteMarshall(
            );

        void ReadCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode ReadMethod(
            );

        ktl::StatusCode ReadMarshall(
            );

        void MultiRecordReadCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode MultiRecordReadMethod(
            );

        ktl::StatusCode MultiRecordReadMarshall(
            );

        void TruncateCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode TruncateMethod(
            );

        ktl::StatusCode TruncateMarshall(
            );

        void WriteMetadataCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode WriteMetadataMethod(
            );

        ktl::StatusCode WriteMetadataMarshall(
            );

        void ReservationCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode ReservationMethod(
            );

        ktl::StatusCode ReservationMarshall(
            );

        void ReadMetadataCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
        
        ktl::StatusCode ReadMetadataMethod(
            );
        
        ktl::StatusCode ReadMetadataMarshall(
            );
        
        void IoctlCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );
        
        ktl::StatusCode IoctlMethod(
            );
        
        ktl::StatusCode IoctlMarshall(
            );
        
        void CloseStreamCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode CloseStreamMethod(
            );

        ktl::StatusCode CloseStreamMarshall(
            );

        void StreamNotificationCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode StreamNotificationMethod(
            );

        ktl::StatusCode StreamNotificationMarshall(
            );

        ktl::StatusCode
        LogStreamObjectMethodRequest(
            /* [in] */ OBJECT_METHOD ObjectMethod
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
            /* [in] */ ktl::StatusCode Status
            );

        typedef KDelegate<ktl::StatusCode(
            )> ObjectMethodCallback;

        typedef KDelegate<ktl::StatusCode(
            )> ObjectCancelCallback;

    public:

        bool IsMyKey(
            /* [in] */ std::uint64_t& Key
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
