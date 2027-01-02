// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

export module opensf.ktl.logger.shim:overlay;
import std;
export import :tables;
export import opensf.ktl.logger.service;
export import opensf.ktl.logger.metadata;
export import opensf.ktl.logical_log;
export import opensf.ktl.instrumentation;
export import opensf.ktl.quota;
export import opensf.ktl.timer;
import opensf.ktl.trace;

export class KtlLogStreamKernel;
export class OverlayLog;
export class OverlayManager;
export class FileObjectTable;
export class LogStreamOpenGateContext;

export class ThrottledKIoBufferAllocator : public KObject<ThrottledKIoBufferAllocator>, public KShared<ThrottledKIoBufferAllocator>
{
    private:
        friend class KShared<ThrottledKIoBufferAllocator>;
        friend void ::_delete<ThrottledKIoBufferAllocator>(ThrottledKIoBufferAllocator*);
        ThrottledKIoBufferAllocator();
        ~ThrottledKIoBufferAllocator();
        ThrottledKIoBufferAllocator(ThrottledKIoBufferAllocator const&) = delete;
        ThrottledKIoBufferAllocator& operator=(ThrottledKIoBufferAllocator const&) = delete;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<ThrottledKIoBufferAllocator>;
        using CSPtr = KSharedPtr<ThrottledKIoBufferAllocator const>;

    ThrottledKIoBufferAllocator(
        /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits
       );

    static ktl::StatusCode
    CreateThrottledKIoBufferAllocator(
        /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag,
        /* [out] */ ThrottledKIoBufferAllocator::SPtr& Context);

    public:
    class AsyncAllocateKIoBufferContext : public KAsyncContextBase
    {
        private:
            friend void ::_delete<AsyncAllocateKIoBufferContext>(AsyncAllocateKIoBufferContext*);
            AsyncAllocateKIoBufferContext();
            ~AsyncAllocateKIoBufferContext() override;

        public:
            using SPtr = KSharedPtr<AsyncAllocateKIoBufferContext>;
            using CSPtr = KSharedPtr<AsyncAllocateKIoBufferContext const>;

            friend ThrottledKIoBufferAllocator;

            AsyncAllocateKIoBufferContext(
                /* [in] */ ThrottledKIoBufferAllocator& OM
            );

            void CompleteRequest(
                /* [in] */ ktl::StatusCode Status
            )
            {
                Complete(Status);
            }

            //
            // Accessors
            //
            static constexpr std::uint32_t _AllocationExtentSize = 64 * 1024;
            static inline std::uint32_t GetAllocationExtentSize()
            {
                return(_AllocationExtentSize);
            }

            inline std::int64_t GetSize()
            {
                return((std::int64_t)_Size);
            }

            inline std::uint32_t GetSizeUlong()
            {
                return(_Size);
            }

            using Deadline = std::chrono::time_point<std::chrono::steady_clock, std::chrono::milliseconds>;

            std::uint64_t GetTickTimeout() const
            {
                return _deadline == Deadline::max() ? 0 : _deadline.time_since_epoch().count();
            }

            inline std::uint64_t GetTimeout()
            {
                return(_Timeout);
            }

            inline void SetIoBufferPtr(
                /* [in][optional] */ KIoBuffer* IoBufferPtr
            )
            {
                *_IoBufferPtr = IoBufferPtr;
            }

            //
            // Size must be a multiple of 4K
            //
            void
            StartAllocateKIoBuffer(
                /* [in] */ std::uint32_t Size,
                /* [in] */ std::uint64_t Timeout,
                /* [out] */ KIoBuffer::SPtr& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

            void DoComplete(
                /* [in] */ ktl::StatusCode Status
            );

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
            enum { Initial,
                   WaitForFreeMemory, AllocateMemory,
                   Completed, CompletedWithError } _State;

            void FSMContinue(
                /* [in] */ ktl::StatusCode Status
                );

            void OperationCompletion(
                /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                /* [in] */ KAsyncContextBase& Async
                );

        private:
            //
            // General members
            //
            ThrottledKIoBufferAllocator::SPtr _OM;
            KListEntry _AllocsWaitingListEntry;

            //
            // Parameters to api
            //
            std::int32_t _Size;
            KIoBuffer::SPtr* _IoBufferPtr;
            std::uint64_t _Timeout;

            //
            // Members needed for functionality
            //
            Deadline _deadline = Deadline::max();
    };

    ktl::StatusCode
    CreateAsyncAllocateKIoBufferContext(
        /* [out] */ AsyncAllocateKIoBufferContext::SPtr& Context);

    void FreeKIoBuffer(
        /* [in] */ KActivityId ActivityId,
        /* [in] */ std::int32_t Size
    );

    void SetLimit(
        /* [in] */ std::int64_t Min,
        /* [in] */ std::int64_t Max,
        /* [in] */ std::int32_t PerStream
    );

    std::int32_t AddToLimit(
    );

    void RemoveFromLimit(
        std::int32_t Limit
    );

    inline std::int64_t GetFreeAllocation()
    {
        return GetTotalAllocationLimit() - GetCurrentAllocations();
    }

    inline bool IsUnderMemoryPressure()
    {
        return( _WaitingAllocsList.Count() != 0 );
    }

    inline std::int64_t GetCurrentAllocations()
    {
        return _CurrentAllocations.load();
    }

    inline std::int64_t GetTotalAllocationLimit()
    {
        return _TotalAllocationLimit.load();
    }

    void SetAllocationTimeoutInMs(std::uint32_t AllocationTimeoutInMs)
    {
        _AllocationTimeoutInMs = AllocationTimeoutInMs;
    }

    void Shutdown();

    // If there is an entry on the list then the timer will fire so
    // that the entry has a chance to be satisfied
    static constexpr std::uint32_t _PingTimerInMs = 1000;

    private:
        ktl::StatusCode AllocateIfPossible(
            /* [in] */ bool RetryAllocation,
            /* [in] */ AsyncAllocateKIoBufferContext& WaitingAlloc
        );

        void ProcessFreedMemory();

        void ProcessTimedOutRequests();

        void AddToList(
            /* [in] */ bool InsertHead,
            /* [in] */ AsyncAllocateKIoBufferContext& WaitingAlloc
        );

        ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr RemoveTopOfList();

        void TimerCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        bool RestartTimerIfNeeded();

        std::uint32_t GetAllocationTimeoutInMs()
        {
            return(_AllocationTimeoutInMs);
        }

    private:
        std::uint32_t _AllocationTimeoutInMs;
        std::atomic<std::int64_t> _TotalAllocationLimit;
        std::int64_t _MaxAllocationLimit;
        std::int32_t _PerStreamAllocation;

        std::mutex _Lock;
        KTimer::SPtr _Timer;
        bool _TimerRunning;
        bool _ShuttingDown;
        KNodeList<AsyncAllocateKIoBufferContext> _WaitingAllocsList;
        std::atomic<std::int64_t> _CurrentAllocations;
};

export class OverlayStreamBase : public ktl::log::StreamContract<WrappedServiceBase> {};

export class OverlayStream;

export class OverlayGlobalContext : public KAsyncGlobalContext
{
    private:
        friend void ::_delete<OverlayGlobalContext>(OverlayGlobalContext*);
        OverlayGlobalContext();
        ~OverlayGlobalContext() override;

    public:
        using SPtr = KSharedPtr<OverlayGlobalContext>;
        using CSPtr = KSharedPtr<OverlayGlobalContext const>;

    private:

public:
    OverlayGlobalContext(
        /* [in] */ KActivityId ActivityId
        );

    static ktl::StatusCode Create(
        /* [in] */ OverlayStream& OS,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag,
        /* [out] */ OverlayGlobalContext::SPtr& GlobalContext);
};

export class OverlayStream : public OverlayStreamBase
{
    private:
        friend void ::_delete<OverlayStream>(OverlayStream*);
        OverlayStream();
        ~OverlayStream() override;

    public:
        using SPtr = KSharedPtr<OverlayStream>;
        using CSPtr = KSharedPtr<OverlayStream const>;

        OverlayStream(
            /* [in] */ OverlayLog& OverlayLog,
            /* [in] */ RvdLogManager& BaseLogManager,
            /* [in] */ RvdLog& BaseSharedLog,
            /* [in] */ const KtlLogStreamId& StreamId,
            /* [in] */ const KGuid& DiskId,
            /* [in][optional] */ KString const * const Path,
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [in] */ std::int64_t StreamSize,
            /* [in] */ std::uint32_t StreamMetadataSize,
            /* [in] */ ThrottledKIoBufferAllocator &ThrottledAllocator
            );

    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static ktl::StatusCode CreateUnderlyingService(
            /* [out] */ WrappedServiceBase::SPtr& Context,
            /* [in] */ ServiceWrapper& FreeService,
            /* [in] */ ServiceWrapper::Operation& OperationOpen,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ktl::StatusCode StartServiceOpen(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        ) override ;

        ktl::StatusCode StartServiceClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) override ;

    public:
        // Each request performed against the stream must call
        // TryAcquireRequestRef() successfully from the Start..()
        // before actually starting the request. It may return an error
        // in the case that the container is closing.
        //
        // ReleaseRequestRef() should be called when the operation has
        // completed and is about to be completed back up to the caller.
        //
        ktl::StatusCode TryAcquireRequestRef();
        void ReleaseRequestRef();

        //
        // This overlay container tracks the KTL shim objects using it
        //
        void
        AddKtlLogStream(
            /* [in] */ KtlLogStreamKernel& StreamUser
        );

        void
        RemoveKtlLogStream(
            /* [in] */ KtlLogStreamKernel& StreamUser
        );

        inline bool IsClosed()
        {
            return(_ObjectState == Closed);
        }

        inline KtlLogStreamId GetStreamId()
        {
            return(_StreamId);
        }

        inline KSharedPtr<OverlayLog> GetOverlayLog()
        {
            return(_OverlayLog);
        }

        inline RvdLog::SPtr GetBaseSharedLog()
        {
            return(_BaseSharedLog);
        }

        inline std::uint32_t GetMaxRecordSize()
        {
            return(_MaxRecordSize);
        }

        inline std::uint32_t QueryMaxMetadataLength()
        {
            return(_StreamMetadataSize);
        }

        inline RvdLogStream::SPtr GetSharedLogStream()
        {
            return(_SharedLogStream);
        }

        inline RvdLogStream::SPtr GetDedicatedLogStream()
        {
            return(_DedicatedLogStream);
        }

        inline void SetSharedLogStream(RvdLogStream& Stream)
        {
            _SharedLogStream = &Stream;
        }

        inline void SetDedicatedLogStream(RvdLogStream& Stream)
        {
            _DedicatedLogStream = &Stream;
            if (_CoalesceRecords)
            {
                _CoalesceRecords->SetDedicatedLogStream(Stream);
            }
        }

        inline std::uint32_t GetThrottledAllocatorBytes()
        {
            return(_ThrottledAllocatorBytes);
        }

        inline bool IsNextRecordFirstWrite()
        {
            return(_IsNextRecordFirstWrite);
        }

        inline void ResetIsNextRecordFirstWrite()
        {
            ktl::Invariant(static_cast<bool>(_IsNextRecordFirstWrite), "_IsNextRecordFirstWrite");
            _IsNextRecordFirstWrite = false;
        }

        inline void SetThrottledAllocatorBytes(
            std::uint32_t ThrottledAllocatorBytes
        )
        {
            _ThrottledAllocatorBytes = ThrottledAllocatorBytes;
        }

        inline void SetDisableCoalescing(/* [in] */ bool Flag)
        {
            _DisableCoalescing = Flag;
        }
        inline bool IsDisableCoalescing()
        {
            return(_DisableCoalescing);
        }

        inline KGuid GetDiskId()
        {
            return(_DiskId);
        }

        inline KString const * GetPath()
        {
            return(_Path.RawPtr());
        }

        inline KtlLogContainerId GetDedicatedContainerId()
        {
            return(_DedicatedContainerId);
        }

#if DBG
        inline std::uint32_t GetSharedTimerDelay()
        {
            return(_SharedTimerDelay);
        }

        inline void SetSharedTimerDelay(/* [in] */ std::uint32_t Delay)
        {
            _SharedTimerDelay = Delay;
        }

        inline std::uint32_t GetDedicatedTimerDelay()
        {
            return(_DedicatedTimerDelay);
        }

        inline void SetDedicatedTimerDelay(/* [in] */ std::uint32_t Delay)
        {
            _DedicatedTimerDelay = Delay;
        }

#endif
        inline OverlayGlobalContext::SPtr GetGlobalContext()
        {
            return(_GlobalContext);
        }

        static inline bool IsStreamEmpty(
            /* [in] */ RvdLogAsn LowAsn,
            /* [in] */ RvdLogAsn HighAsn,
            /* [in] */ RvdLogAsn TruncationAsn
        )
        {
            return( (LowAsn == HighAsn) && (HighAsn <= TruncationAsn) );
        }

        inline bool IsStreamForLogicalLog()
        {
            return(_IsStreamForLogicalLog);
        }

        void SetSharedQuota(
            /* [in] */ std::int64_t Quota
            )
        {
            _SharedLogQuota = Quota;
        }

        std::uint64_t GetStreamSize(
        )
        {
            return(_StreamSize);
        }

        std::int64_t GetSharedQuota(
        )
        {
            return(_SharedLogQuota);
        }

        void SetLastSharedLogStatus(
            /* [in] */ ktl::StatusCode Status
        )
        {
            _LastSharedLogStatus = Status;
        }

        bool IsUnderPressureToFlush();

        std::int64_t GetDedicatedWriteBytesOutstanding()
        {
            return _DedicatedWriteBytesOutstanding.load();
        }

        std::int64_t GetDedicatedWriteBytesOutstandingThreshold()
        {
            return(_DedicatedWriteBytesOutstandingThreshold);
        }

        void AddDedicatedWriteBytesOutstanding(
            /* [in] */ std::uint32_t NumberBytes
            )
        {
            _DedicatedWriteBytesOutstanding.fetch_add(NumberBytes);
        }

        void SubtractDedicatedWriteBytesOutstanding(
            /* [in] */ std::uint32_t NumberBytes
            )
        {
            _DedicatedWriteBytesOutstanding.fetch_sub(NumberBytes);
        }

        void SetDedicatedWriteBytesOutstandingThreshold(/* [in] */ std::int64_t Number)
        {
            _DedicatedWriteBytesOutstandingThreshold = Number;
        }

        //
        // This is the delay time to use when debugging the scenario
        // where the shared or dedicated log is delayed to force
        // completions at different times.
        //
        static constexpr std::uint32_t DebugDelayTimeInMs = 250;

        ktl::StatusCode ComputeLogPercentageUsed(/* [out] */ std::uint32_t& PercentageUsed);

        ktl::StatusCode ComputeLogSizeAndSpaceRemaining(
            /* [out] */ std::uint64_t& LogSize,
            /* [out] */ std::uint64_t& SpaceRemaining
        );

        inline void SetLogicalLogTailOffset(/* [in] */ KtlLogAsn TailOffset)
        {
            _LogicalLogTailOffset.Set(TailOffset.Get());
        }

        inline KtlLogAsn GetLogicalLogTailOffset()
        {
            return _LogicalLogTailOffset.Get();
        }

        inline void SetIfLargerLogicalLogTailOffset(/* [in] */ KtlLogAsn TailOffset)
        {
            _LogicalLogTailOffset.SetIfLarger(TailOffset);
        }

        inline std::uint64_t GetLogicalLogLastVersion()
        {
            return(_LogicalLogLastVersion);
        }

        inline void SetIfLargerLogicalLogLastVersion(/* [in] */ std::uint64_t Version)
        {
            // CONSIDER: Doing this in a way that is interlocked
            if (Version > _LogicalLogLastVersion)
            {
                _LogicalLogLastVersion = Version;
            }
        }

        inline ktl::StatusCode GetFailureStatus()
        {
            return(_FailureStatus);
        }

        inline void SetFailureStatus(/* [in] */ ktl::StatusCode Status)
        {
            _FailureStatus = Status;
        }

        inline std::uint32_t GetSharedMaximumRecordSize()
        {
            return(_SharedMaximumRecordSize);
        }

        inline void SetWriteOnlyToDedicated(/* [in] */ bool Flag)
        {
            _WriteOnlyToDedicated = Flag;
        }

        inline bool GetWriteOnlyToDedicated()
        {
            return(_WriteOnlyToDedicated);
        }

        inline KtlLogAsn GetSharedTruncationAsn()
        {
            return _SharedTruncationAsn.Get();
        }

        inline void SetSharedTruncationAsn(/* [in] */ KtlLogAsn TruncationAsn)
        {
            _SharedTruncationAsn.Set(TruncationAsn.Get());
        }

        inline void SetIfLargerSharedTruncationAsn(/* [in] */ KtlLogAsn TruncationAsn)
        {
            _SharedTruncationAsn.SetIfLarger(TruncationAsn);
        }

        inline std::uint64_t GetSharedTruncationVersion(void)
        {
            return(_SharedTruncationVersion);
        }

        inline void UpdateSharedTruncationVersion(/* [in] */ std::uint64_t Version)
        {
            {
                std::lock_guard guard(_SharedTruncationValuesLock);
                if (_SharedTruncationVersion < Version)
                {
                    _SharedTruncationVersion = Version;
                }
            }
        }

        ktl::StatusCode CreateTruncateCompletedWaiter(
            /* [out] */ KAsyncEvent::WaitContext::SPtr& WaitContext
        );

        void ResetTruncateCompletedEvent();

        inline KLogicalLogInformation::StreamBlockHeader* GetRecoveredLogicalLogHeader()
        {
            return(&_RecoveredLogicalLogHeader);
        }

        inline std::uint32_t GetPeriodicFlushTimeInSec()
        {
            return(_PeriodicFlushTimeInSec);
        }

        inline std::uint32_t GetPeriodicTimerIntervalInSec()
        {
            return(_PeriodicTimerIntervalInSec);
        }

        inline void SetPeriodicFlushTimeInSec(/* [in] */ std::uint32_t Time)
        {
            _PeriodicFlushTimeInSec = Time;
        }

        inline void SetPeriodicTimerIntervalInSec(/* [in] */ std::uint32_t Interval)
        {
            _PeriodicTimerIntervalInSec = Interval;
        }

        inline void SetPeriodicTimerTestDelayInSec(/* [in] */ std::uint32_t Seconds)
        {
            _PeriodicTimerTestDelayInSec = Seconds;
        }

        inline std::uint32_t GetPeriodicTimerTestDelayInSec()
        {
            return(_PeriodicTimerTestDelayInSec);
        }

    private:

        void DeleteTailTruncatedRecords(
            /* [in] */ bool ForSharedLog,
            /* [in] */ RvdLogAsn RecordAsn
        );

        ktl::StatusCode DetermineStreamTailAsn(
            /* [out] */ KtlLogAsn& StreamTailAsn
            );

        class AsyncCopySharedToDedicatedContext : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncCopySharedToDedicatedContext>(AsyncCopySharedToDedicatedContext*);
                AsyncCopySharedToDedicatedContext();
                ~AsyncCopySharedToDedicatedContext() override;

            public:
                using SPtr = KSharedPtr<AsyncCopySharedToDedicatedContext>;
                using CSPtr = KSharedPtr<AsyncCopySharedToDedicatedContext const>;

            AsyncCopySharedToDedicatedContext(
                /* [in] */ OverlayStream& OStream,
                /* [in] */ RvdLogStream& SharedLogStream,
                /* [in] */ RvdLogStream& DedicatedLogStream
                );

                void
                StartCopySharedToDedicated(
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
                enum { Initial, ReadRecord, WriteRecord } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;
                RvdLogStream::SPtr  _SharedLogStream;
                RvdLogStream::SPtr  _DedicatedLogStream;
                RvdLogStream::AsyncReadContext::SPtr _SharedRead;
                RvdLogStream::AsyncWriteContext::SPtr _DedicatedWrite;

                //
                // Parameters to api
                //

                //
                // Members needed for functionality (reused)
                //
                RvdLogAsn _CopyAsn;
                std::uint64_t _CopyVersion;
                KBuffer::SPtr _CopyMetadataBuffer;
                KIoBuffer::SPtr _CopyIoBuffer;
        };

        ktl::StatusCode
        CreateAsyncCopySharedToDedicatedContext(/* [out] */ AsyncCopySharedToDedicatedContext::SPtr& Context);

        class AsyncCopySharedToBackupContext : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncCopySharedToBackupContext>(AsyncCopySharedToBackupContext*);
                AsyncCopySharedToBackupContext();
                ~AsyncCopySharedToBackupContext() override;

            public:
                using SPtr = KSharedPtr<AsyncCopySharedToBackupContext>;
                using CSPtr = KSharedPtr<AsyncCopySharedToBackupContext const>;

                AsyncCopySharedToBackupContext(
                    /* [in] */ OverlayStream& OStream,
                    /* [in] */ RvdLogManager& LogManager,
                    /* [in] */ RvdLogStream& SharedLogStream
                );

                void
                StartCopySharedToBackup(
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
                enum { Initial, CreateBackupLog, CreateBackupStream,
                      CopyRecords, ReadRecord, WriteRecord } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Parameters to api
                //
                RvdLogManager::SPtr _LogManager;
                RvdLogStream::SPtr  _SharedLogStream;

                //
                // Members needed for functionality (reused)
                //
                KString::SPtr _Path;
                RvdLogManager::AsyncOpenLog::SPtr _OpenLog;
                RvdLogManager::AsyncCreateLog::SPtr _CreateLog;
                RvdLog::AsyncOpenLogStreamContext::SPtr _OpenStream;
                RvdLog::AsyncCreateLogStreamContext::SPtr _CreateStream;

                RvdLog::SPtr _BackupLogContainer;
                RvdLogStream::SPtr  _BackupLogStream;
                RvdLogStream::AsyncReadContext::SPtr _SharedRead;
                RvdLogStream::AsyncWriteContext::SPtr _BackupWrite;

                RvdLogAsn _CopyAsn;
                std::uint64_t _CopyVersion;
                KBuffer::SPtr _CopyMetadataBuffer;
                KIoBuffer::SPtr _CopyIoBuffer;
                static constexpr std::wstring_view _LogType = L"Winfab Backup Logical Log";
        };

        ktl::StatusCode
        CreateAsyncCopySharedToBackupContext(
            /* [out] */ AsyncCopySharedToBackupContext::SPtr& Context
            );

    public:
        //
        // Unit test support routines
        //
        typedef enum { Unassigned = 0,
                      OpenInitial = 1, AllocateResources = 2, WaitForGate = 3,
                      OpenSharedStream = 4, OpenDedicatedContainer = 5,
                      OpenDedicatedStream = 6, CopyFromSharedToDedicated = 7, FinishOpen = 8,
                      RecoverTailTruncationAsn = 9, RecoverTailTruncationAsnNoRecord = 10,
                      CloseDedicatedContainer = 11, WaitForDedicatedContainerClose = 12,
                      CopySharedLogDataToBackup = 13, CleanupStreamResources = 14, BeginCopyFromSharedToDedicated = 15,
                      VerifyDedicatedSharedContiguousness = 16,
               CloseInitial = 100, CloseDedicatedLog = 101
             } OpenCloseState;

        inline OpenCloseState GetOpenCloseState()
        {
            return(_State);
        }

        inline void SetOpenCloseState(/* [in] */ OpenCloseState State)
        {
            _State = State;
        }

        typedef KDelegate<void(
            /* [in] */ OverlayStream& OverlayStream,
            /* [in] */ OpenCloseState OldState,
            /* [in] */ OpenCloseState NewState
            )> OpenServiceFSMCallout;

        void SetOpenServiceFSMCallout(/* [in][optional] */ OpenServiceFSMCallout Callout)
        {
            _OpenServiceFSMCallout = Callout;
        }

        OpenServiceFSMCallout _OpenServiceFSMCallout;

    protected:
        void OnServiceOpen() override ;
        void OnServiceClose() override ;
        void OnServiceReuse() override ;

    private:
        enum { Closed, Opened } _ObjectState;

        OpenCloseState _State;

        void AdvanceState(/* [in] */ OpenCloseState NewState)
        {
            if (_OpenServiceFSMCallout)
            {
                _OpenServiceFSMCallout(*this, _State, NewState);
            }
            _State = NewState;
        }

        void
        DoCompleteOpen(
            /* [in] */ ktl::StatusCode Status
            );

        void OpenServiceFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void CloseServiceFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void OpenServiceCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void OpenServiceReadRecordCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void CloseServiceCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void CheckThresholdNotifications(
            );

    //
    // Stream metadata read/write
    //
    public:
        class AsyncWriteMetadataContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncWriteMetadataContextOverlay>(AsyncWriteMetadataContextOverlay*);
                AsyncWriteMetadataContextOverlay();
                ~AsyncWriteMetadataContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncWriteMetadataContextOverlay>;
                using CSPtr = KSharedPtr<AsyncWriteMetadataContextOverlay const>;

                AsyncWriteMetadataContextOverlay(
                    /* [in] */ OverlayStream& OStream
                    );

                void
                StartWriteMetadata(
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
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
                enum { Initial, OpenDedMBInfo, WriteMetadata, CloseDedMBInfo } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Parameters to api
                //
                KIoBuffer::SPtr _IoBuffer;

                //
                // Members needed for functionality (reused)
                //
                DedicatedLCMBInfoAccess::SPtr _DedMBInfo;
                DedicatedLCMBInfoAccess::AsyncWriteMetadataContext::SPtr _WriteMetadata;
                bool _RequestRefAcquired;
                ktl::StatusCode _LastStatus;
        };

        ktl::StatusCode
        CreateAsyncWriteMetadataContext(/* [out] */ AsyncWriteMetadataContextOverlay::SPtr& Context);

        class AsyncReadMetadataContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncReadMetadataContextOverlay>(AsyncReadMetadataContextOverlay*);
                AsyncReadMetadataContextOverlay();
                ~AsyncReadMetadataContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncReadMetadataContextOverlay>;
                using CSPtr = KSharedPtr<AsyncReadMetadataContextOverlay const>;

                AsyncReadMetadataContextOverlay(
                    /* [in] */ OverlayStream& OStream
                    );

                void
                StartReadMetadata(
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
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
                enum { Initial, OpenDedMBInfo, ReadMetadata, CloseDedMBInfo } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                 //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Parameters to api
                //
                KIoBuffer::SPtr* _IoBufferPtr;

                //
                // Members needed for functionality (reused)
                //
                KIoBuffer::SPtr _IoBuffer;
                DedicatedLCMBInfoAccess::SPtr _DedMBInfo;
                DedicatedLCMBInfoAccess::AsyncReadMetadataContext::SPtr _ReadMetadata;
                bool _RequestRefAcquired;
                ktl::StatusCode _LastStatus;
        };

        ktl::StatusCode
        CreateAsyncReadMetadataContext(/* [out] */ AsyncReadMetadataContextOverlay::SPtr& Context);

        class AsyncIoctlContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncIoctlContextOverlay>(AsyncIoctlContextOverlay*);
                AsyncIoctlContextOverlay();
                ~AsyncIoctlContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncIoctlContextOverlay>;
                using CSPtr = KSharedPtr<AsyncIoctlContextOverlay const>;

                AsyncIoctlContextOverlay(
                    /* [in] */ OverlayStream& OStream,
                    /* [in] */ RvdLog& DedicatedLogContainer
                    );

                void
                StartIoctl(
                    /* [in] */ std::uint32_t ControlCode,
                    /* [in][optional] */ KBuffer* const InBuffer,
                    /* [out] */ std::uint32_t& Result,
                    /* [out] */ KBuffer::SPtr& OutBuffer,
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
                enum { Initial, Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;
                RvdLog::SPtr _DedicatedLogContainer;

                //
                // Parameters to api
                //
                std::uint32_t _ControlCode;
                KBuffer::SPtr _InBuffer;
                std::uint32_t* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality (reused)
                //
                bool _RequestRefAcquired;
        };

        ktl::StatusCode
        CreateAsyncIoctlContext(/* [out] */ AsyncIoctlContextOverlay::SPtr& Context);

    //
    // Interface to the stream should match that of the core logger
    //
    public:
        std::int64_t
        QueryLogStreamUsage() override ;

        void
        QueryLogStreamType(/* [out] */ RvdLogStreamType& LogStreamType) override ;

        void
        QueryLogStreamId(/* [out] */ RvdLogStreamId& LogStreamId) override ;

        ktl::StatusCode
        QueryRecordRange(
            /* [out][optional] */ RvdLogAsn* const LowestAsn,
            /* [out][optional] */ RvdLogAsn* const HighestAsn,
            /* [out][optional] */ RvdLogAsn* const LogTruncationAsn) override ;

        std::uint64_t QueryCurrentReservation() override ;

        ktl::StatusCode
        SetTruncationCompletionEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) override
        {
            static_cast<void>(EventToSignal);
            ktl::Invariant(false, "false");
            return(ktl::status::success);
        }

        class AsyncDestagingWriteContextOverlay;

        class CoalesceRecords : public KObject<CoalesceRecords>, public KShared<CoalesceRecords>
        {
            private:
                friend class KShared<CoalesceRecords>;
                friend void ::_delete<CoalesceRecords>(CoalesceRecords*);
                CoalesceRecords();
                ~CoalesceRecords();
                CoalesceRecords(CoalesceRecords const&) = delete;
                CoalesceRecords& operator=(CoalesceRecords const&) = delete;

            public:
                static constexpr bool KIsSharedClassImp = true;
                using SPtr = KSharedPtr<CoalesceRecords>;
                using CSPtr = KSharedPtr<CoalesceRecords const>;

                friend OverlayStream;

            class AsyncAppendOrFlushContext;

            CoalesceRecords(
                /* [in] */ OverlayStream& OS,
                /* [in] */ RvdLog& DedicatedLogContainer,
                /* [in] */ RvdLogStream& DedicatedLogStream,
                /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator,
                /* [in] */ KActivityId ActivityId,
                /* [in] */ std::uint32_t IoBufferSize,
                /* [in] */ std::uint32_t MetadataBufferSize,
                /* [in] */ std::uint32_t ReservedMetadataSize
                );

            //
            // Accessors
            //
            void DisablePeriodicFlush()
            {
                _PeriodicFlushInProgress = -1;
            }

            inline const KActivityId GetActivityId()
            {
                return(_ActivityId);
            }

            inline KBuffer::SPtr GetMetadataBufferX()
            {
                return(_MetadataBufferX);
            }

            inline KIoBuffer::SPtr GetIoBufferX()
            {
                return(_IoBufferX);
            }

            inline void SetPeriodicFlushContext(
                /* [in][optional] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* PeriodicFlushContext
            )
            {
                _PeriodicFlushContext = PeriodicFlushContext;
            }

            inline KTimer* GetPeriodicTimerContext()
            {
                return(_FlushTimer.RawPtr());
            }

            inline OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* GetPeriodicFlushContext()
            {
                return(_PeriodicFlushContext.RawPtr());
            }

            inline void SetCloseFlushContext(
                /* [in][optional] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* CloseFlushContext
            )
            {
                _CloseFlushContext = CloseFlushContext;
            }

            inline OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* GetCloseFlushContext()
            {
                return(_CloseFlushContext.RawPtr());
            }

            inline void SetDedicatedLogStream(RvdLogStream& Stream)
            {
                _DedicatedLogStream = &Stream;

                if (_PeriodicFlushContext)
                {
                    _PeriodicFlushContext->SetDedicatedLogStream(Stream);
                }

                if (_CloseFlushContext)
                {
                    _CloseFlushContext->SetDedicatedLogStream(Stream);
                }
            }

        public:
            class AsyncFlushingRecordsContext : public KAsyncContextBase
            {
                private:
                    friend void ::_delete<AsyncFlushingRecordsContext>(AsyncFlushingRecordsContext*);
                    AsyncFlushingRecordsContext();
                    ~AsyncFlushingRecordsContext() override;

                public:
                    using SPtr = KSharedPtr<AsyncFlushingRecordsContext>;
                    using CSPtr = KSharedPtr<AsyncFlushingRecordsContext const>;

                    friend CoalesceRecords;

                AsyncFlushingRecordsContext(
                    /* [in] */ OverlayStream& OS,
                    /* [in] */ OverlayStream::CoalesceRecords& CR,
                    /* [in] */ RvdLogStream& DedicatedLogStream
                );

                inline std::uint64_t GetStreamOffset()
                {
                    return(_StreamOffset);
                }

                inline std::uint64_t GetHighestOperationId()
                {
                    return(_HighestOperationId);
                }

                inline std::uint32_t GetDataSize()
                {
                    return(_DataSize);
                }

                inline std::uint64_t GetIoBufferSize()
                {
                    return(_IoBuffer->QuerySize());
                }

                inline KBuffer::SPtr GetMetadataBuffer()
                {
                    return(_MetadataBuffer);
                }

                inline KIoBuffer::SPtr GetIoBuffer()
                {
                    return(_IoBuffer);
                }

                std::uint32_t CoalescingWriteCount()
                {
                    return(_CoalescingWrites.Count());
                }

                bool IsCoalesceWritesEmpty()
                {
                    return(_CoalescingWrites.IsEmpty());
                }

                void AppendCoalescingWrite(
                    /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* Context
                )
                {
                    _CoalescingWrites.AppendTail(Context, &AsyncAppendOrFlushContext::_CoalescingListEntry);
                }

                void CompleteFlushingAsyncs(
                    /* [in] */ ktl::StatusCode Status
                );

                void StartFlushRecords(
                    /* [in] */ std::uint64_t ReserveToUse,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

            protected:
                void
                    OnStart(
                    ) override;

                void
                    OnReuse(
                    ) override;

                void
                    OnCompleted(
                    ) override;

                void
                    OnCancel(
                    ) override;

            private:
                enum { Initial, Flushing, CompletedWithError } _State;

            void FSMContinue(
                /* [in] */ ktl::StatusCode Status
                );

            void OperationCompletion(
                /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                /* [in] */ KAsyncContextBase& Async
                );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;
                CoalesceRecords::SPtr _CoalesceRecords;
                RvdLogStream::SPtr _DedicatedLogStream;

                //
                // Parameters for API
                //
                std::uint64_t _ReserveToUse;

                //
                // Members needed for functionality (reused)
                //
                KListEntry _FlushingListEntry;
                KNodeList<AsyncAppendOrFlushContext> _CoalescingWrites;
                std::uint64_t _StreamOffset;
                std::uint64_t _HighestOperationId;
                std::uint32_t _DataSize;
                KBuffer::SPtr _MetadataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                bool _RequestRefAcquired;
                RvdLogStream::AsyncWriteContext::SPtr _DedicatedWrite;
            };

            ktl::StatusCode CreateAsyncFlushingRecordsContext(
                /* [out] */ AsyncFlushingRecordsContext::SPtr& Context
                );

        public:

            //
            // All Asyncs must run in the same apartment to ensure that
            // the CoalesceRecords data structures are accessed in a
            // safe manner. The apartment chosen is that of the
            // OverlayStream. Additionally the asyncs are ordered so
            // they run in a first in, first out way. This is important
            // since the dedicated writes need to be in order when
            // coalescing into a larger record. The higher layers
            // ensure that records are written in order.
            //
            // Asyncs that are awaiting their turn to run in order are
            // kept on the _WaitingCoalescingRecords list. Asyncs that
            // have already been coalesced and are awaiting flush are
            // kept on the _CoalescingRecords list.
            //
            class AsyncAppendOrFlushContext : public KAsyncContextBase
            {
                private:
                    friend void ::_delete<AsyncAppendOrFlushContext>(AsyncAppendOrFlushContext*);
                    AsyncAppendOrFlushContext();
                    ~AsyncAppendOrFlushContext() override;

                public:
                    using SPtr = KSharedPtr<AsyncAppendOrFlushContext>;
                    using CSPtr = KSharedPtr<AsyncAppendOrFlushContext const>;

                    friend CoalesceRecords;
                    friend AsyncFlushingRecordsContext;

                AsyncAppendOrFlushContext(
                    /* [in] */ OverlayStream& OS,
                    /* [in] */ CoalesceRecords& CR,
                    /* [in] */ RvdLog& DedicatedLogContainer,
                    /* [in] */ RvdLogStream& DedicatedLogStream,
                    /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator
                    );

                void
                CompleteRequest(
                    /* [in] */ ktl::StatusCode Status
                    );

                void
                StartAppend(
                    /* [in] */ KBuffer& RecordMetadataBuffer,
                    /* [in] */ KIoBuffer& RecordIoBuffer,
                    /* [in] */ std::uint64_t ReserveToUse,
                    /* [in] */ bool ForceFlush,
                    /* [in] */ KIoBuffer* CoalesceIoBuffer,
                    /* [in] */ AsyncDestagingWriteContextOverlay& DestagingWriteContext,
                    // ParentAsync is always OverlayStream object to ensure proper ordering
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartFlush(
                    /* [in] */ bool IsClosing,
                    // ParentAsync is always OverlayStream object to ensure proper ordering
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                inline bool IsFlushContext()
                {
                    return(_AppendState == AppendState::AppendUnassigned);
                }

                inline bool IsAppendContext()
                {
                    return(_AppendState == AppendState::AppendInitial);
                }

                inline void SetAsyncEvent()
                {
                    _AsyncEvent.SetEvent();
                }

                inline void SetDedicatedLogStream(RvdLogStream& Stream)
                {
                    _DedicatedLogStream = &Stream;
                }

                inline std::uint64_t GetStreamOffset()
                {
                    return(_LLSource.GetStreamOffset());
                }

                inline std::uint64_t GetVersion()
                {
                    return(_LLSource.GetVersion());
                }

                inline std::uint32_t GetDataSize()
                {
                    return(_LLSource.GetDataSize());
                }

                inline KBuffer::SPtr GetMetadataBuffer()
                {
                    return(_RecordMetadataBuffer);
                }

                inline KIoBuffer::SPtr GetIoBuffer()
                {
                    return(_RecordIoBuffer);
                }

                //
                // Expose this as public so that tests can intercept
                // the async via KAsyncInterceptor
                //
                void
                    OnStart(
                    ) override;

            protected:
                void
                    OnReuse(
                    ) override;

                void
                    OnCompleted(
                    ) override;

                void
                    OnCancel(
                    ) override;

            private:
                typedef enum { AppendUnassigned, AppendInitial, AppendPerformDirectWrite, AppendWritingDirectly, AppendCopyRecordData,
                               AppendWaitForFlush, AppendFlushInProgress, AppendCompleted, AppendCompletedWithError } AppendState;
                AppendState _AppendState;

                typedef enum {
                               FlushUnassigned, FlushInitial, FlushWaitForFlush, FlushWaitForReservationRelease,
                               FlushCompleted, FlushCompletedWithError } FlushState;
                FlushState _FlushState;

                void AppendFSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void FlushFSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void WaitToRunContext(
                    );

                inline KActivityId GetActivityId()
                {
                    return(_OverlayStream->GetActivityId());
                }

            private:
                //
                // General members
                //
                CoalesceRecords::SPtr _CoalesceRecords;
                RvdLogStream::SPtr _DedicatedLogStream;
                ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;
                OverlayStream::SPtr _OverlayStream;
                RvdLog::SPtr _DedicatedLogContainer;

                //
                // Parameters to api
                //

                // Append
                KBuffer::SPtr _RecordMetadataBuffer;
                KIoBuffer::SPtr _RecordIoBuffer;
                std::uint64_t _ReserveToUse;
                bool _ForceFlush;
                KIoBuffer::SPtr _CoalesceIoBuffer;
                KSharedPtr<AsyncDestagingWriteContextOverlay> _DestagingWriteContext;

                // TODO: Move this into a config or make it a percentage
                static constexpr std::uint32_t _MaxBytesPaddingWhenUnderPressure = 32;

                // Flush
                bool _IsClosing;

                //
                // Members needed for functionality (reused)
                //
                LLRecordObject _LLSource;
                std::uint64_t _ReserveBeingUsed;
                std::uint32_t _KIoBufferAllocationOffset;

                RvdLogStream::AsyncWriteContext::SPtr _DedicatedWrite;
                RvdLogStream::AsyncReservationContext::SPtr _DedicatedReservation;

                KListEntry _CoalescingListEntry;
                KAsyncEvent _AsyncEvent;
                KAsyncEvent::WaitContext::SPtr _WaitContext;

                bool _RequestRefAcquired;
            };

            ktl::StatusCode
            CreateAsyncAppendOrFlushContext(/* [out] */ AsyncAppendOrFlushContext::SPtr& Context);

            class AsyncReadContextCoalesce : public AsyncReadContext
            {
                private:
                    friend void ::_delete<AsyncReadContextCoalesce>(AsyncReadContextCoalesce*);
                    AsyncReadContextCoalesce();
                    ~AsyncReadContextCoalesce() override;

                public:
                    using SPtr = KSharedPtr<AsyncReadContextCoalesce>;
                    using CSPtr = KSharedPtr<AsyncReadContextCoalesce const>;

                    friend CoalesceRecords;

                    AsyncReadContextCoalesce(
                        /* [in] */ OverlayStream& OS,
                        /* [in] */ CoalesceRecords& CR
                        );

                    void
                    StartRead(
                        /* [in] */ RvdLogAsn RecordAsn,
                        /* [out][optional] */ std::uint64_t* const Version,
                        /* [out] */ KBuffer::SPtr& MetaDataBuffer,
                        /* [out] */ KIoBuffer::SPtr& IoBuffer,
                        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                    void
                    StartRead(
                        /* [in] */ RvdLogAsn RecordAsn,
                        /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
                        /* [out][optional] */ RvdLogAsn* const ActualRecordAsn,
                        /* [out][optional] */ std::uint64_t* const Version,
                        /* [out] */ KBuffer::SPtr& MetaDataBuffer,
                        /* [out] */ KIoBuffer::SPtr& IoBuffer,
                        /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                        /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                    void
                    StartRead(
                        /* [in] */ RvdLogAsn RecordAsn,
                        /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
                        /* [out][optional] */ RvdLogAsn* const ActualRecordAsn,
                        /* [out][optional] */ std::uint64_t* const Version,
                        /* [out] */ KBuffer::SPtr& MetaDataBuffer,
                        /* [out] */ KIoBuffer::SPtr& IoBuffer,
                        // ParentAsync is always OverlayStream object to ensure proper ordering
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

                    enum { Initial, PerformRead } _State;

                    void FSMContinue(
                        /* [in] */ ktl::StatusCode Status
                        );

                    void OperationCompletion(
                        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                        /* [in] */ KAsyncContextBase& Async
                        );

                private:
                    //
                    // General members
                    //
                    OverlayStream::SPtr _OverlayStream;
                    CoalesceRecords::SPtr _CoalesceRecords;
                    KAsyncEvent::WaitContext::SPtr _WaitContext;

                    //
                    // Parameters to api
                    //
                    RvdLogAsn _RecordAsn;
                    RvdLogStream::AsyncReadContext::ReadType _ReadType;
                    RvdLogAsn* _ActualRecordAsn;
                    std::uint64_t* _Version;
                    KBuffer::SPtr* _MetaDataBuffer;
                    KIoBuffer::SPtr* _IoBuffer;

                    //
                    // Members needed for functionality (reused)
                    //
                    bool _RequestRefAcquired;
            };

            ktl::StatusCode
            CreateAsyncReadContext(/* [out] */ AsyncReadContextCoalesce::SPtr& Context);

            //
            class AsyncFlushAllRecordsForClose : public KAsyncContextBase
            {
                private:
                    friend void ::_delete<AsyncFlushAllRecordsForClose>(AsyncFlushAllRecordsForClose*);
                    AsyncFlushAllRecordsForClose();
                    ~AsyncFlushAllRecordsForClose() override;

                public:
                    using SPtr = KSharedPtr<AsyncFlushAllRecordsForClose>;
                    using CSPtr = KSharedPtr<AsyncFlushAllRecordsForClose const>;

                    friend CoalesceRecords;

                    AsyncFlushAllRecordsForClose(
                        /* [in] */ OverlayStream& OS,
                        /* [in] */ CoalesceRecords& CR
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

                    enum { Initial, PerformFinalFlush, WaitForFlushingRecords } _State;

                    void FSMContinue(
                        /* [in] */ ktl::StatusCode Status
                        );

                    void OperationCompletion(
                        /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                        /* [in] */ KAsyncContextBase& Async
                        );

                private:
                    //
                    // General members
                    //
                    OverlayStream::SPtr _OverlayStream;
                    CoalesceRecords::SPtr _CoalesceRecords;
                    KAsyncEvent::WaitContext::SPtr _FlushingRecordsWait;

                    //
                    // Parameters to api
                    //

                    //
                    // Members needed for functionality (reused)
                    //
                    bool _RequestRefAcquired;
            };

            ktl::StatusCode
            CreateAsyncFlushAllRecordsForClose(/* [out] */ AsyncFlushAllRecordsForClose::SPtr& Context);

            void FlushAllRecordsForClose(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

            void ForcePeriodicFlush(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);
            void RestartPeriodicTimer();

            std::uint32_t ComputeIoBufferNeeded(
                /* [in] */ std::uint32_t RecordDataSize
            );

            inline bool IsCurrentlyExecuting(/* [in] */ AsyncAppendOrFlushContext& Async)
            {
                return(_CurrentlyExecuting == &Async);
            }

            inline void SetReserveToUse(std::uint64_t ReserveToUse)
            {
                _ReserveToUse = ReserveToUse;;
            }

            inline void AddReserveToUse(std::uint64_t ReserveToUse)
            {
                _ReserveToUse += ReserveToUse;;
            }

            inline void SubtractReserveToUse(std::uint64_t ReserveToUse)
            {
                _ReserveToUse -= ReserveToUse;;
            }

            inline std::uint32_t GetDestinationDataSize()
            {
                return(_LLDestination.GetDataSize());
            }

            inline KLogicalLogInformation::StreamBlockHeader* GetDestinationStreamBlockHeader()
            {
                return(_LLDestination.GetStreamBlockHeader());
            }

            inline void UpdateDestinationHeaderInformation(
                /* [in] */ std::uint64_t StreamOffset,
                /* [in] */ std::uint64_t Version,
                /* [in] */ std::uint64_t HeadTruncationPoint
                )
            {
                _LLDestination.UpdateHeaderInformation(StreamOffset, Version, HeadTruncationPoint);
            }

            inline void ClearDestination()
            {
                _LLDestination.Clear();
            }

            inline ktl::StatusCode ExtendDestinationIoBuffer(
                /* [in] */ KIoBuffer& IoBuffer,
                /* [in] */ std::uint32_t IoBufferOffset,
                /* [in] */ std::uint32_t SizeToExtend
                )
            {
                ktl::StatusCode status;

                status = _LLDestination.ExtendIoBuffer(IoBuffer,
                                                       IoBufferOffset,
                                                       SizeToExtend);
                return(status);
            }

            inline bool DestinationCopyFrom(
                /* [in][out] */ LLRecordObject& Source
                )
            {
                bool b;

                b = _LLDestination.CopyFrom(Source);

                return(b);
            }

            inline std::uint32_t GetDestinationFullRecordSpaceLeft()
            {
                return(_MaxCoreLoggerRecordSize - _IoBufferX->QuerySize());
            }

            inline void SetRecordMarkerPlusOne(
                /* [in] */ std::uint32_t Marker
                )
            {
                _LLDestination.SetRecordMarkerPlusOne(Marker);
            }

            inline std::uint64_t GetDestinationStreamOffset()
            {
                return(_LLDestination.GetStreamOffset());
            }

            inline std::uint32_t GetSpaceLeftInDestination()
            {
                return(_LLDestination.GetSpaceLeftInDestination());
            }

            inline std::uint32_t GetIoBufferOffsetInDestination()
            {
                return(_LLDestination.GetIoBufferOffsetInDestination());
            }

            inline AsyncFlushingRecordsContext::SPtr GetFlushingRecordsContext()
            {
                return(_FlushingRecordsContext);
            }

            inline void ResetFlushingRecordsContext()
            {
                _FlushingRecordsContext = nullptr;
            }

            inline std::uint64_t GetReserveToUse()
            {
                return(_ReserveToUse);
            }

            inline std::uint32_t GetWaitingCoalescingWritesCount()
            {
                return(_WaitingCoalescingWrites.Count());
            }

            inline bool IsClosing()
            {
                return(_IsClosing);
            }

            inline void SetIsClosing()
            {
                _IsClosing = true;
            }

            inline void CancelFlushTimer()
            {
                _FlushTimer->Cancel();
            }

            inline void StartFinalFlush(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
            {
                _CloseFlushContext->StartFlush(_IsClosing, CallbackPtr);
            }

            inline bool IsFlushingRecordsEmpty()
            {
                return(_FlushingRecords.IsEmpty());
            }

            inline std::uint32_t FlushingRecordsCount()
            {
                return(_FlushingRecords.Count());
            }

            inline ktl::StatusCode CreateFlushingRecordsWaitContext(
                /* [out] */ KAsyncEvent::WaitContext::SPtr& Wait
                )
            {
                ktl::StatusCode status;

                status = _FlushingRecordsFlushed.CreateWaitContext(GetThisAllocationTag(),
                                                                   GetThisAllocator(),
                                                                   Wait);
                return(status);
            }

            void InsertCurrentFlushingRecordsContext();

            void RemoveFlushingRecordsContext(
                /* [in] */ ktl::StatusCode Status,
                /* [in] */ AsyncFlushingRecordsContext& FlushingRecordsContext
                        );

            void RemoveAllFailedFlushingRecordsContext();

            ktl::StatusCode FindDataInFlushingRecords(
                /* [in][out] */ RvdLogAsn& RecordAsn,
                /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
                /* [out] */ std::uint64_t& Version,
                /* [out] */ KBuffer::SPtr& MetaDataBuffer,
                /* [out] */ KIoBuffer::SPtr& IoBuffer
            );

            void StartPeriodicFlush();

        private:
            //
            // Internal routines
            //
            ktl::StatusCode Initialize(
                );

            ktl::StatusCode PrepareRecordForWrite();

            void Clear();

            void AddWriteToWaitingList(
                /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
            );

            void RemoveWriteFromWaitingList(
                /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
                );

            void AddWriteToIndependentList(
                /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
            );

            void RemoveWriteFromIndependentList(
                /* [in] */ OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
                );

            void StartNextWrite(
                );

            void CompleteFlushingAsyncs(
                /* [in] */ ktl::StatusCode Status
                );

            void PeriodicTimerCompletion(
                /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                /* [in] */ KAsyncContextBase& Async
                );

            void PeriodicFlushCompletion(
                /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                /* [in] */ KAsyncContextBase& Async
                );

        private:
            OverlayStream::SPtr _OverlayStream;
            RvdLog::SPtr _DedicatedLogContainer;
            RvdLogStream::SPtr  _DedicatedLogStream;
            ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;
            KActivityId _ActivityId;

            std::uint32_t _PeriodicFlushCounter;
            bool _IsFlushTimerActive;
            bool _RestartPeriodicFlushTimer;

            KTimer::SPtr _FlushTimer;
            std::atomic<std::int32_t> _PeriodicFlushInProgress;
            std::atomic<std::int32_t> _PeriodicFlushOnCompletion;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr _PeriodicFlushContext;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr _CloseFlushContext;

            std::mutex _ListLock;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* _CurrentlyExecuting;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* _LastExecuting;
            KNodeList<AsyncAppendOrFlushContext> _WaitingCoalescingWrites;
            bool _IsClosing;

            AsyncFlushingRecordsContext::SPtr _FlushingRecordsContext;
            AsyncFlushAllRecordsForClose::SPtr _FlushAllRecordsForClose;

            std::uint32_t _MaxCoreLoggerRecordSize;

            KAsyncEvent _AlwaysSetEvent;
            std::mutex _FRListLock;
            std::uint32_t _FailedFlushingRecordCount;
            KNodeList<AsyncFlushingRecordsContext> _FlushingRecords;
            KAsyncEvent _FlushingRecordsFlushed;
            KNodeList<AsyncAppendOrFlushContext> _IndependentWrites;

            //
            // Currently coalescing record
            //
            LLRecordObject _LLDestination;
            KBuffer::SPtr _MetadataBufferX;
            KIoBuffer::SPtr _IoBufferX;
            std::uint32_t _ReservedMetadataSize;
            std::uint32_t _MetadataBufferSize;
            std::uint32_t _OffsetToDataLocation;
            std::uint64_t _ReserveToUse;
        };

        ktl::StatusCode CreateCoalesceRecords(
            /* [out] */ CoalesceRecords::SPtr& Context,
            /* [in] */ std::uint32_t IoBufferSize,
            /* [in] */ std::uint32_t MetadataBufferSize,
            /* [in] */ std::uint32_t ReservedMetadataSize
            );

    public:
        inline CoalesceRecords::SPtr GetCoalesceRecords() { return _CoalesceRecords; };

        class AsyncWriteContextOverlay;
    public:
        //
        // AsyncDestagingWriteContextOverlay is the class that provides
        // the destaging implementation for streams
        //
        class AsyncDestagingWriteContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncDestagingWriteContextOverlay>(AsyncDestagingWriteContextOverlay*);
                AsyncDestagingWriteContextOverlay();
                ~AsyncDestagingWriteContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncDestagingWriteContextOverlay>;
                using CSPtr = KSharedPtr<AsyncDestagingWriteContextOverlay const>;

                friend OverlayStream;
                friend OverlayLog;

                static ktl::StatusCode Create(
                    /* [out] */ AsyncDestagingWriteContextOverlay::SPtr& Context,
                    /* [in] */ KAllocator& Allocator,
                    /* [in] */ std::uint32_t AllocationTag,
                    /* [in] */ KActivityId ActivityId
                    );

                AsyncDestagingWriteContextOverlay(
                    /* [in] */ OverlayStream& OStream,
                    /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator,
                    /* [in] */ RvdLogStream& SharedLogStream,
                    /* [in] */ RvdLog& DedicatedLogContainer,
                    /* [in] */ RvdLogStream& DedicatedLogStream
                    );

                static std::int32_t
                Comparator(AsyncDestagingWriteContextOverlay& Left, AsyncDestagingWriteContextOverlay& Right) {
                    // -1 if Left < Right
                    // +1 if Left > Right
                    //  0 if Left == Right

                    //
                    // First order key is the ASN and second order key is version
                    //
                    if (Left._RecordAsn < Right._RecordAsn)
                    {
                        return(-1);
                    } else if (Left._RecordAsn > Right._RecordAsn) {
                        return(+1);
                    } else if (Left._Version < Right._Version) {
                        return(-1);
                    } else if (Left._Version > Right._Version) {
                        return(+1);
                    }

                    return(0);
                };

                //
                // Accessors
                //
                inline const KActivityId GetActivityId()
                {
                    return(_OverlayStream->GetActivityId());
                }

                void SetOrResetTruncateOnCompletion(/* [in] */ bool DoTruncate)
                {
                    _TruncateOnDedicatedCompletion = DoTruncate;
                }

                inline RvdLogAsn GetRecordAsn()
                {
                    return(_RecordAsn);
                }

                inline void SetRecordAsn(/* [in] */ RvdLogAsn RecordAsn)
                {
                    _RecordAsn = RecordAsn;
                }

                void SetDedicatedCoalescedEvent()
                {
                    _DedicatedCoalescedEvent.SetEvent();
                }

                void
                StartReservedWrite(
                    /* [in] */ std::uint64_t ReserveToUse,
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in] */ bool ForceFlush,
                    /* [in] */ AsyncWriteContextOverlay& ParentAsyncContext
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
                void OnStartContinue();

                void OnStartAllocateBuffer();

                void DedicatedWriteCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DedicatedFlushCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void SharedWriteCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void SharedWriteCompletion2(
                    /* [in] */ ktl::StatusCode Status
                    );

                void SharedWriteCompletionAfterEventSet(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void ProcessWriteCompletion(
                    /* [in] */ bool SharedWriteCompleted,
                    /* [in] */ ktl::StatusCode Status
                    );

                void
                ReservationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                AllocateKIoBufferCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                ReservationCompletionWorker(
                    /* [in] */ ktl::StatusCode Status
                    );

                void
                DedicatedTimerWaitCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                SharedTimerWaitCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void
                SharedLogFullTimerWaitCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                bool
                ShouldSendToSharedStream(
                    );

                std::uint64_t
                NumberBytesForWrite()
                {
                    return( (_SharedIoBuffer ? _SharedIoBuffer->QuerySize() : 0) +
                            (_MetaDataBuffer ? _MetaDataBuffer->QuerySize() : 0) );
                }

                std::uint32_t GetDataSize()
                {
                    return(_DataSize);
                }

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;
                ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;
                CoalesceRecords::SPtr _CoalesceRecords;
                RvdLogStream::SPtr _SharedLogStream;
                RvdLog::SPtr _DedicatedLogContainer;
                RvdLogStream::SPtr _DedicatedLogStream;
                std::mutex _ThisLock;
                KInstrumentedOperation _ContainerOperation;

                //
                // Parameters to api
                //
                std::uint64_t _ReserveToUse;
                RvdLogAsn _RecordAsn;
                std::uint64_t _Version;
                KBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _SharedIoBuffer;
                KIoBuffer::SPtr _DedicatedIoBuffer;
                bool _ForceFlush;

                //
                // Members needed for functionality (reused)
                //
                RvdLogStream::AsyncWriteContext::SPtr _DedicatedWrite;
                RvdLogStream::AsyncWriteContext::SPtr _SharedWrite;
                std::atomic<std::int32_t> _CompletedToCaller;
                std::atomic<std::int32_t> _AsyncsOutstanding;
                ktl::StatusCode _DedicatedCompletionStatus;
                KSharedPtr<AsyncWriteContextOverlay> _CallerAsync;
                KTimer::SPtr _SharedLogFullTimer;
                static constexpr std::uint32_t _SharedLogFullRetryTimerInMs = 3 * 1000;
                std::uint32_t _SharedLogFullRetries;

                KTableEntry _DedicatedTableEntry;
                KTableEntry _SharedTableEntry;

                KtlLogAsn _LogicalLogTailOffset;
                bool _RequestRefAcquired;
                RvdLogStream::AsyncReservationContext::SPtr _DedicatedReservation;
                bool _IsTruncateTailWrite;
                bool _IsMarkedEndOfRecord;
                std::uint64_t _TotalNumberBytesToWrite;
                std::uint32_t _IoBufferSize;

                KListEntry _ThrottleListEntry;
                ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr _AllocateKIoBuffer;
                KIoBuffer::SPtr _CoalesceIoBuffer;

#if DBG
                KTimer::SPtr _SharedTimer;
                KTimer::SPtr _DedicatedTimer;
#endif
                bool _SendToShared;
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr _AppendFlushContext;

                std::uint32_t _DataSize;

                RvdLogAsn _TruncationPendingAsn;

                ktl::StatusCode _SharedCompletionStatus;
                KAsyncEvent _DedicatedCoalescedEvent;
                KAsyncEvent::WaitContext::SPtr _DedicatedCoalescedWaitContext;
                bool _TruncateOnDedicatedCompletion;
        };

        ktl::StatusCode
        CreateAsyncDestagingWriteContext(/* [out] */ AsyncDestagingWriteContextOverlay::SPtr& Context);

        ktl::StatusCode
        CreateAsyncDestagingWriteContextObject(/* [out] */ AsyncDestagingWriteContextOverlay::SPtr& Context);

        void UnthrottleWritesIfPossible(
            /* [in] */ bool ReleaseOne
            );

        bool ThrottleWriteIfNeeded(
            /* [in] */ OverlayStream::AsyncDestagingWriteContextOverlay& DestagingWriteContext
            );

        ktl::StatusCode
        AddDestagingWrite(
            /* [in] */ KNodeTable<AsyncDestagingWriteContextOverlay>* WriteTable,
            /* [in] */ AsyncDestagingWriteContextOverlay& DestagingWrite
        );

        ktl::StatusCode
        RemoveDestagingWrite(
            /* [in] */ KNodeTable<AsyncDestagingWriteContextOverlay>* WriteTable,
            /* [in] */ AsyncDestagingWriteContextOverlay& DestagingWrite
        );

        RvdLogAsn
        SetTruncationPending(
            /* [in] */ KNodeTable<AsyncDestagingWriteContextOverlay>& WriteTable,
            /* [in] */ RvdLogAsn TruncationPendingAsn
        );

        RvdLogAsn
        GetLowestDestagingWriteAsn(
            /* [in] */ KNodeTable<AsyncDestagingWriteContextOverlay>& WriteTable
        );

        bool
        IsAsnInDestagingList(
            /* [in] */ KNodeTable<AsyncDestagingWriteContextOverlay>& WriteTable,
            /* [in] */ RvdLogAsn Asn
            );

        void FreeKIoBuffer(
            /* [in] */ KActivityId ActivityId,
            /* [in] */ std::uint32_t Size);

        inline KNodeTable<AsyncDestagingWriteContextOverlay>* GetOutstandingDedicatedWriteTable()
        {
            return &_OutstandingDedicatedWriteTable.value();
        }

        inline KNodeTable<AsyncDestagingWriteContextOverlay>* GetOutstandingSharedWriteTable()
        {
            return &_OutstandingSharedWriteTable.value();
        }

    public:
        class AsyncWriteContextOverlay : public AsyncWriteContext
        {
            private:
                friend void ::_delete<AsyncWriteContextOverlay>(AsyncWriteContextOverlay*);
                AsyncWriteContextOverlay();
                ~AsyncWriteContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncWriteContextOverlay>;
                using CSPtr = KSharedPtr<AsyncWriteContextOverlay const>;

                AsyncWriteContextOverlay(
                    /* [in] */ OverlayStream& OStream
                    );

                void
                StartWrite(
                    /* [in] */ bool LowPriorityIO,
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartWrite(
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    /* [in] */ std::uint64_t ReserveToUse,
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    /* [in] */ std::uint64_t ReserveToUse,
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [out] */ std::uint64_t& LogSize,
                    /* [out] */ std::uint64_t& LogSpaceRemaining,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    /* [in] */ bool LowPriorityIO,
                    /* [in] */ std::uint64_t ReserveToUse,
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    /* [in] */ std::uint64_t ReserveToUse,
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ std::uint64_t Version,
                    /* [in] */ const KBuffer::SPtr& MetaDataBuffer,
                    /* [in] */ const KIoBuffer::SPtr& IoBuffer,
                    /* [in] */ bool ForceFlush,
                    /* [out][optional] */ bool * const SendToShared,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                CompleteRequest(
                    /* [in] */ ktl::StatusCode Status
                );

                inline void SetSendToShared(
                    /* [in] */ bool SendToShared
                )
                {
                    if (_SendToShared)
                    {
                        *_SendToShared = SendToShared;
                    }
                }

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
                enum { Initial, WriteToDestaging, Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Parameters to api
                //
                std::uint64_t _ReserveToUse;
                RvdLogAsn _RecordAsn;
                std::uint64_t _Version;
                KBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                bool* _SendToShared;
                bool _ForceFlush;
                std::uint64_t* _LogSize;
                std::uint64_t* _LogSpaceRemaining;

                //
                // Members needed for functionality (reused)
                //
                OverlayStream::AsyncDestagingWriteContextOverlay::SPtr _DestagingWrite;
                bool _RequestRefAcquired;
        };

        ktl::StatusCode
        CreateAsyncWriteContext(/* [out] */ AsyncWriteContext::SPtr& Context) override ;

        class AsyncReadContextOverlay : public AsyncReadContext
        {
            private:
                friend void ::_delete<AsyncReadContextOverlay>(AsyncReadContextOverlay*);
                AsyncReadContextOverlay();
                ~AsyncReadContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncReadContextOverlay>;
                using CSPtr = KSharedPtr<AsyncReadContextOverlay const>;

                AsyncReadContextOverlay(
                    /* [in] */ OverlayStream& OStream,
                    /* [in][optional] */ OverlayStream::CoalesceRecords* CoalesceRecords,
                    /* [in] */ RvdLogStream& SharedLogStream,
                    /* [in] */ RvdLog& DedicatedLogContainer,
                    /* [in] */ RvdLogStream& DedicatedLogStream
                    );

                void
                StartRead(
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ KBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartRead(
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
                    /* [out][optional] */ RvdLogAsn* const ActualRecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ KBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartRead(
                    /* [in] */ RvdLogAsn RecordAsn,
                    /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
                    /* [out][optional] */ RvdLogAsn* const ActualRecordAsn,
                    /* [out][optional] */ std::uint64_t* const Version,
                    /* [out] */ KBuffer::SPtr& MetaDataBuffer,
                    /* [out] */ KIoBuffer::SPtr& IoBuffer,
                    /* [out][optional] */ bool* const ReadFromDedicated,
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
                ktl::StatusCode
                DetermineRecordLocation(
                    /* [out] */ bool& ReadFromDedicated,
                    /* [out] */ RvdLogAsn& AsnToRead,
                    /* [out] */ RvdLogStream::AsyncReadContext::ReadType& ReadType
                    );

                ktl::StatusCode TrimLogicalLogRecord(
                    /* [out] */ std::uint64_t& RecordStreamOffset,
                    /* [out] */ std::uint32_t& RecordFullDataSize,
                    /* [out] */ std::uint32_t& RecordTrimmedDataSize
                    );

                enum { Initial, ReadFromShared, ReadFromDedicated,
                       InitialCoalesce, ReadFromCoalesceBuffersExactContaining, ReadFromCoalesceDedicatedExactContaining,
                       VerifyRecord } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;
                OverlayStream::CoalesceRecords::SPtr _CoalesceRecords;
                RvdLogStream::SPtr  _SharedLogStream;
                RvdLog::SPtr _DedicatedLogContainer;
                RvdLogStream::SPtr  _DedicatedLogStream;

                //
                // Parameters to api
                //
                RvdLogAsn _RecordAsn;
                RvdLogStream::AsyncReadContext::ReadType _ReadType;
                RvdLogAsn* _ActualRecordAsnPtr;
                std::uint64_t* _VersionPtr;
                RvdLogAsn _ActualRecordAsnLocal;
                std::uint64_t _VersionLocal;
                KBuffer::SPtr* _MetaDataBuffer;
                KIoBuffer::SPtr* _IoBuffer;
                bool* _ReadFromDedicated;

                //
                // Members needed for functionality (reused)
                //
                RvdLogAsn _AsnToRead;
                RvdLogStream::AsyncReadContext::SPtr _DedicatedRead;
                RvdLogStream::AsyncReadContext::SPtr _SharedRead;
                std::uint64_t _LogicalLogTailOffset;
                bool _RequestRefAcquired;

                CoalesceRecords::AsyncReadContextCoalesce::SPtr _CoalesceRead;

                //
                // Number of times a read will be retried in case a
                // race condition causes a read error
                //
                const static std::uint32_t _TryAgainRetries = 3;
                std::uint32_t _TryAgainCounter;
        };

        ktl::StatusCode
        CreateAsyncReadContext(/* [out] */ AsyncReadContext::SPtr& Context) override ;

        class AsyncMultiRecordReadContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncMultiRecordReadContextOverlay>(AsyncMultiRecordReadContextOverlay*);
                AsyncMultiRecordReadContextOverlay();
                ~AsyncMultiRecordReadContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncMultiRecordReadContextOverlay>;
                using CSPtr = KSharedPtr<AsyncMultiRecordReadContextOverlay const>;

            AsyncMultiRecordReadContextOverlay(
                /* [in] */ OverlayStream& OStream,
                /* [in] */ RvdLog& DedicatedLogContainer
                );

            void
                StartRead(
                /* [in] */ RvdLogAsn RecordAsn,
                /* [in][out] */ KIoBuffer& MetaDataBuffer,
                /* [in][out] */ KIoBuffer& IoBuffer,
                /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

        protected:
            void
                OnStart(
                ) override;

            void
                OnReuse(
                ) override;

            void
                OnCompleted(
                ) override;

            void
                OnCancel(
                ) override;

        private:
            enum { Initial, ReadFirstRecord, ReadSubsequentRecords, Completed } _State;

            void FSMContinue(
                /* [in] */ ktl::StatusCode Status
                );

            void OperationCompletion(
                /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                /* [in] */ KAsyncContextBase& Async
                );

        ktl::StatusCode
        VerifyRecordAndGatherStreamBlock(
            /* [in] */ KIoBuffer& IoBuffer,
            /* [in] */ KBuffer& MetadataBuffer,
            /* [out] */ KLogicalLogInformation::MetadataBlockHeader*& RecordMetadataHeader,
            /* [out] */ KLogicalLogInformation::StreamBlockHeader*& RecordStreamBlockHeader,
            /* [out] */ std::uint32_t& DataSizeInRecord,
            /* [out] */ std::uint32_t& DataOffsetInRecordMetadata
            );

        private:
            //
            // General members
            //
            static constexpr std::uint32_t _MinimumFirstReadCompleteSize = ((128 * 1024) - 0x110);   // TODO: Pick a number
            OverlayStream::SPtr _OverlayStream;
            RvdLog::SPtr _DedicatedLogContainer;

            //
            // Parameters to api
            //
            RvdLogAsn _RecordAsn;
            KIoBuffer::SPtr _MetadataBuffer;
            KIoBuffer::SPtr _IoBuffer;

            //
            // Members needed for functionality (reused)
            //
            KLogicalLogInformation::StreamBlockHeader* _StreamBlockHeader;
            std::byte* _MetadataBufferPtr;
            std::uint32_t _MetadataBufferSizeLeft;
            std::uint32_t _OffsetToDataLocation;
            std::byte* _IoBufferPtr;
            std::uint32_t _IoBufferSizeLeft;
            std::uint32_t _TotalSize;

            OverlayStreamBase::AsyncReadContext::SPtr _UnderlyingRead;
            KBuffer::SPtr _RecordMetadataBuffer;
            KIoBuffer::SPtr _RecordIoBuffer;
            RvdLogAsn _ActualRecordAsn;
            std::uint64_t _ActualRecordVersion;
            RvdLogAsn _NextRecordAsn;

            bool _RequestRefAcquired;
        };

        ktl::StatusCode
        CreateAsyncMultiRecordReadContextOverlay(/* [out] */ AsyncMultiRecordReadContextOverlay::SPtr& Context);

        ktl::StatusCode
        QueryRecordAndVerifyCompleted(
            /* [in] */ bool ForSharedLog,
            /* [in][out] */ RvdLogAsn& RecordAsn,
            /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
            /* [out][optional] */ std::uint64_t* const Version,
            /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
            /* [out][optional] */ std::uint32_t* const IoBufferSize,
            /* [out][optional] */ std::uint64_t* const DebugInfo1);

        ktl::StatusCode
        QueryRecord(
            /* [in] */ RvdLogAsn RecordAsn,
            /* [out][optional] */ std::uint64_t* const Version,
            /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
            /* [out][optional] */ std::uint32_t* const IoBufferSize = nullptr,
            /* [out][optional] */ std::uint64_t* const DebugInfo1 = nullptr) override;

        ktl::StatusCode
        QueryRecord(
            /* [in][out] */ RvdLogAsn& RecordAsn,
            /* [in] */ RvdLogStream::AsyncReadContext::ReadType Type,
            /* [out][optional] */ std::uint64_t* const Version,
            /* [out][optional] */ RvdLogStream::RecordDisposition* const Disposition,
            /* [out][optional] */ std::uint32_t* const IoBufferSize = nullptr,
            /* [out][optional] */ std::uint64_t* const DebugInfo1 = nullptr) override;

        ktl::StatusCode
        QueryRecords(
            /* [in] */ RvdLogAsn LowestAsn,
            /* [in] */ RvdLogAsn HighestAsn,
            /* [in] */ KArray<RvdLogStream::RecordMetadata>& ResultsArray) override ;

        ktl::StatusCode
        DeleteRecord(
            /* [in] */ RvdLogAsn RecordAsn,
            /* [in] */ std::uint64_t Version) override;

        void
        TruncateSharedStreamIfPossible(
            /* [in] */ RvdLogAsn DesiredTruncationPoint,
            /* [in] */ std::uint64_t Version
            );

        void
        Truncate(/* [in] */ RvdLogAsn TruncationPoint, /* [in] */ RvdLogAsn PreferredTruncationPoint) override;

        void
        TruncateBelowVersion(/* [in] */ RvdLogAsn TruncationPoint, /* [in] */ std::uint64_t Version) override;

        class AsyncReservationContextOverlay : public AsyncReservationContext
        {
            private:
                friend void ::_delete<AsyncReservationContextOverlay>(AsyncReservationContextOverlay*);
                AsyncReservationContextOverlay();
                ~AsyncReservationContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncReservationContextOverlay>;
                using CSPtr = KSharedPtr<AsyncReservationContextOverlay const>;

                AsyncReservationContextOverlay(
                    /* [in] */ OverlayStream& OStream
                    );

                void
                StartUpdateReservation(
                    /* [in] */ std::int64_t Delta,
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
                enum { Initial, ReserveFromDedicated, Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Parameters to api
                //
                std::int64_t _Delta;

                //
                // Members needed for functionality (reused)
                //
                RvdLogStream::AsyncReservationContext::SPtr _DedicatedReservation;
                bool _RequestRefAcquired;
        };

        ktl::StatusCode
        CreateUpdateReservationContext(/* [out] */ AsyncReservationContext::SPtr& Context) override ;

    private:
        //
        // Configuration
        //
        OverlayGlobalContext::SPtr _GlobalContext;

        RvdLogManager::SPtr _BaseLogManager;
        RvdLog::SPtr _BaseSharedLog;

        KGuid _DiskId;
        KString::CSPtr _Path;
        std::uint32_t _MaxRecordSize;
        std::int64_t _StreamSize;
        std::uint32_t _StreamMetadataSize;

        std::uint32_t _PeriodicFlushTimeInSec;
        std::uint32_t _PeriodicTimerIntervalInSec;

        std::uint32_t _PeriodicTimerTestDelayInSec;

        bool _IsStreamForLogicalLog;
        KtlLogAsn _LogicalLogTailOffset;
        std::uint64_t _LogicalLogLastVersion;

        RvdLogStreamType _LogStreamType;
        KtlLogStreamId _StreamId;
        KtlLogContainerId _DedicatedContainerId;

        KSharedPtr<OverlayLog> _OverlayLog;

        ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;

        //
        // This is a list of KtlLogStreamKernel objects exposed for
        // this stream
        //
        KNodeListShared<KtlLogStreamKernel> _StreamUsers;

        std::mutex _StreamUsersLock;

        //
        // Pointers to underlying core logger objects
        //
        RvdLogStream::SPtr _SharedLogStream;

        RvdLog::SPtr _DedicatedLogContainer;
        RvdLogStream::SPtr _DedicatedLogStream;

        KAsyncEvent _DedicatedLogShutdownEvent;
        KAsyncEvent::WaitContext::SPtr _DedicatedLogShutdownWait;

        std::atomic<std::int64_t> _ApplicationBytesWritten{0};
        std::atomic<std::int64_t> _SharedBytesWritten{0};
        std::atomic<std::int64_t> _DedicatedBytesWritten{0};

        //
        // Write processor values
        //
        bool _IsNextRecordFirstWrite;
#if DBG
        std::uint32_t _SharedTimerDelay;
        std::uint32_t _DedicatedTimerDelay;
#endif
        std::uint32_t _SharedMaximumRecordSize;
        KtlLogAsn _SharedTruncationAsn;
        std::uint64_t _SharedTruncationVersion;

        ktl::StatusCode _FailureStatus;
        bool _WriteOnlyToDedicated;
        bool _DisableCoalescing;

        ktl::StatusCode _LastSharedLogStatus;

        CoalesceRecords::SPtr _CoalesceRecords;

        std::mutex _SharedTruncationValuesLock;

        std::mutex _Lock;
        std::optional<KNodeTable<AsyncDestagingWriteContextOverlay>> _OutstandingDedicatedWriteTable;
        std::optional<KNodeTable<AsyncDestagingWriteContextOverlay>> _OutstandingSharedWriteTable;
        AsyncDestagingWriteContextOverlay::SPtr _WriteTableLookupKey;

        // Throttling
        std::int32_t _StreamAllocation;
        std::int64_t _SharedLogQuota;
        std::atomic<std::int64_t> _DedicatedWriteBytesOutstanding;
        std::int64_t _DedicatedWriteBytesOutstandingThreshold;   // TODO: Make configurable

        KNodeList<AsyncDestagingWriteContextOverlay> _ThrottledWritesList;
        std::mutex _ThrottleWriteLock;
        std::uint32_t _ThrottledAllocatorBytes;

        KAsyncEvent _SharedTruncationEvent;

        //
        // Open work
        //
        RvdLogManager::AsyncOpenLog::SPtr _OpenDedicatedLog;
        RvdLog::AsyncOpenLogStreamContext::SPtr _OpenStream;
        RvdLog::AsyncDeleteLogStreamContext::SPtr _DeleteStream;
        AsyncCopySharedToDedicatedContext::SPtr _CopySharedToDedicated;
        AsyncCopySharedToBackupContext::SPtr _CopySharedToBackup;
        ktl::StatusCode _FinalStatus;

        RvdLogStream::AsyncReadContext::SPtr _TailReadContext;
        KBuffer::SPtr _TailMetadataBuffer;
        KIoBuffer::SPtr _TailIoBuffer;

        RvdLogStream::AsyncReadContext::SPtr _LastReadContext;
        KBuffer::SPtr _LastMetadataBuffer;
        KIoBuffer::SPtr _LastIoBuffer;
        std::uint64_t _LastVersion;
        RvdLogAsn _LastDedicatedAsn;
        RvdLogAsn _FirstSharedAsn;

        KLogicalLogInformation::StreamBlockHeader _RecoveredLogicalLogHeader{};
        bool _GateAcquired;
        KSharedPtr<LogStreamOpenGateContext> _OpenGateContext;
};

export class OverlayLog;
export class OverlayLogFreeService;

export class OverlayStreamFreeService : public ServiceWrapper
{
    private:
        friend void ::_delete<OverlayStreamFreeService>(OverlayStreamFreeService*);
        OverlayStreamFreeService();
        ~OverlayStreamFreeService() override;

    public:
        using SPtr = KSharedPtr<OverlayStreamFreeService>;
        using CSPtr = KSharedPtr<OverlayStreamFreeService const>;

        OverlayStreamFreeService(
            /* [in] */ KtlLogStreamId& StreamId,
            /* [in] */ KGuid DiskId,
            /* [in][optional] */ KString const * const Path,
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [in] */ std::int64_t StreamSize,
            /* [in] */ std::uint32_t StreamMetadataSize
            );

        bool IsOpened()
        {
            return(GetObjectState() == ServiceWrapper::Opened);
        }

        static std::int32_t CompareRoutine(
            /* [in] */ KtlLogStreamId Left,
            /* [in] */ KtlLogStreamId Right
            )
        {
            return ktl::log::compare_ids(Left.Get(), Right.Get());
        }

        //
        // These manage the ref count for the number of times users are
        // referencing this while on the global list of streams.
        //
        void
        IncrementOnListCount(
            );

        bool
        DecrementOnListCount(
            );

        //
        // Accessors
        //
        inline KtlLogStreamId GetStreamId()
        {
            return(_StreamId);
        }

        inline KString::CSPtr GetPath()
        {
            return(_Path);
        }

        inline KGuid GetDiskId()
        {
            return(_DiskId);
        }

        inline OverlayStream::SPtr GetOverlayStream()
        {
            OverlayStream::SPtr os = std::move(down_cast<OverlayStream>(GetUnderlyingService()));
            return(os);
        }

        inline void SetLCMBEntryIndex(std::uint32_t Index)
        {
            ktl::Invariant(_LCMBEntryIndex == (std::uint32_t)-1, "_LCMBEntryIndex == (std::uint32_t)-1");
            ktl::Invariant(Index != (std::uint32_t)-1, "Index != (std::uint32_t)-1");
            _LCMBEntryIndex = Index;
        }

        inline std::uint32_t GetLCMBEntryIndex()
        {
            return(_LCMBEntryIndex);
        }

        inline void SetStreamConfiguration(
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [in] */ std::int64_t StreamSize,
            /* [in] */ std::uint32_t StreamMetadataSize
        )
        {
            _MaxRecordSize = MaxRecordSize;
            _StreamSize = StreamSize;
            _StreamMetadataSize = StreamMetadataSize;
        }

        inline std::uint32_t GetMaxRecordSize()
        {
            ktl::Invariant(_MaxRecordSize != (std::uint32_t)-1, "_MaxRecordSize != (std::uint32_t)-1");

            return(_MaxRecordSize);
        }

        inline std::int64_t GetStreamSize()
        {
            ktl::Invariant(_StreamSize != (std::uint32_t)-1, "_StreamSize != (std::uint32_t)-1");

            return(_StreamSize);
        }

        inline std::uint32_t GetStreamMetadataSize()
        {
            ktl::Invariant(_StreamMetadataSize != (std::uint32_t)-1, "_StreamMetadataSize != (std::uint32_t)-1");

            return(_StreamMetadataSize);
        }

        inline void SetSharedQuota(
            /* [in] */ std::int64_t Quota
            )
        {
            _SharedLogQuota = Quota;
        }

        inline std::int64_t GetSharedQuota(
            )
        {
            return(_SharedLogQuota);
        }

    private:
    //
    // Create, Delete stream asyncs
    //
        //
        // This async is used to initialize a new container and
        // metadata info file
        //
        class AsyncInitializeStreamContext : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncInitializeStreamContext>(AsyncInitializeStreamContext*);
                AsyncInitializeStreamContext();
                ~AsyncInitializeStreamContext() override;

            public:
                using SPtr = KSharedPtr<AsyncInitializeStreamContext>;
                using CSPtr = KSharedPtr<AsyncInitializeStreamContext const>;

                friend OverlayStreamFreeService;

                AsyncInitializeStreamContext(
                    /* [in] */ OverlayStreamFreeService& OS
                );

                KActivityId GetActivityId()
                {
                    return((KActivityId)_StreamId.Get().Data1);
                }

            private:
                void
                StartInitializeStream(
                    /* [in] */ RvdLogManager& LogManager,
                    /* [in] */ RvdLog& SharedLog,
                    /* [in] */ SharedLCMBInfoAccess& LCMBInfo,
                    /* [in] */ KGuid& DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ const RvdLogStreamType LogStreamType,
                    /* [in] */ KtlLogStreamId& StreamId,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [in] */ std::int64_t StreamSize,
                    /* [in] */ std::uint32_t StreamMetadataSize,
                    /* [in][optional] */ KString const * const Alias,
                    /* [in] */ std::uint32_t Flags,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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

                std::uint64_t DedicatedContainerSizeFudgeFactor(
                    /* [in] */ std::uint64_t BaseSize
                    )
                {
                    return(BaseSize / 4);    // TODO: we need to make this more intelligent
                }

                enum { Initial,
                       AllocateResources, UpdateSharedMetadata, CreateSharedStream,
                       CreateDedicatedContainer, CreatedDedicatedMetadata, CreateDedicatedStream, MarkStreamCreated,
                       WaitForDedicatedContainerClose,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStreamFreeService::SPtr _OS;

                //
                // Parameters to api
                //
                RvdLogManager::SPtr _LogManager;
                RvdLog::SPtr _SharedLog;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                KGuid _DiskId;
                KtlLogStreamId _StreamId;
                KtlLogContainerId _ContainerId;
                std::uint32_t _MaxRecordSize;
                std::int64_t _StreamSize;
                std::uint32_t _StreamMetadataSize;
                KString::CSPtr _Alias;
                KString::CSPtr _Path;
                RvdLogStreamType _LogStreamType;
                std::uint32_t _Flags;

                //
                // Members needed for functionality
                //
                RvdLogManager::AsyncCreateLog::SPtr _CreateLogContext;
                RvdLog::AsyncCreateLogStreamContext::SPtr _CreateStreamContext;
                SharedLCMBInfoAccess::AsyncUpdateEntryContext::SPtr _UpdateEntryContext;
                SharedLCMBInfoAccess::AsyncAddEntryContext::SPtr _AddEntryContext;
                DedicatedLCMBInfoAccess::SPtr _DedMBInfo;

                RvdLogStream::SPtr _SharedLogStream;
                RvdLog::SPtr _DedicatedLogContainer;
                RvdLogStream::SPtr _DedicatedLogStream;

                std::uint32_t _LCMBEntryIndex;

                KAsyncEvent _DedicatedLogShutdownEvent;
                KAsyncEvent::WaitContext::SPtr _DedicatedLogShutdownWait;
        };

        ktl::StatusCode
        CreateAsyncInitializeStreamContext(
            /* [out] */ AsyncInitializeStreamContext::SPtr& Context
            );

    public:

        //
        // This async is used to delete a Stream and
        // metadata info file
        //
        class AsyncDeleteStreamContext : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncDeleteStreamContext>(AsyncDeleteStreamContext*);
                AsyncDeleteStreamContext();
                ~AsyncDeleteStreamContext() override;

            public:
                using SPtr = KSharedPtr<AsyncDeleteStreamContext>;
                using CSPtr = KSharedPtr<AsyncDeleteStreamContext const>;

                friend OverlayStreamFreeService;

                AsyncDeleteStreamContext(
                    /* [in] */ OverlayStreamFreeService& OS
                );

                void
                StartDeleteStream(
                    /* [in] */ RvdLogManager& LogManager,
                    /* [in][optional] */ RvdLog* const SharedLog,
                    /* [in][optional] */ SharedLCMBInfoAccess* const LCMBInfo,
                    /* [in] */ KGuid& DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ KtlLogStreamId& StreamId,
                    /* [in] */ std::uint32_t LCMBEntryIndex,
                    /* [in] */ std::uint32_t StreamMetadataSize,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
                enum { Initial,
                       AllocateResources, UpdateSharedMetadata1, DeleteDedMBInfo, DeleteDedicatedContainer,
                       DeleteSharedStream, UpdateSharedMetadata2,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //

                //
                // Parameters to api
                //
                RvdLogManager::SPtr _LogManager;
                RvdLog::SPtr _SharedLog;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                KGuid _DiskId;
                KString::CSPtr _Path;
                KtlLogStreamId _StreamId;
                KtlLogContainerId _ContainerId;
                std::uint32_t _LCMBEntryIndex;
                std::uint32_t _StreamMetadataSize;

                //
                // Members needed for functionality
                //
                RvdLogManager::AsyncDeleteLog::SPtr _DeleteLogContext;
                RvdLog::AsyncDeleteLogStreamContext::SPtr _DeleteStreamContext;
                DedicatedLCMBInfoAccess::SPtr _DedMBInfo;
                SharedLCMBInfoAccess::AsyncUpdateEntryContext::SPtr _UpdateEntryContext;
        };

        static ktl::StatusCode
        CreateAsyncDeleteStreamContext(
            /* [out] */ AsyncDeleteStreamContext::SPtr& Context,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
            );

    private:
    //
    // Free Service mangement definitions
    //
        void
        OpenToCloseTransitionCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        ktl::StatusCode
        OpenToCloseTransitionWorker(
            /* [in] */ ktl::StatusCode Status,
            /* [in] */ ServiceWrapper::Operation& Op,
            /* [in] */ KAsyncServiceBase::CloseCompletionCallback CloseCompletion
            ) override;

        void
        OperationCreateCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        OnOperationCreate(
            /* [in] */ ServiceWrapper::Operation& Op
            ) override;

        void
        OperationDeleteCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        OnOperationDelete(
            /* [in] */ ServiceWrapper::Operation& Op
            ) override;

    public:
        ktl::StatusCode CreateSyncWaitContext(
            /* [out] */ KAsyncEvent::WaitContext::SPtr& WaitContext
            );

        void ResetSyncEvent(
            );

        class OperationCreate : public ServiceWrapper::Operation
        {
            private:
                friend void ::_delete<OperationCreate>(OperationCreate*);
                OperationCreate();
                ~OperationCreate() override;

            public:
                using SPtr = KSharedPtr<OperationCreate>;
                using CSPtr = KSharedPtr<OperationCreate const>;

                friend OverlayStreamFreeService;

                OperationCreate(
                    /* [in] */ OverlayStreamFreeService& OS,
                    /* [in] */ RvdLogManager& BaseLogManager,
                    /* [in] */ RvdLog& BaseSharedLog,
                    /* [in] */ KGuid& DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in][optional] */ KString const * const Alias,
                    /* [in] */ std::uint32_t Flags,
                    /* [in] */ const RvdLogStreamType LogStreamType,
                    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
                );

            private:
                AsyncInitializeStreamContext::SPtr _InitializeStreamContext;
                RvdLogManager::SPtr _BaseLogManager;
                RvdLog::SPtr _BaseSharedLog;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                KtlLogContainerId _ContainerId;
                KString::CSPtr _Alias;
                std::uint32_t _Flags;
                KGuid _DiskId;
                KString::CSPtr _Path;
                RvdLogStreamType _LogStreamType;
        };

        class OperationOpen : public ServiceWrapper::Operation
        {
            private:
                friend void ::_delete<OperationOpen>(OperationOpen*);
                OperationOpen();
                ~OperationOpen() override;

            public:
                using SPtr = KSharedPtr<OperationOpen>;
                using CSPtr = KSharedPtr<OperationOpen const>;

                friend OverlayStreamFreeService;

                OperationOpen(
                    /* [in] */ OverlayStreamFreeService& OS,
                    /* [in] */ OverlayLog& OverlayLog,
                    /* [in] */ RvdLogManager& BaseLogManager,
                    /* [in] */ RvdLog& BaseSharedLog,
                    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
                );

                KSharedPtr<OverlayLog> GetOverlayLog()
                {
                    return(_OverlayLog);
                }

                RvdLogManager::SPtr GetBaseLogManager()
                {
                    return(_BaseLogManager);
                }

                RvdLog::SPtr GetBaseSharedLog()
                {
                    return(_BaseSharedLog);
                }

                SharedLCMBInfoAccess::SPtr GetLCMBInfo()
                {
                    return(_LCMBInfo);
                }

            private:
                KSharedPtr<OverlayLog> _OverlayLog;
                RvdLogManager::SPtr _BaseLogManager;
                RvdLog::SPtr _BaseSharedLog;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                KtlLogContainerId _ContainerId;
        };

        class OperationDelete : public ServiceWrapper::Operation
        {
            private:
                friend void ::_delete<OperationDelete>(OperationDelete*);
                OperationDelete();
                ~OperationDelete() override;

            public:
                using SPtr = KSharedPtr<OperationDelete>;
                using CSPtr = KSharedPtr<OperationDelete const>;

                friend OverlayStreamFreeService;

                OperationDelete(
                    /* [in] */ OverlayStreamFreeService& OS,
                    /* [in] */ RvdLogManager& BaseLogManager,
                    /* [in] */ RvdLog& BaseSharedLog,
                    /* [in] */ SharedLCMBInfoAccess& LCMBInfo
                );

            private:
                RvdLogManager::SPtr _BaseLogManager;
                RvdLog::SPtr _BaseSharedLog;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                KtlLogContainerId _ContainerId;
        };

    private:
        //
        // Configuration
        //
        KtlLogStreamId _StreamId;
        KGuid _DiskId;
        KString::CSPtr _Path;
        std::uint32_t _MaxRecordSize;
        std::int64_t _StreamSize;
        std::uint32_t _StreamMetadataSize;
        std::uint32_t _Flags;
        std::int64_t _SharedLogQuota;

        //
        // Index into shared log container metadata block
        //
        std::uint32_t _LCMBEntryIndex;

        //
        // Count of number of times referenced on global streams list
        //
        std::atomic<std::int32_t> _OnListCount;

        static constexpr std::wstring_view _DedicatedLogContainerType = L"Winfab Dedicated Logical Log";

        //
        // This is the maximum number of streams that can be created
        // within a dedicated log.
        //
        static constexpr std::uint32_t _DedicatedLogContainerStreamCount = 4;

        //
        // Event that limits only one thread from performing Create, Open or Delete at a time
        //
        KAsyncEvent _SingleAccessEvent;

        //
        // Close worker
        //
        ServiceWrapper::Operation* _CloseOp;
        KAsyncServiceBase::CloseCompletionCallback _CloseCompletion;
};

export class GlobalStreamsTable : public GlobalTable<OverlayStreamFreeService, KtlLogStreamId>
{
    public:
        GlobalStreamsTable(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ~GlobalStreamsTable();

        ktl::StatusCode
        CreateOrGetOverlayStream(
            /* [in] */ bool ReadOnly,
            /* [in] */ KtlLogStreamId& StreamId,
            /* [in] */ KGuid& DiskId,
            /* [in][optional] */ KString const * const Path,
            /* [in] */ std::uint32_t MaxRecordSize,
            /* [in] */ std::int64_t StreamSize,
            /* [in] */ std::uint32_t StreamMetadataSize,
            /* [out] */ OverlayStreamFreeService::SPtr& OS,
            /* [out] */ bool& StreamCreated
            );

        ktl::StatusCode
        FindOverlayStream(
            /* [in] */ const KtlLogStreamId& StreamId,
            /* [out] */ OverlayStreamFreeService::SPtr& OS
            );

        bool
        ReleaseOverlayStream(
            /* [in] */ OverlayStreamFreeService& OS
            );

        ktl::StatusCode
        GetFirstStream(
            /* [out] */ OverlayStreamFreeService::SPtr& OS
            );

};

//
// Support for log stream aliases
//
export class AliasToStreamEntry : public KShared<AliasToStreamEntry>, public KObject<AliasToStreamEntry>
{
    private:
        friend class KShared<AliasToStreamEntry>;
        friend void ::_delete<AliasToStreamEntry>(AliasToStreamEntry*);
        AliasToStreamEntry();
        ~AliasToStreamEntry();
        AliasToStreamEntry(AliasToStreamEntry const&) = delete;
        AliasToStreamEntry& operator=(AliasToStreamEntry const&) = delete;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<AliasToStreamEntry>;
        using CSPtr = KSharedPtr<AliasToStreamEntry const>;

        AliasToStreamEntry(
            /* [in] */ KtlLogStreamId& LogStreamId
        );

    public:
        //
        // CompareRoutine for ContainerAliasTable
        //
        static std::int32_t CompareRoutine(
            /* [in] */ KString::CSPtr Left,
            /* [in] */ KString::CSPtr Right
            )
        {
            // -1 if Left < Right
            // +1 if Left > Right
            //  0 if Left == Right
            return (Left->Compare(*Right));
        }

        KtlLogStreamId GetStreamId()
        {
            return(_StreamId);
        }

    private:
        KtlLogStreamId _StreamId;
};

export class ContainerAliasToStreamTable : public GlobalTable<AliasToStreamEntry, KString::CSPtr>
{
    public:
        ContainerAliasToStreamTable(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ~ContainerAliasToStreamTable();
};

export class StreamToAliasEntry : public KShared<StreamToAliasEntry>, public KObject<StreamToAliasEntry>
{
    private:
        friend class KShared<StreamToAliasEntry>;
        friend void ::_delete<StreamToAliasEntry>(StreamToAliasEntry*);
        StreamToAliasEntry();
        ~StreamToAliasEntry();
        StreamToAliasEntry(StreamToAliasEntry const&) = delete;
        StreamToAliasEntry& operator=(StreamToAliasEntry const&) = delete;

    public:
        static constexpr bool KIsSharedClassImp = true;
        using SPtr = KSharedPtr<StreamToAliasEntry>;
        using CSPtr = KSharedPtr<StreamToAliasEntry const>;

        StreamToAliasEntry(
            /* [in] */ KString const & Alias
        );

    public:
        //
        // CompareRoutine for ContainerAliasTable
        //
        static std::int32_t CompareRoutine(
            /* [in] */ KtlLogStreamId Left,
            /* [in] */ KtlLogStreamId Right
            )
        {
            // -1 if Left < Right
            // +1 if Left > Right
            //  0 if Left == Right
            int result = std::memcmp(&Left, &Right, sizeof(KtlLogStreamId));

            if (result < 0)
            {
                return(-1);
            }

            if (result > 0)
            {
                return(+1);
            }

            return(result);
        }

        KString::CSPtr GetAlias()
        {
            return(_Alias);
        }

    private:
        KString::CSPtr _Alias;
};

export class ContainerStreamToAliasTable : public GlobalTable<StreamToAliasEntry, KtlLogStreamId>
{
    public:
        ContainerStreamToAliasTable(
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ~ContainerStreamToAliasTable();
};

//
// OverlayLog is the object that provides a forwarding interface layer
// above the core logger RvdLog interface. It is also a service;
// opening the service accesses the RvdLog and metadata while closing
// the service closes access to them.
//
export class GlobalContainersTable;
export class KtlLogContainerKernel;

export class OverlayLogBase : public ktl::log::ContainerContract<WrappedServiceBase> {};

export class OverlayLog : public OverlayLogBase
{
    private:
        friend void ::_delete<OverlayLog>(OverlayLog*);
        OverlayLog();
        ~OverlayLog() override;

    public:
        using SPtr = KSharedPtr<OverlayLog>;
        using CSPtr = KSharedPtr<OverlayLog const>;

        OverlayLog(
            /* [in] */ OverlayManager& OM,
            /* [in] */ RvdLogManager& LogManager,
            /* [in] */ const KGuid& DiskId,
            /* [in][optional] */ KString const * const Path,
            /* [in] */ const KtlLogContainerId& ContainerId,
            /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator
        );

        OverlayLog(
            /* [in] */ RvdLogManager& LogManager,
            /* [in] */ KGuid& DiskId,
            /* [in][optional] */ KString const * const Path,
            /* [in] */ KtlLogContainerId& ContainerId,
            /* [in] */ ThrottledKIoBufferAllocator& ThrottledAllocator
        );

        ktl::StatusCode
        CommonConstructor();

    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static ktl::StatusCode CreateUnderlyingService(
            /* [out] */ WrappedServiceBase::SPtr& Context,
            /* [in] */ ServiceWrapper& FreeService,
            /* [in] */ ServiceWrapper::Operation& OperationOpen,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ktl::StatusCode StartServiceOpen(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        ) override ;

        ktl::StatusCode StartServiceClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        ) override ;

    //
    // Useful accessors
    //
        ThrottledKIoBufferAllocator* GetThrottledAllocator()
        {
            return(_ThrottledAllocator.RawPtr());
        }

        KSharedPtr<OverlayManager> GetOverlayManager()
        {
            return(_OverlayManager);
        }

        KGuid GetDiskId()
        {
            return(_DiskId);
        }

        KtlLogContainerId GetContainerId()
        {
            return(_ContainerId);
        }

        ktl::StatusCode GetStreamQuota(
            /* [in] */ KtlLogStreamId StreamId,
            /* [out] */ std::uint64_t& Quota
            );

        RvdLog::SPtr GetBaseLogContainer()
        {
            return(_BaseLogContainer);
        }

        KInstrumentedComponent::SPtr GetInstrumentedComponent()
        {
            return(_LogInstrumentedComponent);
        }

    //
    // Service management definitions
    //
    public:
        //
        // Each request performed against the container must call
        // TryAcquireRequestRef() successfully from the Start..()
        // before actually starting the request. It may return an error
        // in the case that the container is closing.
        //
        // ReleaseRequestRef() should be called when the operation has
        // completed and is about to be completed back up to the caller.
        //
        ktl::StatusCode TryAcquireRequestRef();
        void ReleaseRequestRef();

        //
        // This overlay container tracks the KTL shim objects using it
        //
        void
        AddKtlLogContainer(
            /* [in] */ KtlLogContainerKernel& ContainerUser
        );

        void
        RemoveKtlLogContainer(
            /* [in] */ KtlLogContainerKernel& ContainerUser
        );

        void
        AccountForStreamOpen(
            /* [in] */ OverlayStream& Osfs
            );

        void
        AccountForStreamClosed(
            /* [in] */ OverlayStream& Osfs
            );

        void
        RecomputeStreamQuotas(
            /* [in] */ bool IncludeClosedStreams,
            /* [in] */ std::uint64_t TotalDedicatedSpace
            );

        bool IsAccelerateInActiveMode()
        {
            return(_IsAccelerateInActiveMode);
        }

        bool
        IsUnderThrottleLimit(
            /* [out] */ std::uint64_t& TotalSpace,
            /* [out] */ std::uint64_t& FreeSpace
        );

        bool
        ShouldThrottleSharedLog(
            /* [in] */ OverlayStream::AsyncDestagingWriteContextOverlay& DestagingWriteContext,
            /* [out] */ std::uint64_t& TotalSpace,
            /* [out] */ std::uint64_t& FreeSpace,
            /* [out] */ std::int64_t& LowestLsn,
            /* [out] */ std::int64_t& HighestLsn,
            /* [out] */ RvdLogStreamId& LowestLsnStreamId
        );

        void
        ShouldUnthrottleSharedLog(
            /* [in] */ bool ReleaseOne
        );

        void
        AccelerateFlushesIfNeeded(
            );

        void
        AccelerateFlushTimerCompletion(
            /* [in][optional] */ KAsyncContextBase* const,
            /* [in] */ KAsyncContextBase&
        );

        void
        TruncateCompletedCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
        );

        std::uint32_t
        WaitingThrottledCount()
        {
            return(_ThrottledWritesList.Count());
        }

    private:

        void
        StreamRecoveryCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        StreamFailedRecoveryCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        StreamFailedRecoveryQueueDeactivated(
            /* [in] */ ServiceWrapper& Service
            );

        ktl::StatusCode
        LCEntryCallback(
            /* [in] */ SharedLCMBInfoAccess::LCEntryEnumAsync& Async
            );

    protected:
        void OnServiceOpen() override ;
        void OnServiceClose() override ;
        void OnServiceReuse() override ;

    private:
        enum { Unassigned,

               OpenInitial = 0x100, OpenBaseContainer, OpenLCMBInfo,
               CloseInitial = 0x200, CleanupStreams, FlushStream, ClosedStream, CloseLCMBInfo, CloseBaseLog

              } _State;

        void OpenServiceFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void CloseServiceFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void OpenServiceCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void CloseServiceCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        StreamQueueDeactivated(
            /* [in] */ ServiceWrapper& Service
            );

        void
        StreamQueueDeactivatedOnCleanup(
            /* [in] */ ServiceWrapper& Service
            );

    private:
        RvdLogManager::SPtr _BaseLogManager;
        KGuid _DiskId;
        KString::CSPtr _Path;
        KtlLogContainerId _ContainerId;

        std::uint64_t _TotalDedicatedSpace;

        RvdLogManager::AsyncOpenLog::SPtr _OpenLogContext;
        SharedLCMBInfoAccess::SPtr _LCMBInfo;

        enum { Closed, Opened } _ObjectState;

        RvdLog::SPtr _BaseLogContainer;
#if DBG
        RvdLog* _BaseLogContainerRaw;
#endif
        KAsyncEvent _BaseLogShutdownEvent;
        KAsyncEvent::WaitContext::SPtr _BaseLogShutdownWait;

        KSharedPtr<OverlayManager> _OverlayManager;

        ktl::StatusCode _FinalStatus;
        OverlayStreamFreeService::SPtr _LastOverlayStreamFS;
        ServiceWrapper::Operation::SPtr _CloseFSOperation;

        ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;

        std::uint64_t _ThrottleThreshold;

        KInstrumentedComponent::SPtr _LogInstrumentedComponent;

    public:
        // Make this public for the convenience of the OverlayLogTest
        GlobalStreamsTable _StreamsTable;

    private:
        std::mutex _AliasTablesLock;
        ContainerAliasToStreamTable _AliasToStreamTable;
        ContainerStreamToAliasTable _StreamToAliasTable;

        //
        // Shared log throttling
        //
        KNodeList<OverlayStream::AsyncDestagingWriteContextOverlay> _ThrottledWritesList;
        std::mutex _ThrottleWriteLock;

        std::uint32_t _AccelerateFlushActiveTimerInMs;
        std::uint32_t _AccelerateFlushPassiveTimerInMs;
        std::uint32_t _AccelerateFlushActivePercent;
        std::uint32_t _AccelerateFlushPassivePercent;

        std::uint32_t _AccelerateFlushTimerInMs;
        std::uint64_t _AcceleratedFlushActiveThreshold;
        std::uint64_t _AcceleratedFlushPassiveThreshold;

        bool _IsAccelerateInActiveMode;
        KTimer::SPtr _AccelerateFlushTimer;
        KAsyncEvent::WaitContext::SPtr _AcceleratedFlushInProgress;
        std::chrono::steady_clock::time_point _AcceleratedFlushInProgressTimestamp{};
        KtlLogStreamId _AcceleratedFlushInProgressStreamId;
        std::atomic<std::int32_t> _ActiveFlushCount;

    //
    // Interface to the container should match that of the core logger
    //
    public:
        ktl::StatusCode
        QueryLogType(/* [out] */ std::wstring& LogType) override ;

        void
        QueryLogId(/* [out] */ KGuid& DiskId, /* [out] */ RvdLogId& LogId) override ;

        void
        QuerySpaceInformation(
            /* [out][optional] */ std::uint64_t* const TotalSpace,
            /* [out][optional] */ std::uint64_t* const FreeSpace = nullptr) override ;

        std::uint64_t QueryReservedSpace() override ;

        std::uint64_t QueryCurrentReservation() override ;

        std::uint32_t QueryMaxAllowedStreams() override ;

        std::uint32_t QueryMaxRecordSize()  override ;

        std::uint32_t QueryMaxUserRecordSize() override ;

        std::uint32_t QueryUserRecordSystemMetadataOverhead() override ;

        void
        QueryLsnRangeInformation(
            /* [out] */ std::int64_t& LowestLsn,
            /* [out] */ std::int64_t& HighestLsn,
            /* [out] */ RvdLogStreamId& LowestLsnStreamId
            ) override ;

        void
        QueryCacheSize(/* [out][optional] */ std::int64_t* const ReadCacheSizeLimit, /* [out][optional] */ std::int64_t* const ReadCacheUsage) override ;

        void
        SetCacheSize(/* [in] */ std::int64_t CacheSizeLimit) override ;

        class AsyncCreateLogStreamContextOverlay : public AsyncCreateLogStreamContext
        {
            private:
                friend void ::_delete<AsyncCreateLogStreamContextOverlay>(AsyncCreateLogStreamContextOverlay*);
                AsyncCreateLogStreamContextOverlay();
                ~AsyncCreateLogStreamContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncCreateLogStreamContextOverlay>;
                using CSPtr = KSharedPtr<AsyncCreateLogStreamContextOverlay const>;

                AsyncCreateLogStreamContextOverlay(
                    /* [in] */ OverlayLog& OContainer
                    );

                void
                StartCreateLogStream(
                    /* [in] */ const RvdLogStreamId& LogStreamId,
                    /* [in] */ const RvdLogStreamType& LogStreamType,
                    /* [out] */ RvdLogStream::SPtr& LogStream,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartCreateLogStream(
                    /* [in] */ const RvdLogStreamId& LogStreamId,
                    /* [in] */ const RvdLogStreamType& LogStreamType,
                    /* [in] */ KGuid& DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [in] */ std::int64_t StreamSize,
                    /* [in] */ std::uint32_t StreamMetadataSize,
                    /* [in][optional] */ KString const * const Alias,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ OverlayStream::SPtr& LogStream,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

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
                enum { Initial, SyncStreamAccess, CreateOverlayStream, OpenOverlayStream, DeactivateQueue,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void QueueDeactivated(
                    /* [in] */ ServiceWrapper& Service
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );
            private:
                //
                // General members
                //
                OverlayLog::SPtr _OverlayLog;

                //
                // Parameters to api
                //
                RvdLogStreamId _LogStreamId;
                RvdLogStreamType _LogStreamType;
                KGuid _DiskId;
                std::uint32_t _MaxRecordSize;
                std::int64_t _StreamSize;
                std::uint32_t _StreamMetadataSize;
                KString::CSPtr _Alias;
                KString::CSPtr _Path;
                std::uint32_t _Flags;

                OverlayStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality (reused)
                //
                OverlayStreamFreeService::OperationCreate::SPtr _FSCreateOperation;
                OverlayStreamFreeService::OperationOpen::SPtr _FSOpenOperation;
                OverlayStreamFreeService::SPtr _OverlayStreamFS;
                bool _OSRefCountTaken;
                bool _QueueActivated;
                ktl::StatusCode _FinalStatus;
                bool _OwnSyncEvent;
                KAsyncEvent::WaitContext::SPtr _SingleAccessWaitContext;
        };

        ktl::StatusCode
        CreateAsyncCreateLogStreamContext(/* [out] */ AsyncCreateLogStreamContext::SPtr& Context) override ;

        class AsyncDeleteLogStreamContextOverlay : public AsyncDeleteLogStreamContext
        {
            private:
                friend void ::_delete<AsyncDeleteLogStreamContextOverlay>(AsyncDeleteLogStreamContextOverlay*);
                AsyncDeleteLogStreamContextOverlay();
                ~AsyncDeleteLogStreamContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncDeleteLogStreamContextOverlay>;
                using CSPtr = KSharedPtr<AsyncDeleteLogStreamContextOverlay const>;

                AsyncDeleteLogStreamContextOverlay(
                    /* [in] */ OverlayLog& OContainer
                    );

                void
                StartDeleteLogStream(
                    /* [in] */ const RvdLogStreamId& LogStreamId,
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
                enum { Initial, SyncStreamAccess, DeleteOnDisk, ShutdownQueue, Completed, CompletedWithError } _State;

                void QueueDeactivated(
                    /* [in] */ ServiceWrapper& Service
                );

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );
            private:
                //
                // General members
                //
                OverlayLog::SPtr _OverlayLog;

                //
                // Parameters to api
                //
                RvdLogStreamId _LogStreamId;

                //
                // Members needed for functionality (reused)
                //
                OverlayStreamFreeService::OperationDelete::SPtr _FSDeleteOperation;
                OverlayStreamFreeService::SPtr _OverlayStreamFS;
                bool _OSRefCountTaken;
                KAsyncEvent::WaitContext::SPtr _SingleAccessWaitContext;
                bool _OwnSyncEvent;
        };

        ktl::StatusCode
        CreateAsyncDeleteLogStreamContext(/* [out] */ AsyncDeleteLogStreamContext::SPtr& Context) override ;

        class AsyncOpenLogStreamContextOverlay : public AsyncOpenLogStreamContext
        {
            private:
                friend void ::_delete<AsyncOpenLogStreamContextOverlay>(AsyncOpenLogStreamContextOverlay*);
                AsyncOpenLogStreamContextOverlay();
                ~AsyncOpenLogStreamContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncOpenLogStreamContextOverlay>;
                using CSPtr = KSharedPtr<AsyncOpenLogStreamContextOverlay const>;

                AsyncOpenLogStreamContextOverlay(
                    /* [in] */ OverlayLog& OContainer
                    );

                void
                StartOpenLogStream(
                    /* [in] */ const RvdLogStreamId& LogStreamId,
                    /* [out] */ OverlayStream::SPtr& LogStream,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartOpenLogStream(
                    /* [in] */ const RvdLogStreamId& LogStreamId,
                    /* [out] */ RvdLogStream::SPtr& LogStream,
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
                enum { Initial, SyncStreamAccess, OpenUp, Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );
            private:
                //
                // General members
                //
                OverlayLog::SPtr _OverlayLog;

                //
                // Parameters to api
                //
                RvdLogStreamId _LogStreamId;
                OverlayStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality (reused)
                //
                OverlayStreamFreeService::OperationOpen::SPtr _FSOpenOperation;
                OverlayStreamFreeService::SPtr _OverlayStreamFS;
                bool _OSRefCountTaken;
                KAsyncEvent::WaitContext::SPtr _SingleAccessWaitContext;
                bool _OwnSyncEvent;
        };

        ktl::StatusCode
        CreateAsyncOpenLogStreamContext(/* [out] */ AsyncOpenLogStreamContext::SPtr& Context) override ;

        class AsyncEnumerateStreamsContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncEnumerateStreamsContextOverlay>(AsyncEnumerateStreamsContextOverlay*);
                AsyncEnumerateStreamsContextOverlay();
                ~AsyncEnumerateStreamsContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncEnumerateStreamsContextOverlay>;
                using CSPtr = KSharedPtr<AsyncEnumerateStreamsContextOverlay const>;

            private:

            friend OverlayLog;

            AsyncEnumerateStreamsContextOverlay(
                /* [in] */ OverlayLog& OContainer
                );

            public:
                void
                StartEnumerateStreams(
                    /* [out] */ KArray<KtlLogStreamId>& LogStreamIds,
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
                enum { Initial, Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );
            private:
                //
                // General members
                //
                OverlayLog::SPtr _OverlayLog;

                //
                // Parameters to api
                //
                KArray<KtlLogStreamId>* _LogStreamIds;

                //
                // Members needed for functionality (reused)
                //
        };

        ktl::StatusCode
        CreateAsyncEnumerateStreamsContext(/* [out] */ AsyncEnumerateStreamsContextOverlay::SPtr& Context);

        //** Test support API
        bool
        IsStreamIdValid(/* [in] */ RvdLogStreamId StreamId) override ;

        bool
        GetStreamState(
            /* [in] */ RvdLogStreamId StreamId,
            /* [out][optional] */ bool * const IsOpen = nullptr,
            /* [out][optional] */ bool * const IsClosed = nullptr,
            /* [out][optional] */ bool * const IsDeleted = nullptr) override ;

        bool
        IsLogFlushed() override ;

        std::uint32_t
        GetNumberOfStreams() override ;

        std::uint32_t
        GetStreams(/* [in] */ std::uint32_t MaxResults, /* [in] */ RvdLogStreamId* Streams) override ;

        ktl::StatusCode
        SetShutdownEvent(/* [in][optional] */ KAsyncEvent* const EventToSignal) override ;

        class AsyncCloseLogStreamContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncCloseLogStreamContextOverlay>(AsyncCloseLogStreamContextOverlay*);
                AsyncCloseLogStreamContextOverlay();
                ~AsyncCloseLogStreamContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncCloseLogStreamContextOverlay>;
                using CSPtr = KSharedPtr<AsyncCloseLogStreamContextOverlay const>;

                AsyncCloseLogStreamContextOverlay(
                    /* [in] */ OverlayLog& OContainer
                );

                void
                StartCloseLogStream(
                    /* [in] */ const OverlayStream::SPtr& OverlayStream,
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
                enum { Initial,
                       CloseStream,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );

            private:
                //
                // General members
                //
                OverlayLog::SPtr _OverlayLog;

                //
                // Parameters to api
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Members needed for functionality (reused)
                //
                ServiceWrapper::Operation::SPtr _FSOperation;
                OverlayStreamFreeService::SPtr _OverlayStreamFS;
                bool _OSRefCountTaken;
        };

        ktl::StatusCode
        CreateAsyncCloseLogStreamContext(/* [out] */ AsyncCloseLogStreamContextOverlay::SPtr& Context);

        //
        // Support for aliases
        //
        class AliasOperationContext : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AliasOperationContext>(AliasOperationContext*);
                AliasOperationContext();
                ~AliasOperationContext() override;

            public:
                using SPtr = KSharedPtr<AliasOperationContext>;
                using CSPtr = KSharedPtr<AliasOperationContext const>;

                AliasOperationContext(
                    /* [in] */ OverlayLog& OC
                );

                void StartUpdateAlias(
                    /* [in] */ KString const & String,
                    /* [in] */ KtlLogStreamId LogStreamId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                void StartRemoveAlias(
                    /* [in] */ KString const & String,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
                enum { Unassigned = 0,
                       InitialAdd,
                       InitialRemove,
                       UpdateAliasEntry,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayLog::SPtr _OverlayLog;
                SharedLCMBInfoAccess::AsyncUpdateEntryContext::SPtr _UpdateLCMBEntry;

                //
                // Parameters to api
                //
                KtlLogStreamId _StreamId;
                KString::CSPtr _Alias;

                //
                // Members needed for functionality
                //
        };

        ktl::StatusCode
        CreateAsyncAliasOperationContext(
            /* [out] */ AliasOperationContext::SPtr& Context
            );

        ktl::StatusCode LookupAlias(
            /* [in] */ KString const & String,
            /* [out] */ KtlLogStreamId& LogStreamId
            );

        ktl::StatusCode AddOrUpdateAlias(
            /* [in] */ KString const & Alias,
            /* [in] */ KtlLogStreamId& LogStreamId
            );

        ktl::StatusCode
        RemoveAliasByAlias(
            /* [in] */ KString const & Alias,
            /* [out] */ KtlLogStreamId& StreamId
            );

        ktl::StatusCode
        RemoveAliasByAliasNoLock(
            /* [in] */ KString const & Alias,
            /* [out] */ KtlLogStreamId& StreamId
            );

        ktl::StatusCode
        RemoveAliasByStreamId(
            /* [in] */ KtlLogStreamId& StreamId
            );
};

export class OverlayLogFreeService : public ServiceWrapper
{
    private:
        friend void ::_delete<OverlayLogFreeService>(OverlayLogFreeService*);
        OverlayLogFreeService();
        ~OverlayLogFreeService() override;

    public:
        using SPtr = KSharedPtr<OverlayLogFreeService>;
        using CSPtr = KSharedPtr<OverlayLogFreeService const>;

        OverlayLogFreeService(
            /* [in] */ OverlayManager& OM,
            /* [in] */ RvdLogManager& BaseLogManager,
            /* [in] */ KGuid DiskId,
            /* [in] */ KtlLogContainerId ContainerId
        );

    public:
        static std::int32_t CompareRoutine(
            /* [in] */ KtlLogContainerId Left,
            /* [in] */ KtlLogContainerId Right
            )
        {
            return ktl::log::compare_ids(Left.Get(), Right.Get());
        }

        //
        // These manage the ref count for the number of times users are
        // referencing this while on the global list of containers.
        //
        void
        IncrementOnListCount(
            );

        bool
        DecrementOnListCount(
            );

        class OperationOpen : public ServiceWrapper::Operation
        {
            private:
                friend void ::_delete<OperationOpen>(OperationOpen*);
                OperationOpen();
                ~OperationOpen() override;

            public:
                using SPtr = KSharedPtr<OperationOpen>;
                using CSPtr = KSharedPtr<OperationOpen const>;

                friend OverlayLogFreeService;

                OperationOpen(
                    /* [in] */ OverlayLogFreeService& OC,
                    /* [in] */ KGuid& DiskId,
                    /* [in][optional] */ KString const * const Path
                );

                KString::CSPtr GetPath()
                {
                    return(_Path);
                }

                KGuid GetDiskId()
                {
                    return(_DiskId);
                }

            private:
                KGuid _DiskId;
                KString::CSPtr _Path;
        };

        //
        // Accessors
        //
        KGuid GetDiskId()
        {
            return(_DiskId);
        }

        KtlLogContainerId GetContainerId()
        {
            return(_ContainerId);
        }

        RvdLogManager::SPtr GetBaseLogManager()
        {
            return(_BaseLogManager);
        }

        OverlayManager& GetOverlayManager()
        {
            return(_OverlayManager);
        }

    private:
        //
        // This async is used to initialize a new container and
        // metadata info file
        //
        class AsyncInitializeContainerContext : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncInitializeContainerContext>(AsyncInitializeContainerContext*);
                AsyncInitializeContainerContext();
                ~AsyncInitializeContainerContext() override;

            public:
                using SPtr = KSharedPtr<AsyncInitializeContainerContext>;
                using CSPtr = KSharedPtr<AsyncInitializeContainerContext const>;

                friend OverlayLogFreeService;

                AsyncInitializeContainerContext(
                    /* [in] */ OverlayLogFreeService& OC
                );

            private:

                void
                StartInitializeContainer(
                    /* [in] */ RvdLogManager& BaseLogManager,
                    /* [in] */ KGuid DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ KtlLogContainerId ContainerId,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [in] */ std::uint32_t MaxNumberStreams,
                    /* [in] */ std::wstring_view LogType,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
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
                enum { Initial,
                       DeleteTempContainer, DeleteTempMBInfo,
                       CreateBaseContainer, CreateLCMBInfo, WaitForContainerClose,
                       MarkContainerReady, MarkContainerReadyMetadata,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayLogFreeService::SPtr _OC;

                //
                // Parameters to api
                //
                RvdLogManager::SPtr _BaseLogManager;
                KGuid _DiskId;
                KString::CSPtr _Path;
                std::wstring _PathTemp;
                KtlLogContainerId _ContainerId;
                std::uint32_t _MaxNumberStreams;
                std::uint32_t _MaxRecordSize;
                ktl::log::LogType _LogType;
                std::int64_t _LogSize;
                std::uint32_t _Flags;

                //
                // Members needed for functionality
                //
                RvdLogManager::AsyncCreateLog::SPtr _CreateLogContext;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                RvdLog::SPtr _BaseLogContainer;
                KAsyncEvent _BaseLogShutdownEvent;
                KAsyncEvent::WaitContext::SPtr _BaseLogShutdownWait;
        };

        ktl::StatusCode
        CreateAsyncInitializeContainerContext(
            /* [out] */ AsyncInitializeContainerContext::SPtr& Context
            );

        //
        // This async is used to delete a container and
        // metadata info file
        //
        class AsyncDeleteContainerContext : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncDeleteContainerContext>(AsyncDeleteContainerContext*);
                AsyncDeleteContainerContext();
                ~AsyncDeleteContainerContext() override;

            public:
                using SPtr = KSharedPtr<AsyncDeleteContainerContext>;
                using CSPtr = KSharedPtr<AsyncDeleteContainerContext const>;

                friend OverlayLogFreeService;

                AsyncDeleteContainerContext(
                    /* [in] */ OverlayLogFreeService& OC
                );

            private:

                void
                StartDeleteContainer(
                    /* [in] */ RvdLogManager& BaseLogManager,
                    /* [in] */ KGuid DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ KtlLogContainerId ContainerId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr
                );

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
                enum { Initial,
                       OpenBaseContainer, DeleteAllStreams, CloseLCMBInfo, CloseBaseContainer,
                       DeleteLCMBInfo, DeleteBaseContainer, WaitForAllDeleteStreams,
                       Completed, CompletedWithError } _State;

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                    );

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void DeleteStreamCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                ktl::StatusCode
                LCEntryCallback(
                    /* [in] */ SharedLCMBInfoAccess::LCEntryEnumAsync& Async
                    );

            private:
                //
                // General members
                //
                OverlayLogFreeService::SPtr _OC;

                //
                // Parameters to api
                //
                RvdLogManager::SPtr _BaseLogManager;
                KGuid _DiskId;
                KtlLogContainerId _ContainerId;
                KString::CSPtr _Path;

                //
                // Members needed for functionality
                //
                RvdLogManager::AsyncDeleteLog::SPtr _DeleteLogContext;
                RvdLogManager::AsyncOpenLog::SPtr _OpenBaseLog;
                RvdLog::SPtr _BaseSharedLog;
#if DBG
                RvdLog* _BaseSharedLogRaw;
#endif
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                KAsyncEvent _BaseSharedLogShutdownEvent;
                KAsyncEvent::WaitContext::SPtr _BaseSharedLogShutdownWait;

                KAsyncEvent _DeleteStreamCompletionEvent;
                KAsyncEvent::WaitContext::SPtr _DeleteStreamCompletionWait;
                std::atomic<std::int32_t> _DeleteStreamAsyncCount;
        };

        ktl::StatusCode
        CreateAsyncDeleteContainerContext(
            /* [out] */ AsyncDeleteContainerContext::SPtr& Context
            );

    //
    // Free Service mangement definitions
    //
        void
        OperationCreateCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        OnOperationCreate(
            /* [in] */ ServiceWrapper::Operation& Op
            ) override;

        void
        OperationDeleteCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void
        OnOperationDelete(
            /* [in] */ ServiceWrapper::Operation& Op
            ) override;

    public:

        class OperationCreate : public ServiceWrapper::Operation
        {
            private:
                friend void ::_delete<OperationCreate>(OperationCreate*);
                OperationCreate();
                ~OperationCreate() override;

            public:
                using SPtr = KSharedPtr<OperationCreate>;
                using CSPtr = KSharedPtr<OperationCreate const>;

                friend OverlayLogFreeService;

                OperationCreate(/* [in] */ OverlayLogFreeService& OC,
                                /* [in] */ KGuid& DiskId,
                                /* [in][optional] */ KString const * const Path,
                                /* [in] */ std::uint32_t MaxRecordSize,
                                /* [in] */ std::uint32_t MaxNumberStreams,
                                /* [in] */ std::wstring_view LogType,
                                /* [in] */ std::int64_t LogSize,
                                /* [in] */ std::uint32_t Flags
                                );

            private:
                KGuid _DiskId;
                KString::CSPtr _Path;
                std::uint32_t _MaxRecordSize;
                std::uint32_t _MaxNumberStreams;
                ktl::log::LogType _LogType;
                std::int64_t _LogSize;
                std::uint32_t _Flags;
        };

        class OperationDelete : public ServiceWrapper::Operation
        {
            private:
                friend void ::_delete<OperationDelete>(OperationDelete*);
                OperationDelete();
                ~OperationDelete() override;

            public:
                using SPtr = KSharedPtr<OperationDelete>;
                using CSPtr = KSharedPtr<OperationDelete const>;

                friend OverlayLogFreeService;

                OperationDelete(/* [in] */ OverlayLogFreeService& OC,
                                /* [in] */ KGuid DiskId,
                                /* [in][optional] */ KString const * const Path
                   );

            private:
                KGuid _DiskId;
                KString::CSPtr _Path;
        };

    private:
        //
        // General members
        //
        OverlayManager& _OverlayManager;
        RvdLogManager::SPtr _BaseLogManager;
        KGuid _DiskId;
        KtlLogContainerId _ContainerId;

        //
        // Members used while running
        //
        std::atomic<std::uint32_t> _OnListCount;
};

export class GlobalContainersTable : public GlobalTable<OverlayLogFreeService, KtlLogContainerId>
{
    public:
        GlobalContainersTable(
            /* [in] */ OverlayManager& OM,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
            );

        ~GlobalContainersTable();

        ktl::StatusCode
        CreateOrGetOverlayContainer(
            /* [in] */ const KGuid& DiskId,
            /* [in] */ const KtlLogContainerId& ContainerId,
            /* [out] */ OverlayLogFreeService::SPtr& OC,
            /* [out] */ bool& ContainerCreated
            );

        bool
        ReleaseOverlayContainer(
            /* [in] */ OverlayLogFreeService& OC
            );

        ktl::StatusCode
        GetFirstContainer(
            /* [out] */ OverlayLogFreeService::SPtr& OC
            );

        void
        SetBaseLogManager(
            /* [in] */ RvdLogManager& BaseLogManager
            )
        {
            _BaseLogManager = &BaseLogManager;
        }

    private:
        RvdLogManager::SPtr _BaseLogManager;
        OverlayManager& _OverlayManager;
};

export class OverlayManagerBase : public ktl::log::ManagerContract<KAsyncServiceBase> {};

export class LogStreamOpenGateContext : public KAsyncContextBase
{
    private:
        friend void ::_delete<LogStreamOpenGateContext>(LogStreamOpenGateContext*);
        LogStreamOpenGateContext();
        ~LogStreamOpenGateContext() override;

    public:
        using SPtr = KSharedPtr<LogStreamOpenGateContext>;
        using CSPtr = KSharedPtr<LogStreamOpenGateContext const>;

        LogStreamOpenGateContext(
            /* [in] */ OverlayManager& OM
        );

        void
        StartWaitForGate(
            /* [in] */ KGuid& DiskId,
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

        void
        ReleaseGate(
            /* [in] */ OverlayStream& OStream
        );

    private:
        enum { Initial, WaitForQuanta, Completed, CompletedWithError } _State;

        void FSMContinue(
            /* [in] */ ktl::StatusCode Status
            );

        void OperationCompleted(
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
        KSharedPtr<OverlayManager> _OverlayManager;

        //
        // Parameters to api
        //
        KGuid _DiskId;

        //
        // Members needed for functionality
        //
        KQuotaGate::AcquireContext::SPtr _QuotaAcquireContext;
        KQuotaGate::SPtr _Gate;
};

export class OverlayManager : public OverlayManagerBase
{
    private:
        friend void ::_delete<OverlayManager>(OverlayManager*);
        OverlayManager();
        ~OverlayManager() override;

    public:
        using SPtr = KSharedPtr<OverlayManager>;
        using CSPtr = KSharedPtr<OverlayManager const>;

        OverlayManager(
            /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
            /* [in] */ KtlLogManager::AcceleratedFlushLimits& AcceleratedFlushLimits
            );

    public:
        static ktl::StatusCode Create(
           /* [out] */ OverlayManager::SPtr& Result,
           /* [in] */ KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
           /* [in] */ KtlLogManager::AcceleratedFlushLimits& AcceleratedFlushLimits,
           /* [in] */ KAllocator& Allocator,
           /* [in] */ std::uint32_t AllocationTag
        );

    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static ktl::StatusCode CreateUnderlyingService(
            /* [out] */ WrappedServiceBase::SPtr& Context,
            /* [in] */ ServiceWrapper& FreeService,
            /* [in] */ ServiceWrapper::Operation& OperationOpen,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag
        );

        ktl::StatusCode StartServiceOpen(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ OpenCompletionCallback OpenCallbackPtr,
            /* [in][optional] */ KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::StatusCode StartServiceClose(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in][optional] */ CloseCompletionCallback CloseCallbackPtr
        );

    //
    // Quota gate routines for throttling log stream opens
    //
        class GateTableEntry
        {
            friend OverlayManager;

            private:
                KListEntry Link;
                KGuid DiskId;
                KQuotaGate::SPtr Gate;
        };

        std::mutex _GateTableSpinLock;
        KNodeList<GateTableEntry> _GateList;  // TODO: move these
        std::uint32_t _GateCount;

        ktl::StatusCode CreateOrGetLogStreamGate(
            /* [in] */ KGuid& DiskId,
            /* [out] */ KQuotaGate::SPtr& Gate
        );

        ktl::StatusCode FindLogStreamGate(
            /* [in] */ KGuid& DiskId,
            /* [out] */ KQuotaGate::SPtr& Gate
        );

        std::uint32_t DeactivateAllLogStreamGates();

        ktl::StatusCode CreateLogStreamOpenGateContext(
            /* [out] */ LogStreamOpenGateContext::SPtr& Context
        );

        // Path-based logs share one stream-open quota gate, independent of the host volume.
        static constexpr opensf::guid PathGateId =
            { 0x3c391cbc, 0x4ac5, 0x4a8b, { 0xb3, 0x8b, 0x41, 0x3d, 0x17, 0xe1, 0xdb, 0x46 } };

    //
    // Service mangement definitions
    //
    public:
        //
        // Each request performed against the container must call
        // TryAcquireRequestRef() successfully from the Start..()
        // before actually starting the request. It may return an error
        // in the case that the container is closing.
        //
        // ReleaseRequestRef() should be called when the operation has
        // completed and is about to be completed back up to the caller.
        //
        ktl::StatusCode TryAcquireRequestRef();
        void ReleaseRequestRef();

    protected:
        void OnServiceOpen() override ;
        void OnServiceClose() override ;
        void OnServiceReuse() override ;

    private:
        enum { Closed, Opened } _ObjectState;

        enum { Created, OpenAttempted, CloseInitial, CloseContainers, WaitForQuotaGateDeactivation, DeactivateBaseLogManager, CloseCleanup,
               Completed, CompletedWithError } _State;

        void DoCompleteClose(
            /* [in] */ ktl::StatusCode Status
            );

        void CloseServiceFSM(
            /* [in] */ ktl::StatusCode Status
            );

        void CloseServiceCompletion(
            /* [in][optional] */ KAsyncContextBase* const ParentAsync,
            /* [in] */ KAsyncContextBase& Async
            );

        void QueueDeactivated(
            /* [in] */ ServiceWrapper& Service
        );

    //
    // RvdLogManager Methods
    //
    public:
        ktl::StatusCode
        Activate(
            /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
            /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override ;

        void
        Deactivate() override;

        class AsyncEnumerateLogsOverlay : public AsyncEnumerateLogs
        {
            private:
                friend void ::_delete<AsyncEnumerateLogsOverlay>(AsyncEnumerateLogsOverlay*);
                AsyncEnumerateLogsOverlay();
                ~AsyncEnumerateLogsOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncEnumerateLogsOverlay>;
                using CSPtr = KSharedPtr<AsyncEnumerateLogsOverlay const>;

                AsyncEnumerateLogsOverlay(
                    /* [in] */ OverlayManager& OM
                );

                void
                StartEnumerateLogs(
                    /* [in] */ const KGuid& DiskId,
                    /* [out] */ KArray<RvdLogId>& LogIdArray,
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
                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KArray<RvdLogId>* _LogIdArray;

                //
                // Members needed for functionality
                //
                RvdLogManager::AsyncEnumerateLogs::SPtr _BaseEnumerateLogs;
            };

        ktl::StatusCode
        CreateAsyncEnumerateLogsContext(/* [out] */ AsyncEnumerateLogs::SPtr& Context) override;

        class AsyncCreateLogOverlay : public AsyncCreateLog
        {
            private:
                friend void ::_delete<AsyncCreateLogOverlay>(AsyncCreateLogOverlay*);
                AsyncCreateLogOverlay();
                ~AsyncCreateLogOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncCreateLogOverlay>;
                using CSPtr = KSharedPtr<AsyncCreateLogOverlay const>;

                AsyncCreateLogOverlay(
                    /* [in] */ OverlayManager& OM
                );

                void
                StartCreateLog(
                    /* [in] */ KGuid const& DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ RvdLogId const& LogId,
                    /* [in] */ std::wstring_view LogType,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaxAllowedStreams,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ OverlayLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartCreateLog(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ RvdLogId const& LogId,
                    /* [in] */ std::wstring_view LogType,
                    /* [in] */ std::int64_t LogSize,
                    /* [out] */ RvdLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(DiskId);
                    static_cast<void>(LogId);
                    static_cast<void>(LogType);
                    static_cast<void>(LogSize);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayLog
                    //
                    ktl::Invariant(false, "false");
                }

                void
                StartCreateLog(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ RvdLogId const& LogId,
                    /* [in] */ std::wstring_view LogType,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaxAllowedStreams,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [out] */ RvdLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(DiskId);
                    static_cast<void>(LogId);
                    static_cast<void>(LogType);
                    static_cast<void>(LogSize);
                    static_cast<void>(MaxAllowedStreams);
                    static_cast<void>(MaxRecordSize);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayLog
                    //
                    ktl::Invariant(false, "false");
                }

                void
                StartCreateLog(
                    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
                    /* [in] */ RvdLogId const& LogId,
                    /* [in] */ std::wstring_view LogType,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaxAllowedStreams,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [out] */ RvdLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(FullyQualifiedLogFilePath);
                    static_cast<void>(LogId);
                    static_cast<void>(LogType);
                    static_cast<void>(LogSize);
                    static_cast<void>(MaxAllowedStreams);
                    static_cast<void>(MaxRecordSize);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayLog
                    //
                    ktl::Invariant(false, "false");
                }

                void
                StartCreateLog(
                    /* [in] */ KGuid const& DiskId,
                    /* [in] */ RvdLogId const& LogId,
                    /* [in] */ std::wstring_view LogType,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaxAllowedStreams,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ RvdLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(DiskId);
                    static_cast<void>(LogId);
                    static_cast<void>(LogType);
                    static_cast<void>(LogSize);
                    static_cast<void>(MaxAllowedStreams);
                    static_cast<void>(MaxRecordSize);
                    static_cast<void>(Flags);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayLog
                    //
                    ktl::Invariant(false, "false");
                }

                void
                StartCreateLog(
                    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
                    /* [in] */ RvdLogId const& LogId,
                    /* [in] */ std::wstring_view LogType,
                    /* [in] */ std::int64_t LogSize,
                    /* [in] */ std::uint32_t MaxAllowedStreams,
                    /* [in] */ std::uint32_t MaxRecordSize,
                    /* [in] */ std::uint32_t Flags,
                    /* [out] */ RvdLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(FullyQualifiedLogFilePath);
                    static_cast<void>(LogId);
                    static_cast<void>(LogType);
                    static_cast<void>(LogSize);
                    static_cast<void>(MaxAllowedStreams);
                    static_cast<void>(MaxRecordSize);
                    static_cast<void>(Flags);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayLog
                    //
                    ktl::Invariant(false, "false");
                }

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
                enum { Initial,
                       InitializeContainer, ReopenContainer, Cleanup,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );

                void
                QueueDeactivated(
                    /* [in] */ ServiceWrapper& Service
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;
                static constexpr std::uint32_t _DefaultMaxNumberStreams = 1024; // Should match RvdLogOnDiskConfig::_DefaultMaxNumberOfStreams

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                RvdLogId _LogId;
                ktl::log::LogType _LogType;
                std::int64_t _LogSize;
                std::uint32_t _MaxNumberStreams;
                std::uint32_t _MaxRecordSize;
                std::uint32_t _Flags;
                OverlayLog::SPtr* _LogPtr;

                //
                // Members needed for functionality
                //
                OverlayLogFreeService::SPtr _OC;
                OverlayLogFreeService::OperationCreate::SPtr _OCOperation;
                bool _OCReferenced;
                ktl::StatusCode _FinalStatus;
        };

        ktl::StatusCode
        CreateAsyncCreateLogContext(/* [out] */ AsyncCreateLog::SPtr& Context) override ;

        class AsyncOpenLogOverlay : public AsyncOpenLog
        {
            private:
                friend void ::_delete<AsyncOpenLogOverlay>(AsyncOpenLogOverlay*);
                AsyncOpenLogOverlay();
                ~AsyncOpenLogOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncOpenLogOverlay>;
                using CSPtr = KSharedPtr<AsyncOpenLogOverlay const>;

                AsyncOpenLogOverlay(
                    /* [in] */ OverlayManager& OM
                );

                void
                StartOpenLog(
                    /* [in] */ const KGuid& DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ const RvdLogId& LogId,
                    /* [out] */ OverlayLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartOpenLog(
                    /* [in] */ const KGuid& DiskId,
                    /* [in] */ const RvdLogId& LogId,
                    /* [out] */ RvdLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(DiskId);
                    static_cast<void>(LogId);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayContainer
                    //
                    ktl::Invariant(false, "false");
                }

                void
                StartOpenLog(
                    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
                    /* [out] */ RvdLog::SPtr& Log,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(FullyQualifiedLogFilePath);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayContainer
                    //
                    ktl::Invariant(false, "false");
                }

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
                enum { Initial,
                       OpenLog, Cleanup,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );

                void
                QueueDeactivated(
                    /* [in] */ ServiceWrapper& Service
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                RvdLogId _LogId;
                OverlayLog::SPtr* _LogPtr;

                //
                // Members needed for functionality
                //
                OverlayLogFreeService::SPtr _OC;
                ServiceWrapper::Operation::SPtr _OCOperation;
                bool _OCReferenced;
                ktl::StatusCode _FinalStatus;
        };

        ktl::StatusCode
        CreateAsyncOpenLogContext(/* [out] */ AsyncOpenLog::SPtr& Context) override ;

        class AsyncQueryLogIdOverlay : public AsyncQueryLogId
        {
            private:
                friend void ::_delete<AsyncQueryLogIdOverlay>(AsyncQueryLogIdOverlay*);
                AsyncQueryLogIdOverlay();
                ~AsyncQueryLogIdOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncQueryLogIdOverlay>;
                using CSPtr = KSharedPtr<AsyncQueryLogIdOverlay const>;

                AsyncQueryLogIdOverlay(
                    /* [in] */ OverlayManager& OM
                );

            void
            StartQueryLogId(
                /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
                /* [out] */ RvdLogId& LogId,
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
                enum { Initial,
                       QueryLogId,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;

                //
                // Parameters to api
                //
                RvdLogId* _LogId;
                std::wstring _Path;
                ktl::StatusCode _PathStatus;

                //
                // Members needed for functionality
                //
        };

        ktl::StatusCode
        CreateAsyncQueryLogIdContext(/* [out] */ AsyncQueryLogId::SPtr& Context) override ;

        class AsyncCloseLogOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncCloseLogOverlay>(AsyncCloseLogOverlay*);
                AsyncCloseLogOverlay();
                ~AsyncCloseLogOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncCloseLogOverlay>;
                using CSPtr = KSharedPtr<AsyncCloseLogOverlay const>;

                AsyncCloseLogOverlay(
                    /* [in] */ OverlayManager& OM
                );

                void
                StartCloseLog(
                    /* [in] */ const OverlayLog::SPtr& OverlayLog,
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
                enum { Initial,
                       CloseLog, Cleanup,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );

                void
                QueueDeactivated(
                    /* [in] */ ServiceWrapper& Service
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;

                //
                // Parameters to api
                //
                OverlayLog::SPtr _Log;

                //
                // Members needed for functionality
                //
                OverlayLogFreeService::SPtr _OC;
                ServiceWrapper::Operation::SPtr _OCOperation;
                bool _OCReferenced;
                ktl::StatusCode _FinalStatus;
        };

        ktl::StatusCode
        CreateAsyncCloseLogContext(/* [out] */ AsyncCloseLogOverlay::SPtr& Context);

        class AsyncDeleteLogOverlay : public AsyncDeleteLog
        {
            private:
                friend void ::_delete<AsyncDeleteLogOverlay>(AsyncDeleteLogOverlay*);
                AsyncDeleteLogOverlay();
                ~AsyncDeleteLogOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncDeleteLogOverlay>;
                using CSPtr = KSharedPtr<AsyncDeleteLogOverlay const>;

                AsyncDeleteLogOverlay(
                    /* [in] */ OverlayManager& OM
                );

                void
                StartDeleteLog(
                    /* [in] */ const KGuid& DiskId,
                    /* [in] */ const RvdLogId& LogId,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(DiskId);
                    static_cast<void>(LogId);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    ktl::Invariant(false, "false");
                }

                void
                StartDeleteLog(
                    /* [in] */ std::wstring_view FullyQualifiedLogFilePath,
                    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
                    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(FullyQualifiedLogFilePath);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    ktl::Invariant(false, "false");
                }

                void
                StartDeleteLog(
                    /* [in] */ const KGuid& DiskId,
                    /* [in][optional] */ KString const * const Path,
                    /* [in] */ const RvdLogId& LogId,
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
                enum { Initial,
                       DeleteLog, Cleanup,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

                void DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );

                void
                QueueDeactivated(
                    /* [in] */ ServiceWrapper& Service
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                RvdLogId _LogId;

                //
                // Members needed for functionality
                //
                OverlayLogFreeService::SPtr _OC;
                ServiceWrapper::Operation::SPtr _OCOperation;
                bool _OCReferenced;
                ktl::StatusCode _FinalStatus;
        };

        ktl::StatusCode
        CreateAsyncDeleteLogContext(/* [out] */ AsyncDeleteLog::SPtr& Context) override ;

        class AsyncConfigureContextOverlay : public KAsyncContextBase
        {
            private:
                friend void ::_delete<AsyncConfigureContextOverlay>(AsyncConfigureContextOverlay*);
                AsyncConfigureContextOverlay();
                ~AsyncConfigureContextOverlay() override;

            public:
                using SPtr = KSharedPtr<AsyncConfigureContextOverlay>;
                using CSPtr = KSharedPtr<AsyncConfigureContextOverlay const>;

                AsyncConfigureContextOverlay(
                    /* [in] */ OverlayManager& OM
                    );

                void
                StartConfigure(
                    /* [in] */ std::uint32_t ControlCode,
                    /* [in][optional] */ KBuffer* const InBuffer,
                    /* [out] */ std::uint32_t& Result,
                    /* [out] */ KBuffer::SPtr& OutBuffer,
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
                enum { Initial, Completed } _State;

                void
                DoComplete(
                    /* [in] */ ktl::StatusCode Status
                );

                void FSMContinue(
                    /* [in] */ ktl::StatusCode Status
                    );

                void OperationCompletion(
                    /* [in][optional] */ KAsyncContextBase* const ParentAsync,
                    /* [in] */ KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;

                //
                // Parameters to api
                //
                std::uint32_t _Code;
                KBuffer::SPtr _InBuffer;
                std::uint32_t* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality (reused)
                //
        };

        ktl::StatusCode
        CreateAsyncConfigureContext(/* [out] */ AsyncConfigureContextOverlay::SPtr& Context);

        ktl::StatusCode
        RegisterVerificationCallback(
            /* [in] */ const RvdLogStreamType& LogStreamType,
            /* [in] */ RvdLogManager::VerificationCallback Callback) override ;

        RvdLogManager::VerificationCallback
        UnRegisterVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) override ;

        RvdLogManager::VerificationCallback
        QueryVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType) override ;

        void FreeKIoBuffer(
            /* [in] */ KActivityId ActivityId,
            /* [in] */ std::uint32_t Size
        );

        ktl::StatusCode
        CreateAsyncAllocateKIoBufferContext(
            /* [out] */ ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr& Context);

        ThrottledKIoBufferAllocator* GetThrottledAllocator()
        {
            return(_ThrottledAllocator.RawPtr());
        }

        std::int64_t GetPinnedMemoryLimit()
        {
            return(_MemoryThrottleLimits.PinnedMemoryLimit);
        }

        void GetPeriodicTimerSettings(
            /* [out] */ std::uint32_t& PeriodicFlushTimeInSec,
            /* [out] */ std::uint32_t& PeriodicTimerIntervalInSec
        )
        {
            PeriodicFlushTimeInSec = _MemoryThrottleLimits.PeriodicFlushTimeInSec;
            PeriodicTimerIntervalInSec = _MemoryThrottleLimits.PeriodicTimerIntervalInSec;
        }

        std::uint32_t GetAllocationTimeoutInMs()
        {
            return(_MemoryThrottleLimits.AllocationTimeoutInMs);
        }

        KtlLogManager::MemoryThrottleLimits& GetMemoryThrottleLimits()
        {
            return(_MemoryThrottleLimits);
        }

        std::int64_t GetMaximumDestagingWriteOutstanding()
        {
            return(_MemoryThrottleLimits.MaximumDestagingWriteOutstanding);
        }

        std::uint32_t GetSharedLogThrottleLimit()
        {
            return(_MemoryThrottleLimits.SharedLogThrottleLimit);
        }

#if DBG
        inline void IncrementPinMemoryFailureCount()
        {
            ++_PinMemoryFailureCount;
        }

        inline std::int32_t GetPinMemoryFailureCount()
        {
            return(_PinMemoryFailureCount);
        }
#endif
    public:
        inline std::int64_t IncrementPinnedIoBufferUsage(
            /* [in] */ std::uint32_t IoBufferElementSize
            )
        {
            std::int64_t pinnedIoBufferUsage = (_PinnedIoBufferUsage += IoBufferElementSize);
            ktl::Invariant(pinnedIoBufferUsage >= 0, "pinnedIoBufferUsage >= 0");
            return(pinnedIoBufferUsage);
        }

        inline std::int64_t DecrementPinnedIoBufferUsage(
            /* [in] */ std::uint32_t IoBufferElementSize
            )
        {
            std::int64_t pinnedIoBufferUsage = (_PinnedIoBufferUsage -= IoBufferElementSize);
            ktl::Invariant(pinnedIoBufferUsage >= 0, "pinnedIoBufferUsage >= 0");
            return(pinnedIoBufferUsage);
        }

        inline std::int64_t GetPinnedIoBufferLimit()
        {
            return(_MemoryThrottleLimits.PinnedMemoryLimit);
        }

        inline std::int64_t GetPinnedIoBufferUsage()
        {
            return _PinnedIoBufferUsage.load();
        }

        inline bool IsPinnedIoBufferUsageOverLimit()
        {
            if (GetPinnedIoBufferLimit() == KtlLogManager::MemoryThrottleLimits::_NoLimit)
            {
                return(false);
            }

            return GetPinnedIoBufferUsage() >= GetPinnedIoBufferLimit();
        }

        inline KtlLogManager::AcceleratedFlushLimits* GetAcceleratedFlushLimits()
        {
            return(&_AcceleratedFlushLimits);
        }

        std::int32_t IncrementUsageCount()
        {
            std::int32_t count;

            count = ++_UsageCount;
            return(count);
        }

        std::int32_t DecrementUsageCount()
        {
            std::int32_t count;

            count = --_UsageCount;
            return(count);
        }

        RvdLogManager::SPtr GetBaseLogManager()
        {
            return(_BaseLogManager);
        }

    private:
        GlobalContainersTable _ContainersTable;
        RvdLogManager::SPtr _BaseLogManager;
        std::int32_t _ActiveCount;

        OverlayLogFreeService::SPtr _LastOverlayLogFS;
        ServiceWrapper::Operation::SPtr _CloseOperation;
        ktl::StatusCode _FinalStatus;

        ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;
        KtlLogManager::MemoryThrottleLimits _MemoryThrottleLimits;
        KtlLogManager::AcceleratedFlushLimits _AcceleratedFlushLimits;

        std::atomic<std::int64_t> _PinnedIoBufferUsage;
#if DBG
        std::atomic<std::int32_t> _PinMemoryFailureCount;
#endif

        friend class FileObjectTable;
        std::atomic<std::int32_t> _UsageCount;
        ktl::StatusCode _RegistrationStatus = ktl::status::pending;
        KAsyncEvent _OpenWaitEvent;

};
