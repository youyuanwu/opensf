// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

#include <atomic>
#include <chrono>
#include "servicewrapper.h"

// CONSIDER: Figure out a way to make OverlayStream and OverlayContainer
// proper derivations from RvdLog counterparts

// CONSIDER: Change the GlobalTable template to be based on a
// KNodeHashTable and have need no allocations when adding and removing
// from the tables. Also place the hashing function in the table and
// not in the objects that are placed in the table

//
// Generic template of a class that supports a global table of objects
// using a scalar key.
//
template <class T, class Key>
class GlobalTable : public KObject<GlobalTable<T, Key>>
{
    public:
        GlobalTable<T, Key>(
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        ~GlobalTable<T, Key>();

        NTSTATUS AddObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        NTSTATUS AddObjectNoLock(
            KSharedPtr<T>& Object,
            const Key& ObjectKey
        );

        NTSTATUS AddOrUpdateObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        NTSTATUS AddOrUpdateObjectNoLock(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        NTSTATUS RemoveObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        NTSTATUS RemoveObjectNoLock(
            KSharedPtr<T>& Object,
            const Key& ObjectKey
        );
        NTSTATUS LookupObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );
        NTSTATUS LookupObjectNoLock(
            KSharedPtr<T>& Object,
            const Key& ObjectKey
        );

        NTSTATUS GetFirstObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey,
            PVOID& Index
        );

        NTSTATUS GetFirstObjectNoLock(
            KSharedPtr<T>& Object,
            Key& ObjectKey,
            PVOID& Index
        );

        NTSTATUS GetNextObject(
            PVOID& Index,
            KSharedPtr<T>& Object
        );

        NTSTATUS GetNextObjectNoLock(
            PVOID& Index,
            KSharedPtr<T>& Object
        );

        VOID Clear(
        );

        std::mutex& GetLock()
        {
            return(_Lock);
        }

        class Entry : public KObject<Entry>
        {
            friend class GlobalTable<T, Key>;

            public:
                Entry();
                ~Entry();

                static LONG
                Comparator(Entry& Left, Entry& Right)
                {
                    // -1 if Left < Right
                    // +1 if Left > Right
                    //  0 if Left == Right
                    return(T::CompareRoutine(Left._ObjectKey, Right._ObjectKey));
                };

                static ULONG
                GetLinksOffset() { return FIELD_OFFSET(Entry, _TableEntry); };

            private:
                KTableEntry _TableEntry;
                Key _ObjectKey;
                KSharedPtr<T> _Object;
        };

        friend Entry;

    protected:
        KAllocator& _Allocator;
        ULONG _AllocationTag;

    private:
        KNodeTable<Entry> _Table;
        std::mutex _Lock;
        Entry _LookupKey;
};


template <class T, class Key>
GlobalTable<T,Key>::Entry::Entry()
{
}

template <class T, class Key>
GlobalTable<T,Key>::Entry::~Entry()
{
}


template <class T, class Key> GlobalTable<T,Key>::GlobalTable(
    KAllocator& Allocator,
    ULONG AllocationTag
    ) :
    _Table(Entry::GetLinksOffset(),
           typename KNodeTable<Entry>::CompareFunction(&Entry::Comparator)),
    _Allocator(Allocator),
    _AllocationTag(AllocationTag)
{
}

template <class T, class Key> GlobalTable<T,Key>::~GlobalTable<T, Key>()
{
    KInvariant(_Table.Count() == 0);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::AddObjectNoLock(
    KSharedPtr<T>& Object,
    const Key& ObjectKey
)
{
    NTSTATUS status;

    Entry* entry = _new(_AllocationTag, _Allocator) Entry();

    if (! entry)
    {
        status = STATUS_INSUFFICIENT_RESOURCES;
        KTraceOutOfMemory( 0, STATUS_INSUFFICIENT_RESOURCES, 0, 0, 0);
        return(status);
    }

    status = entry->Status();
    if (! ktl::status::succeeded(status))
    {
        return(status);
    }

    entry->_Object = Object;
    entry->_ObjectKey = ObjectKey;

    if (! _Table.Insert(*entry))
    {
        //
        // Entry already exists - this shouldn't happen
        //
        KInvariant(false);
    }

    return(STATUS_SUCCESS);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::AddObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    NTSTATUS status;

    K_LOCK_BLOCK(_Lock)
    {
        status = AddObjectNoLock(Object,
                                 ObjectKey);
    }

    return(status);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::AddOrUpdateObjectNoLock(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    NTSTATUS status;
    Entry* entry;

    _LookupKey._ObjectKey = ObjectKey;
    entry = _Table.Lookup(_LookupKey);
    if (entry != NULL)
    {
        //
        // Update existing object
        //
        entry->_Object = Object;
        return(STATUS_SUCCESS);
    } else {
        //
        // Add a new object
        //
        entry = _new(_AllocationTag, _Allocator) Entry();

        if (! entry)
        {
            status = STATUS_INSUFFICIENT_RESOURCES;
            return(status);
        }

        status = entry->Status();
        if (! ktl::status::succeeded(status))
        {
            return(status);
        }

        entry->_Object = Object;
        entry->_ObjectKey = ObjectKey;

        if (! _Table.Insert(*entry))
        {
            //
            // Entry already exists - this shouldn't happen
            //
            KInvariant(false);
        }
    }

    return(STATUS_SUCCESS);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::AddOrUpdateObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    NTSTATUS status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = AddOrUpdateObjectNoLock(Object,
                                         ObjectKey);
    }

    return(status);
}


template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::RemoveObjectNoLock(
    KSharedPtr<T>& Object,
    const Key& ObjectKey
)
{
    Entry* entry = NULL;

    _LookupKey._ObjectKey = ObjectKey;

    entry = _Table.Lookup(_LookupKey);

    if (entry == NULL)
    {
        return(STATUS_NOT_FOUND);
    }

    _Table.Remove(*entry);


    Object = entry->_Object;

    //
    // Release the reference taken when the entry was added to the
    // table.
    //
    _delete(entry);

    return(STATUS_SUCCESS);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::RemoveObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    NTSTATUS status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = RemoveObjectNoLock(Object, ObjectKey);
    }

    return(status);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::LookupObjectNoLock(
    KSharedPtr<T>& Object,
    const Key& ObjectKey
)
{
    Entry* entry;

    _LookupKey._ObjectKey = ObjectKey;

    entry = _Table.Lookup(_LookupKey);

    if (entry == NULL)
    {
        return(STATUS_NOT_FOUND);
    }

    Object = entry->_Object;

    return(STATUS_SUCCESS);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::LookupObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    NTSTATUS status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = LookupObjectNoLock(Object,
                                    ObjectKey);
    }

    return(status);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::GetFirstObjectNoLock(
    KSharedPtr<T>& Object,
    Key& ObjectKey,
    PVOID& Index
)
{
    Entry* entry;

    entry = _Table.First();

    if (entry == NULL)
    {
        return(STATUS_NOT_FOUND);
    }

    Object = entry->_Object;
    ObjectKey = entry->_ObjectKey;
    Index = (PVOID)entry;

    return(STATUS_SUCCESS);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::GetFirstObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey,
    PVOID& Index
)
{
    NTSTATUS status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = GetFirstObjectNoLock(Object, ObjectKey, Index);
    }

    return(status);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::GetNextObjectNoLock(
    PVOID& Index,
    KSharedPtr<T>& Object
)
{
    KInvariant(Index != NULL);

    Entry* entry = (Entry*)Index;

    entry = _Table.Next(*entry);

    if (entry == NULL)
    {
        return(STATUS_NOT_FOUND);
    }

    Object = entry->_Object;
    Index = (PVOID)entry;

    return(STATUS_SUCCESS);
}

template <class T, class Key>
NTSTATUS GlobalTable<T,Key>::GetNextObject(
    PVOID& Index,
    KSharedPtr<T>& Object
)
{
    NTSTATUS status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = GetNextObjectNoLock(Index, Object);
    }

    return(status);
}

template <class T, class Key>
VOID GlobalTable<T,Key>::Clear(
)
{
    Entry* entry = NULL;

    //
    // Walk the table and remove each entry as we need to remove the
    // reference to each of them so they are freed. Entries cannot be
    // cleared while holding the spinlock as the destructor may invoke
    // a Zw api that should be called at passive level
    //
    do
    {
        K_LOCK_BLOCK(_Lock)
        {
            entry = _Table.First();
            if (entry != NULL)
            {
                _Table.Remove(*entry);
            }
        }

        if (entry != NULL)
        {
            entry->_Object = nullptr;
            _delete(entry);
        }
    } while (entry != NULL);
}

class KtlLogStreamKernel;
class OverlayLog;
class OverlayManager;
class LogStreamOpenGateContext;

class ThrottledKIoBufferAllocator : public KObject<ThrottledKIoBufferAllocator>, public KShared<ThrottledKIoBufferAllocator>
{
    K_FORCE_SHARED(ThrottledKIoBufferAllocator);

    public:
    ThrottledKIoBufferAllocator(
        KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits
       );

    static NTSTATUS
    CreateThrottledKIoBufferAllocator(
        KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
        KAllocator& Allocator,
        ULONG AllocationTag,
        ThrottledKIoBufferAllocator::SPtr& Context);


    public:
    class AsyncAllocateKIoBufferContext : public KAsyncContextBase
    {
        K_FORCE_SHARED(AsyncAllocateKIoBufferContext);

        friend ThrottledKIoBufferAllocator;

        public:
            AsyncAllocateKIoBufferContext(
                ThrottledKIoBufferAllocator& OM
            );

            VOID CompleteRequest(
                NTSTATUS Status
            )
            {
                Complete(Status);
            }

            //
            // Accessors
            //
            static const ULONG _AllocationExtentSize = 64 * 1024;
            static inline ULONG GetAllocationExtentSize()
            {
                return(_AllocationExtentSize);
            }

            inline LONGLONG GetSize()
            {
                return((LONGLONG)_Size);
            }

            inline ULONG GetSizeUlong()
            {
                return(_Size);
            }

            using Deadline = std::chrono::time_point<std::chrono::steady_clock, std::chrono::milliseconds>;

            ULONGLONG GetTickTimeout() const
            {
                return _deadline == Deadline::max() ? 0 : _deadline.time_since_epoch().count();
            }

            inline ULONGLONG GetTimeout()
            {
                return(_Timeout);
            }

            inline void SetIoBufferPtr(
                KIoBuffer* IoBufferPtr
            )
            {
                *_IoBufferPtr = IoBufferPtr;
            }

            //
            // Size must be a multiple of 4K
            //
            VOID
            StartAllocateKIoBuffer(
                ULONG Size,
                ULONGLONG Timeout,
                KIoBuffer::SPtr& IoBuffer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr);

            VOID DoComplete(
                NTSTATUS Status
            );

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
            enum { Initial,
                   WaitForFreeMemory, AllocateMemory,
                   Completed, CompletedWithError } _State;

            VOID FSMContinue(
                NTSTATUS Status
                );

            VOID OperationCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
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
            LONG _Size;
            KIoBuffer::SPtr* _IoBufferPtr;
            ULONGLONG _Timeout;

            //
            // Members needed for functionality
            //
            Deadline _deadline = Deadline::max();
    };

    NTSTATUS
    CreateAsyncAllocateKIoBufferContext(
        AsyncAllocateKIoBufferContext::SPtr& Context);

    VOID FreeKIoBuffer(
        KActivityId ActivityId,
        LONG Size
    );

    VOID SetLimit(
        LONGLONG Min,
        LONGLONG Max,
        LONG PerStream
    );

    LONG AddToLimit(
    );

    VOID RemoveFromLimit(
        LONG Limit
    );

    inline LONGLONG GetFreeAllocation()
    {
        return GetTotalAllocationLimit() - GetCurrentAllocations();
    }

    inline BOOLEAN IsUnderMemoryPressure()
    {
        return( _WaitingAllocsList.Count() != 0 );
    }

    inline LONGLONG GetCurrentAllocations()
    {
        return _CurrentAllocations.load();
    }

    inline LONGLONG GetTotalAllocationLimit()
    {
        return _TotalAllocationLimit.load();
    }
    
    VOID SetAllocationTimeoutInMs(ULONG AllocationTimeoutInMs)
    {
        _AllocationTimeoutInMs = AllocationTimeoutInMs;
    }
    
    VOID Shutdown();        

    // If there is an entry on the list then the timer will fire so
    // that the entry has a chance to be satisfied
    static const ULONG _PingTimerInMs = 1000;

    private:
        NTSTATUS AllocateIfPossible(
            BOOLEAN RetryAllocation,
            AsyncAllocateKIoBufferContext& WaitingAlloc
        );

        VOID ProcessFreedMemory();

        VOID ProcessTimedOutRequests();

        VOID AddToList(
            BOOLEAN InsertHead,
            AsyncAllocateKIoBufferContext& WaitingAlloc
        );

        ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr RemoveTopOfList();

        VOID TimerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        BOOLEAN RestartTimerIfNeeded();

        ULONG GetAllocationTimeoutInMs()
        {
            return(_AllocationTimeoutInMs);
        }
        
    private:
        static const ULONG _ThrottleLinkageOffset;
        ULONG _AllocationTimeoutInMs;
        std::atomic<LONGLONG> _TotalAllocationLimit;
        LONGLONG _MaxAllocationLimit;
        LONG _PerStreamAllocation;

        std::mutex _Lock;
        KTimer::SPtr _Timer;
        BOOLEAN _TimerRunning;
        BOOLEAN _ShuttingDown;
        KNodeList<AsyncAllocateKIoBufferContext> _WaitingAllocsList;
        std::atomic<LONGLONG> _CurrentAllocations;
};

class OverlayStreamBase : public WrappedServiceBase
{
#include "PhysLogStream.h"
};

class OverlayStream;

class OverlayGlobalContext : public KAsyncGlobalContext
{
    K_FORCE_SHARED(OverlayGlobalContext);

public:
    OverlayGlobalContext(
        KActivityId ActivityId
        );

    static NTSTATUS Create(
        OverlayStream& OS,
        KAllocator& Allocator,
        ULONG AllocationTag,
        OverlayGlobalContext::SPtr& GlobalContext);
};

class OverlayStream : public OverlayStreamBase
{
    K_FORCE_SHARED(OverlayStream);

    public:
        OverlayStream(
            OverlayLog& OverlayLog,
            RvdLogManager& BaseLogManager,
            RvdLog& BaseSharedLog,
            const KtlLogStreamId& StreamId,
            const KGuid& DiskId,
            KString const * const Path,
            ULONG MaxRecordSize,
            LONGLONG StreamSize,
            ULONG StreamMetadataSize,
            ThrottledKIoBufferAllocator &ThrottledAllocator
            );

    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static NTSTATUS CreateUnderlyingService(
            WrappedServiceBase::SPtr& Context,
            ServiceWrapper& FreeService,
            ServiceWrapper::Operation& OperationOpen,
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        NTSTATUS StartServiceOpen(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr
        ) override ;

        NTSTATUS StartServiceClose(
            KAsyncContextBase* const ParentAsync,
            CloseCompletionCallback CloseCallbackPtr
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
        NTSTATUS TryAcquireRequestRef();
        VOID ReleaseRequestRef();

        //
        // This overlay container tracks the KTL shim objects using it
        //
        VOID
        AddKtlLogStream(
            KtlLogStreamKernel& StreamUser
        );

        VOID
        RemoveKtlLogStream(
            KtlLogStreamKernel& StreamUser
        );

        inline BOOLEAN IsClosed()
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
        
        inline ULONG GetMaxRecordSize()
        {
            return(_MaxRecordSize);
        }

        inline ULONG QueryMaxMetadataLength()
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

        inline ULONG GetThrottledAllocatorBytes()
        {
            return(_ThrottledAllocatorBytes);
        }

        inline BOOLEAN IsNextRecordFirstWrite()
        {
            return(_IsNextRecordFirstWrite);
        }

        inline VOID ResetIsNextRecordFirstWrite()
        {
            KInvariant(_IsNextRecordFirstWrite);
            _IsNextRecordFirstWrite = false;
        }

        inline VOID SetThrottledAllocatorBytes(
            ULONG ThrottledAllocatorBytes
        )
        {
            _ThrottledAllocatorBytes = ThrottledAllocatorBytes;
        }

        inline VOID SetDisableCoalescing(BOOLEAN Flag)
        {
            _DisableCoalescing = Flag;
        }
        inline BOOLEAN IsDisableCoalescing()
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
        inline ULONG GetSharedTimerDelay()
        {
            return(_SharedTimerDelay);
        }

        inline VOID SetSharedTimerDelay(ULONG Delay)
        {
            _SharedTimerDelay = Delay;
        }

        inline ULONG GetDedicatedTimerDelay()
        {
            return(_DedicatedTimerDelay);
        }

        inline VOID SetDedicatedTimerDelay(ULONG Delay)
        {
            _DedicatedTimerDelay = Delay;
        }

#endif
        inline OverlayGlobalContext::SPtr GetGlobalContext()
        {
            return(_GlobalContext);
        }

        static inline BOOLEAN IsStreamEmpty(
            RvdLogAsn LowAsn,
            RvdLogAsn HighAsn,
            RvdLogAsn TruncationAsn
        )
        {
            return( (LowAsn == HighAsn) && (HighAsn <= TruncationAsn) );
        }

        inline BOOLEAN IsStreamForLogicalLog()
        {
            return(_IsStreamForLogicalLog);
        }

        VOID SetSharedQuota(
            LONGLONG Quota
            )
        {
            _SharedLogQuota = Quota;
        }

        ULONGLONG GetStreamSize(
        )
        {
            return(_StreamSize);
        }

        LONGLONG GetSharedQuota(
        )
        {
            return(_SharedLogQuota);
        }

        VOID SetLastSharedLogStatus(
            NTSTATUS Status
        )
        {
            _LastSharedLogStatus = Status;
        }

        BOOLEAN IsUnderPressureToFlush();

        LONGLONG GetDedicatedWriteBytesOutstanding()
        {
            return _DedicatedWriteBytesOutstanding.load();
        }

        LONGLONG GetDedicatedWriteBytesOutstandingThreshold()
        {
            return(_DedicatedWriteBytesOutstandingThreshold);
        }

        VOID AddDedicatedWriteBytesOutstanding(
            ULONG NumberBytes
            )
        {
            _DedicatedWriteBytesOutstanding.fetch_add(NumberBytes);
        }

        VOID SubtractDedicatedWriteBytesOutstanding(
            ULONG NumberBytes
            )
        {
            _DedicatedWriteBytesOutstanding.fetch_sub(NumberBytes);
        }

        VOID SetDedicatedWriteBytesOutstandingThreshold(LONGLONG Number)
        {
            _DedicatedWriteBytesOutstandingThreshold = Number;
        }

        //
        // This is the delay time to use when debugging the scenario
        // where the shared or dedicated log is delayed to force
        // completions at different times.
        //
        static const ULONG DebugDelayTimeInMs = 250;

        NTSTATUS ComputeLogPercentageUsed(ULONG& PercentageUsed);

        NTSTATUS ComputeLogSizeAndSpaceRemaining(
            ULONGLONG& LogSize,
            ULONGLONG& SpaceRemaining
        );

        inline void SetLogicalLogTailOffset(KtlLogAsn TailOffset)
        {
            _LogicalLogTailOffset = TailOffset;
        }

        inline KtlLogAsn GetLogicalLogTailOffset()
        {
            return(_LogicalLogTailOffset);
        }

        inline void SetIfLargerLogicalLogTailOffset(KtlLogAsn TailOffset)
        {
            _LogicalLogTailOffset.SetIfLarger(TailOffset);
        }

        inline ULONGLONG GetLogicalLogLastVersion()
        {
            return(_LogicalLogLastVersion);
        }

        inline VOID SetIfLargerLogicalLogLastVersion(ULONGLONG Version)
        {
            // CONSIDER: Doing this in a way that is interlocked
            if (Version > _LogicalLogLastVersion)
            {
                _LogicalLogLastVersion = Version;
            }
        }

        inline NTSTATUS GetFailureStatus()
        {
            return(_FailureStatus);
        }

        inline void SetFailureStatus(NTSTATUS Status)
        {
            _FailureStatus = Status;
        }

        inline ULONG GetSharedMaximumRecordSize()
        {
            return(_SharedMaximumRecordSize);
        }

        inline void SetWriteOnlyToDedicated(BOOLEAN Flag)
        {
            _WriteOnlyToDedicated = Flag;
        }

        inline BOOLEAN GetWriteOnlyToDedicated()
        {
            return(_WriteOnlyToDedicated);
        }

        inline KtlLogAsn GetSharedTruncationAsn()
        {
            return(_SharedTruncationAsn);
        }

        inline VOID SetSharedTruncationAsn(KtlLogAsn TruncationAsn)
        {
            _SharedTruncationAsn = TruncationAsn;
        }

        inline VOID SetIfLargerSharedTruncationAsn(KtlLogAsn TruncationAsn)
        {
            _SharedTruncationAsn.SetIfLarger(TruncationAsn);
        }

        inline ULONGLONG GetSharedTruncationVersion(void)
        {
            return(_SharedTruncationVersion);
        }

        inline VOID UpdateSharedTruncationVersion(ULONGLONG Version)
        {
            K_LOCK_BLOCK(_SharedTruncationValuesLock)
            {
                if (_SharedTruncationVersion < Version)
                {
                    _SharedTruncationVersion = Version;
                }
            }
        }

        NTSTATUS CreateTruncateCompletedWaiter(
            KAsyncEvent::WaitContext::SPtr& WaitContext
        );

        VOID ResetTruncateCompletedEvent();
        
        inline KLogicalLogInformation::StreamBlockHeader* GetRecoveredLogicalLogHeader()
        {
            return(&_RecoveredLogicalLogHeader);
        }

        inline ULONG GetPeriodicFlushTimeInSec()
        {
            return(_PeriodicFlushTimeInSec);
        }

        inline ULONG GetPeriodicTimerIntervalInSec()
        {
            return(_PeriodicTimerIntervalInSec);
        }

#if defined(UDRIVER) || defined(UPASSTHROUGH)
        inline void SetPeriodicFlushTimeInSec(ULONG Time)
        {
            _PeriodicFlushTimeInSec = Time;
        }

        inline void SetPeriodicTimerIntervalInSec(ULONG Interval)
        {
            _PeriodicTimerIntervalInSec = Interval;
        }

        inline void SetPeriodicTimerTestDelayInSec(ULONG Seconds)
        {
            _PeriodicTimerTestDelayInSec = Seconds;
        }

        inline ULONG GetPeriodicTimerTestDelayInSec()
        {
            return(_PeriodicTimerTestDelayInSec);
        }
#endif

    private:

        VOID DeleteTailTruncatedRecords(
            BOOLEAN ForSharedLog,
            RvdLogAsn RecordAsn
        );

        NTSTATUS DetermineStreamTailAsn(
            KtlLogAsn& StreamTailAsn
            );

        class AsyncCopySharedToDedicatedContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCopySharedToDedicatedContext);

            public:
            AsyncCopySharedToDedicatedContext(
                OverlayStream& OStream,
                RvdLogStream& SharedLogStream,
                RvdLogStream& DedicatedLogStream
                );

                VOID
                StartCopySharedToDedicated(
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
                enum { Initial, ReadRecord, WriteRecord } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONGLONG _CopyVersion;
                KBuffer::SPtr _CopyMetadataBuffer;
                KIoBuffer::SPtr _CopyIoBuffer;
        };

        NTSTATUS
        CreateAsyncCopySharedToDedicatedContext(AsyncCopySharedToDedicatedContext::SPtr& Context);

        class AsyncCopySharedToBackupContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCopySharedToBackupContext);

            public:
                AsyncCopySharedToBackupContext(
                    OverlayStream& OStream,
                    RvdLogManager& LogManager,
                    RvdLogStream& SharedLogStream
                );

                VOID
                StartCopySharedToBackup(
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
                enum { Initial, CreateBackupLog, CreateBackupStream,
                      CopyRecords, ReadRecord, WriteRecord } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONGLONG _CopyVersion;
                KBuffer::SPtr _CopyMetadataBuffer;
                KIoBuffer::SPtr _CopyIoBuffer;
                static constexpr std::wstring_view _LogType = L"Winfab Backup Logical Log";
        };

        NTSTATUS
        CreateAsyncCopySharedToBackupContext(
            AsyncCopySharedToBackupContext::SPtr& Context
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

        inline void SetOpenCloseState(OpenCloseState State)
        {
            _State = State;
        }

        typedef KDelegate<VOID(
            OverlayStream& OverlayStream,
            OpenCloseState OldState,
            OpenCloseState NewState
            )> OpenServiceFSMCallout;

        VOID SetOpenServiceFSMCallout(OpenServiceFSMCallout Callout)
        {
            _OpenServiceFSMCallout = Callout;
        }

        OpenServiceFSMCallout _OpenServiceFSMCallout;

    protected:
        VOID OnServiceOpen() override ;
        VOID OnServiceClose() override ;
        VOID OnServiceReuse() override ;

    private:
        enum { Closed, Opened } _ObjectState;

        OpenCloseState _State;

        VOID AdvanceState(OpenCloseState NewState)
        {
            if (_OpenServiceFSMCallout)
            {
                _OpenServiceFSMCallout(*this, _State, NewState);
            }
            _State = NewState;
        }


        VOID
        DoCompleteOpen(
            NTSTATUS Status
            );

        VOID OpenServiceFSM(
            NTSTATUS Status
            );

        VOID CloseServiceFSM(
            NTSTATUS Status
            );

        VOID OpenServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID OpenServiceReadRecordCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID CloseServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID CheckThresholdNotifications(
            );

    //
    // Stream metadata read/write
    //
    public:
        class AsyncWriteMetadataContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncWriteMetadataContextOverlay);

            public:
                AsyncWriteMetadataContextOverlay(
                    OverlayStream& OStream
                    );

                VOID
                StartWriteMetadata(
                    const KIoBuffer::SPtr& IoBuffer,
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
                enum { Initial, OpenDedMBInfo, WriteMetadata, CloseDedMBInfo } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                BOOLEAN _RequestRefAcquired;
                NTSTATUS _LastStatus;
        };

        NTSTATUS
        CreateAsyncWriteMetadataContext(AsyncWriteMetadataContextOverlay::SPtr& Context);


        class AsyncReadMetadataContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncReadMetadataContextOverlay);

            public:
                AsyncReadMetadataContextOverlay(
                    OverlayStream& OStream
                    );

                VOID
                StartReadMetadata(
                    KIoBuffer::SPtr& IoBuffer,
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
                enum { Initial, OpenDedMBInfo, ReadMetadata, CloseDedMBInfo } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                BOOLEAN _RequestRefAcquired;
                NTSTATUS _LastStatus;
        };

        NTSTATUS
        CreateAsyncReadMetadataContext(AsyncReadMetadataContextOverlay::SPtr& Context);

        class AsyncIoctlContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncIoctlContextOverlay);

            public:
                AsyncIoctlContextOverlay(
                    OverlayStream& OStream,
                    RvdLog& DedicatedLogContainer
                    );

                VOID
                StartIoctl(
                    ULONG ControlCode,
                    KBuffer* const InBuffer,
                    ULONG& Result,
                    KBuffer::SPtr& OutBuffer,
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
                enum { Initial, Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONG _ControlCode;
                KBuffer::SPtr _InBuffer;
                ULONG* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality (reused)
                //
                BOOLEAN _RequestRefAcquired;
        };

        NTSTATUS
        CreateAsyncIoctlContext(AsyncIoctlContextOverlay::SPtr& Context);



    //
    // Interface to the stream should match that of the core logger
    //
    public:
        LONGLONG
        QueryLogStreamUsage() override ;

        VOID
        QueryLogStreamType(RvdLogStreamType& LogStreamType) override ;

        VOID
        QueryLogStreamId(RvdLogStreamId& LogStreamId) override ;

        NTSTATUS
        QueryRecordRange(
            RvdLogAsn* const LowestAsn,
            RvdLogAsn* const HighestAsn,
            RvdLogAsn* const LogTruncationAsn) override ;

        ULONGLONG QueryCurrentReservation() override ;

        NTSTATUS
        SetTruncationCompletionEvent(KAsyncEvent* const EventToSignal)
        {
            static_cast<void>(EventToSignal);
            KInvariant(false);
            return(STATUS_SUCCESS);
        }
        
        
        class AsyncDestagingWriteContextOverlay;

        class CoalesceRecords : public KObject<CoalesceRecords>, public KShared<CoalesceRecords>
        {
            K_FORCE_SHARED(CoalesceRecords);

            friend OverlayStream;

        public:
            class AsyncAppendOrFlushContext;

            CoalesceRecords(
                OverlayStream& OS,
                RvdLog& DedicatedLogContainer,
                RvdLogStream& DedicatedLogStream,
                ThrottledKIoBufferAllocator& ThrottledAllocator,
                KActivityId ActivityId,
                ULONG IoBufferSize,
                ULONG MetadataBufferSize,
                ULONG ReservedMetadataSize
                );

            //
            // Accessors
            //
#if defined(UDRIVER) || defined(UPASSTHROUGH)
            void DisablePeriodicFlush()
            {
                _PeriodicFlushInProgress = -1;
            }
#endif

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
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* PeriodicFlushContext
            )
            {
                _PeriodicFlushContext = PeriodicFlushContext;
            }

            __inline KTimer* GetPeriodicTimerContext()
            {
                return(_FlushTimer.RawPtr());
            }

            __inline OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* GetPeriodicFlushContext()
            {
                return(_PeriodicFlushContext.RawPtr());
            }

            inline void SetCloseFlushContext(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* CloseFlushContext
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
                K_FORCE_SHARED(AsyncFlushingRecordsContext);

                friend CoalesceRecords;

            public:
                AsyncFlushingRecordsContext(
                    OverlayStream& OS,
                    OverlayStream::CoalesceRecords& CR,
                    RvdLogStream& DedicatedLogStream
                );

                inline ULONGLONG GetStreamOffset()
                {
                    return(_StreamOffset);
                }

                inline ULONGLONG GetHighestOperationId()
                {
                    return(_HighestOperationId);
                }

                inline ULONG GetDataSize()
                {
                    return(_DataSize);
                }

                inline ULONGLONG GetIoBufferSize()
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

                ULONG CoalescingWriteCount()
                {
                    return(_CoalescingWrites.Count());
                }

                BOOLEAN IsCoalesceWritesEmpty()
                {
                    return(_CoalescingWrites.IsEmpty());
                }

                VOID AppendCoalescingWrite(
                    OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* Context
                )
                {
                    _CoalescingWrites.AppendTail(Context);
                }

                VOID CompleteFlushingAsyncs(
                    NTSTATUS Status
                );

                VOID StartFlushRecords(
                    ULONGLONG ReserveToUse,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);


            protected:
                VOID
                    OnStart(
                    ) override;

                VOID
                    OnReuse(
                    ) override;

                VOID
                    OnCompleted(
                    ) override;

                VOID
                    OnCancel(
                    ) override;

            private:
                enum { Initial, Flushing, CompletedWithError } _State;

            VOID FSMContinue(
                NTSTATUS Status
                );

            VOID OperationCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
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
                ULONGLONG _ReserveToUse;

                //
                // Members needed for functionality (reused)
                //
                KListEntry _FlushingListEntry;
                KNodeList<AsyncAppendOrFlushContext> _CoalescingWrites;
                ULONGLONG _StreamOffset;
                ULONGLONG _HighestOperationId;
                ULONG _DataSize;
                KBuffer::SPtr _MetadataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                BOOLEAN _RequestRefAcquired;
                RvdLogStream::AsyncWriteContext::SPtr _DedicatedWrite;
            };

            NTSTATUS CreateAsyncFlushingRecordsContext(
                AsyncFlushingRecordsContext::SPtr& Context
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
                K_FORCE_SHARED(AsyncAppendOrFlushContext);

                friend CoalesceRecords;

            public:
                AsyncAppendOrFlushContext(
                    OverlayStream& OS,
                    CoalesceRecords& CR,
                    RvdLog& DedicatedLogContainer,
                    RvdLogStream& DedicatedLogStream,
                    ThrottledKIoBufferAllocator& ThrottledAllocator
                    );

                VOID
                CompleteRequest(
                    NTSTATUS Status
                    );

                VOID
                StartAppend(
                    KBuffer& RecordMetadataBuffer,
                    KIoBuffer& RecordIoBuffer,
                    ULONGLONG ReserveToUse,
                    BOOLEAN ForceFlush,
                    KIoBuffer* CoalesceIoBuffer,
                    AsyncDestagingWriteContextOverlay& DestagingWriteContext,
                    // ParentAsync is always OverlayStream object to ensure proper ordering
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                VOID
                StartFlush(
                    BOOLEAN IsClosing,
                    // ParentAsync is always OverlayStream object to ensure proper ordering
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                inline BOOLEAN IsFlushContext()
                {
                    return(_AppendState == AppendState::AppendUnassigned);
                }
                
                inline BOOLEAN IsAppendContext()
                {
                    return(_AppendState == AppendState::AppendInitial);
                }

                inline VOID SetAsyncEvent()
                {
                    _AsyncEvent.SetEvent();
                }

                inline void SetDedicatedLogStream(RvdLogStream& Stream)
                {
                    _DedicatedLogStream = &Stream;
                }

                inline ULONGLONG GetStreamOffset()
                {
                    return(_LLSource.GetStreamOffset());
                }

                inline ULONGLONG GetVersion()
                {
                    return(_LLSource.GetVersion());
                }

                inline ULONG GetDataSize()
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
                VOID
                    OnStart(
                    ) override;


            protected:
                VOID
                    OnReuse(
                    ) override;

                VOID
                    OnCompleted(
                    ) override;

                VOID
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

                VOID AppendFSMContinue(
                    NTSTATUS Status
                    );

                VOID FlushFSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID WaitToRunContext(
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
                ULONGLONG _ReserveToUse;
                BOOLEAN _ForceFlush;
                KIoBuffer::SPtr _CoalesceIoBuffer;
                KSharedPtr<AsyncDestagingWriteContextOverlay> _DestagingWriteContext;

                // TODO: Move this into a config or make it a percentage
                static const ULONG _MaxBytesPaddingWhenUnderPressure = 32;

                // Flush
                BOOLEAN _IsClosing;

                //
                // Members needed for functionality (reused)
                //
                LLRecordObject _LLSource;
                ULONGLONG _ReserveBeingUsed;
                ULONG _KIoBufferAllocationOffset;

                RvdLogStream::AsyncWriteContext::SPtr _DedicatedWrite;
                RvdLogStream::AsyncReservationContext::SPtr _DedicatedReservation;

                KListEntry _CoalescingListEntry;
                KAsyncEvent _AsyncEvent;
                KAsyncEvent::WaitContext::SPtr _WaitContext;

                BOOLEAN _RequestRefAcquired;
            };

            NTSTATUS
            CreateAsyncAppendOrFlushContext(AsyncAppendOrFlushContext::SPtr& Context);

            class AsyncReadContextCoalesce : public AsyncReadContext
            {
                K_FORCE_SHARED(AsyncReadContextCoalesce);

                friend CoalesceRecords;

                public:
                    AsyncReadContextCoalesce(
                        OverlayStream& OS,
                        CoalesceRecords& CR
                        );

                    VOID
                    StartRead(
                        RvdLogAsn RecordAsn,
                        ULONGLONG* const Version,
                        KBuffer::SPtr& MetaDataBuffer,
                        KIoBuffer::SPtr& IoBuffer,
                        KAsyncContextBase* const ParentAsyncContext,
                        KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                    VOID
                    StartRead(
                        RvdLogAsn RecordAsn,
                        RvdLogStream::AsyncReadContext::ReadType Type,
                        RvdLogAsn* const ActualRecordAsn,
                        ULONGLONG* const Version,
                        KBuffer::SPtr& MetaDataBuffer,
                        KIoBuffer::SPtr& IoBuffer,
                        KAsyncContextBase* const ParentAsyncContext,
                        KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                    VOID
                    StartRead(
                        RvdLogAsn RecordAsn,
                        RvdLogStream::AsyncReadContext::ReadType Type,
                        RvdLogAsn* const ActualRecordAsn,
                        ULONGLONG* const Version,
                        KBuffer::SPtr& MetaDataBuffer,
                        KIoBuffer::SPtr& IoBuffer,
                        // ParentAsync is always OverlayStream object to ensure proper ordering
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

                    enum { Initial, PerformRead } _State;

                    VOID FSMContinue(
                        NTSTATUS Status
                        );

                    VOID OperationCompletion(
                        KAsyncContextBase* const ParentAsync,
                        KAsyncContextBase& Async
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
                    ULONGLONG* _Version;
                    KBuffer::SPtr* _MetaDataBuffer;
                    KIoBuffer::SPtr* _IoBuffer;

                    //
                    // Members needed for functionality (reused)
                    //
                    BOOLEAN _RequestRefAcquired;
            };

            NTSTATUS
            CreateAsyncReadContext(AsyncReadContextCoalesce::SPtr& Context);


            //
            class AsyncFlushAllRecordsForClose : public KAsyncContextBase
            {
                K_FORCE_SHARED(AsyncFlushAllRecordsForClose);

                friend CoalesceRecords;
                
                public:
                    AsyncFlushAllRecordsForClose(
                        OverlayStream& OS,
                        CoalesceRecords& CR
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

                    enum { Initial, PerformFinalFlush, WaitForFlushingRecords } _State;

                    VOID FSMContinue(
                        NTSTATUS Status
                        );

                    VOID OperationCompletion(
                        KAsyncContextBase* const ParentAsync,
                        KAsyncContextBase& Async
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
                    BOOLEAN _RequestRefAcquired;
            };

            NTSTATUS
            CreateAsyncFlushAllRecordsForClose(AsyncFlushAllRecordsForClose::SPtr& Context);

            VOID FlushAllRecordsForClose(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                KAsyncContextBase::CompletionCallback CallbackPtr);
            
#if defined(UDRIVER) || defined(UPASSTHROUGH)
            VOID ForcePeriodicFlush(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                KAsyncContextBase::CompletionCallback CallbackPtr);
#endif
            VOID RestartPeriodicTimer();

            ULONG ComputeIoBufferNeeded(
                ULONG RecordDataSize
            );

            inline BOOLEAN IsCurrentlyExecuting(AsyncAppendOrFlushContext& Async)
            {
                return(_CurrentlyExecuting == &Async);
            }

            inline VOID SetReserveToUse(ULONGLONG ReserveToUse)
            {
                _ReserveToUse = ReserveToUse;;
            }

            inline VOID AddReserveToUse(ULONGLONG ReserveToUse)
            {
                _ReserveToUse += ReserveToUse;;
            }

            inline VOID SubtractReserveToUse(ULONGLONG ReserveToUse)
            {
                _ReserveToUse -= ReserveToUse;;
            }

            inline ULONG GetDestinationDataSize()
            {
                return(_LLDestination.GetDataSize());
            }

            inline KLogicalLogInformation::StreamBlockHeader* GetDestinationStreamBlockHeader()
            {
                return(_LLDestination.GetStreamBlockHeader());
            }

            inline VOID UpdateDestinationHeaderInformation(
                ULONGLONG StreamOffset,
                ULONGLONG Version,
                ULONGLONG HeadTruncationPoint
                )
            {
                _LLDestination.UpdateHeaderInformation(StreamOffset, Version, HeadTruncationPoint);
            }

            inline VOID ClearDestination()
            {
                _LLDestination.Clear();
            }

            inline NTSTATUS ExtendDestinationIoBuffer(
                KIoBuffer& IoBuffer,
                ULONG IoBufferOffset,
                ULONG SizeToExtend
                )
            {
                NTSTATUS status;

                status = _LLDestination.ExtendIoBuffer(IoBuffer,
                                                       IoBufferOffset,
                                                       SizeToExtend);
                return(status);
            }

            inline BOOLEAN DestinationCopyFrom(
                LLRecordObject& Source
                )
            {
                BOOLEAN b;

                b = _LLDestination.CopyFrom(Source);

                return(b);
            }

            inline ULONG GetDestinationFullRecordSpaceLeft()
            {
                return(_MaxCoreLoggerRecordSize - _IoBufferX->QuerySize());
            }

            inline VOID SetRecordMarkerPlusOne(
                ULONG Marker
                )
            {
                _LLDestination.SetRecordMarkerPlusOne(Marker);
            }

            inline ULONGLONG GetDestinationStreamOffset()
            {
                return(_LLDestination.GetStreamOffset());
            }

            inline ULONG GetSpaceLeftInDestination()
            {
                return(_LLDestination.GetSpaceLeftInDestination());
            }

            inline ULONG GetIoBufferOffsetInDestination()
            {
                return(_LLDestination.GetIoBufferOffsetInDestination());
            }

            inline AsyncFlushingRecordsContext::SPtr GetFlushingRecordsContext()
            {
                return(_FlushingRecordsContext);
            }

            inline VOID ResetFlushingRecordsContext()
            {
                _FlushingRecordsContext = nullptr;
            }

            inline ULONGLONG GetReserveToUse()
            {
                return(_ReserveToUse);
            }

            inline ULONG GetWaitingCoalescingWritesCount()
            {
                return(_WaitingCoalescingWrites.Count());
            }

            inline BOOLEAN IsClosing()
            {
                return(_IsClosing);
            }

            inline VOID SetIsClosing()
            {
                _IsClosing = true;
            }

            inline VOID CancelFlushTimer()
            {
                _FlushTimer->Cancel();
            }

            inline VOID StartFinalFlush(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                KAsyncContextBase::CompletionCallback CallbackPtr)
            {
                _CloseFlushContext->StartFlush(_IsClosing, CallbackPtr);                
            }

            inline BOOLEAN IsFlushingRecordsEmpty()
            {
                return(_FlushingRecords.IsEmpty());
            }

            inline ULONG FlushingRecordsCount()
            {
                return(_FlushingRecords.Count());
            }

            inline NTSTATUS CreateFlushingRecordsWaitContext(
                KAsyncEvent::WaitContext::SPtr& Wait
                )
            {
                NTSTATUS status;
                
                status = _FlushingRecordsFlushed.CreateWaitContext(GetThisAllocationTag(),
                                                                   GetThisAllocator(),
                                                                   Wait);
                return(status);
            }
            
            void InsertCurrentFlushingRecordsContext();

            void RemoveFlushingRecordsContext(
                NTSTATUS Status,
                AsyncFlushingRecordsContext& FlushingRecordsContext
                        );

            void RemoveAllFailedFlushingRecordsContext();

            NTSTATUS FindDataInFlushingRecords(
                RvdLogAsn& RecordAsn,
                RvdLogStream::AsyncReadContext::ReadType Type,
                ULONGLONG& Version,
                KBuffer::SPtr& MetaDataBuffer,
                KIoBuffer::SPtr& IoBuffer
            );
            
            VOID StartPeriodicFlush();

        private:
            //
            // Internal routines
            //
            NTSTATUS Initialize(
                );

            NTSTATUS PrepareRecordForWrite();

            VOID Clear();

            VOID AddWriteToWaitingList(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
            );

            VOID RemoveWriteFromWaitingList(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
                );

            VOID AddWriteToIndependentList(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
            );

            VOID RemoveWriteFromIndependentList(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
                );

            VOID StartNextWrite(
                );

            VOID CompleteFlushingAsyncs(
                NTSTATUS Status
                );

            VOID PeriodicTimerCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
                );

            VOID PeriodicFlushCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
                );


        private:
            OverlayStream::SPtr _OverlayStream;
            RvdLog::SPtr _DedicatedLogContainer;
            RvdLogStream::SPtr  _DedicatedLogStream;
            ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;
            KActivityId _ActivityId;

            ULONG _PeriodicFlushCounter;
            BOOLEAN _IsFlushTimerActive;
            BOOLEAN _RestartPeriodicFlushTimer;

            KTimer::SPtr _FlushTimer;
            std::atomic<LONG> _PeriodicFlushInProgress;
            std::atomic<LONG> _PeriodicFlushOnCompletion;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr _PeriodicFlushContext;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr _CloseFlushContext;

            std::mutex _ListLock;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* _CurrentlyExecuting;
            OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* _LastExecuting;
            static const ULONG _CoalescingLinkageOffset;
            KNodeList<AsyncAppendOrFlushContext> _WaitingCoalescingWrites;
            BOOLEAN _IsClosing;

            AsyncFlushingRecordsContext::SPtr _FlushingRecordsContext;
            AsyncFlushAllRecordsForClose::SPtr _FlushAllRecordsForClose;

            ULONG _MaxCoreLoggerRecordSize;

            KAsyncEvent _AlwaysSetEvent;
            std::mutex _FRListLock;
            static const ULONG _FlushingRecordsLinkageOffset;
            ULONG _FailedFlushingRecordCount;
            KNodeList<AsyncFlushingRecordsContext> _FlushingRecords;
            KAsyncEvent _FlushingRecordsFlushed;
            KNodeList<AsyncAppendOrFlushContext> _IndependentWrites;

            //
            // Currently coalescing record
            //
            LLRecordObject _LLDestination;
            KBuffer::SPtr _MetadataBufferX;
            KIoBuffer::SPtr _IoBufferX;
            ULONG _ReservedMetadataSize;
            ULONG _MetadataBufferSize;
            ULONG _OffsetToDataLocation;
            ULONGLONG _ReserveToUse;
        };

        NTSTATUS CreateCoalesceRecords(
            CoalesceRecords::SPtr& Context,
            ULONG IoBufferSize,
            ULONG MetadataBufferSize,
            ULONG ReservedMetadataSize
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
            K_FORCE_SHARED(AsyncDestagingWriteContextOverlay);

            friend OverlayStream;
            friend OverlayLog;

            public:
                static NTSTATUS Create(
                    AsyncDestagingWriteContextOverlay::SPtr& Context,
                    KAllocator& Allocator,
                    ULONG AllocationTag,
                    KActivityId ActivityId
                    );

                AsyncDestagingWriteContextOverlay(
                    OverlayStream& OStream,
                    ThrottledKIoBufferAllocator& ThrottledAllocator,
                    RvdLogStream& SharedLogStream,
                    RvdLog& DedicatedLogContainer,
                    RvdLogStream& DedicatedLogStream
                    );

                static LONG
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

                VOID SetOrResetTruncateOnCompletion(BOOLEAN DoTruncate)
                {
                    _TruncateOnDedicatedCompletion = DoTruncate;
                }
                                
                static inline ULONG
                GetDedicatedLinksOffset() { return FIELD_OFFSET(AsyncDestagingWriteContextOverlay, _DedicatedTableEntry); };

                static inline ULONG
                GetSharedLinksOffset() { return FIELD_OFFSET(AsyncDestagingWriteContextOverlay, _SharedTableEntry); };

                inline RvdLogAsn GetRecordAsn()
                {
                    return(_RecordAsn);
                }

                inline void SetRecordAsn(RvdLogAsn RecordAsn)
                {
                    _RecordAsn = RecordAsn;
                }

                void SetDedicatedCoalescedEvent()
                {
                    _DedicatedCoalescedEvent.SetEvent();
                }

                VOID
                StartReservedWrite(
                    ULONGLONG ReserveToUse,
                    RvdLogAsn RecordAsn,
                    ULONGLONG Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    BOOLEAN ForceFlush,
                    AsyncWriteContextOverlay& ParentAsyncContext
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
                VOID OnStartContinue();

                VOID OnStartAllocateBuffer();

                VOID DedicatedWriteCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DedicatedFlushCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID SharedWriteCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID SharedWriteCompletion2(
                    NTSTATUS Status
                    );

                VOID SharedWriteCompletionAfterEventSet(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID ProcessWriteCompletion(
                    BOOLEAN SharedWriteCompleted,
                    NTSTATUS Status
                    );

                VOID
                ReservationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID
                AllocateKIoBufferCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID
                ReservationCompletionWorker(
                    NTSTATUS Status
                    );

                VOID
                DedicatedTimerWaitCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID
                SharedTimerWaitCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID
                SharedLogFullTimerWaitCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );
                
                BOOLEAN
                ShouldSendToSharedStream(
                    );

                ULONGLONG
                NumberBytesForWrite()
                {
                    return( (_SharedIoBuffer ? _SharedIoBuffer->QuerySize() : 0) +
                            (_MetaDataBuffer ? _MetaDataBuffer->QuerySize() : 0) );
                }

                ULONG GetDataSize()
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
                ULONGLONG _ReserveToUse;
                RvdLogAsn _RecordAsn;
                ULONGLONG _Version;
                KBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _SharedIoBuffer;
                KIoBuffer::SPtr _DedicatedIoBuffer;
                BOOLEAN _ForceFlush;

                //
                // Members needed for functionality (reused)
                //
                RvdLogStream::AsyncWriteContext::SPtr _DedicatedWrite;
                RvdLogStream::AsyncWriteContext::SPtr _SharedWrite;
                std::atomic<LONG> _CompletedToCaller;
                std::atomic<LONG> _AsyncsOutstanding;
                NTSTATUS _DedicatedCompletionStatus;
                KSharedPtr<AsyncWriteContextOverlay> _CallerAsync;
                KTimer::SPtr _SharedLogFullTimer;
                static const ULONG _SharedLogFullRetryTimerInMs = 3 * 1000;
                ULONG _SharedLogFullRetries;
                
                KTableEntry _DedicatedTableEntry;
                KTableEntry _SharedTableEntry;

                KtlLogAsn _LogicalLogTailOffset;
                BOOLEAN _RequestRefAcquired;
                RvdLogStream::AsyncReservationContext::SPtr _DedicatedReservation;
                BOOLEAN _IsTruncateTailWrite;
                BOOLEAN _IsMarkedEndOfRecord;
                ULONGLONG _TotalNumberBytesToWrite;
                ULONG _IoBufferSize;

                KListEntry _ThrottleListEntry;
                ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr _AllocateKIoBuffer;
                KIoBuffer::SPtr _CoalesceIoBuffer;

#if DBG
                KTimer::SPtr _SharedTimer;
                KTimer::SPtr _DedicatedTimer;
#endif
                BOOLEAN _SendToShared;
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext::SPtr _AppendFlushContext;

                ULONG _DataSize;

                RvdLogAsn _TruncationPendingAsn;

                NTSTATUS _SharedCompletionStatus;
                KAsyncEvent _DedicatedCoalescedEvent;
                KAsyncEvent::WaitContext::SPtr _DedicatedCoalescedWaitContext;
                BOOLEAN _TruncateOnDedicatedCompletion;
        };

        NTSTATUS
        CreateAsyncDestagingWriteContext(AsyncDestagingWriteContextOverlay::SPtr& Context);

        NTSTATUS
        CreateAsyncDestagingWriteContextObject(AsyncDestagingWriteContextOverlay::SPtr& Context);

        VOID UnthrottleWritesIfPossible(
            BOOLEAN ReleaseOne
            );

        BOOLEAN ThrottleWriteIfNeeded(
            OverlayStream::AsyncDestagingWriteContextOverlay& DestagingWriteContext
            );

        NTSTATUS
        AddDestagingWrite(
            KNodeTable<AsyncDestagingWriteContextOverlay>* WriteTable,
            AsyncDestagingWriteContextOverlay& DestagingWrite
        );

        NTSTATUS
        RemoveDestagingWrite(
            KNodeTable<AsyncDestagingWriteContextOverlay>* WriteTable,
            AsyncDestagingWriteContextOverlay& DestagingWrite
        );

        RvdLogAsn
        SetTruncationPending(
            KNodeTable<AsyncDestagingWriteContextOverlay>& WriteTable,
            RvdLogAsn TruncationPendingAsn
        );

        RvdLogAsn
        GetLowestDestagingWriteAsn(
            KNodeTable<AsyncDestagingWriteContextOverlay>& WriteTable
        );

        BOOLEAN
        IsAsnInDestagingList(
            KNodeTable<AsyncDestagingWriteContextOverlay>& WriteTable,
            RvdLogAsn Asn
            );


        VOID FreeKIoBuffer(
            KActivityId ActivityId,
            ULONG Size);

        inline KNodeTable<AsyncDestagingWriteContextOverlay>* GetOutstandingDedicatedWriteTable()
        {
            return(&_OutstandingDedicatedWriteTable);
        }

        inline KNodeTable<AsyncDestagingWriteContextOverlay>* GetOutstandingSharedWriteTable()
        {
            return(&_OutstandingSharedWriteTable);
        }

    public:     
        class AsyncWriteContextOverlay : public AsyncWriteContext
        {
            K_FORCE_SHARED(AsyncWriteContextOverlay);

            public:
                AsyncWriteContextOverlay(
                    OverlayStream& OStream
                    );

                VOID
                StartWrite(
                    BOOLEAN LowPriorityIO,
                    RvdLogAsn RecordAsn,
                    ULONGLONG Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartWrite(
                    RvdLogAsn RecordAsn,
                    ULONGLONG Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartReservedWrite(
                    ULONGLONG ReserveToUse,
                    RvdLogAsn RecordAsn,
                    ULONGLONG Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartReservedWrite(
                    ULONGLONG ReserveToUse,
                    RvdLogAsn RecordAsn,
                    ULONGLONG Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    ULONGLONG& LogSize,
                    ULONGLONG& LogSpaceRemaining,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartReservedWrite(
                    BOOLEAN LowPriorityIO,
                    ULONGLONG ReserveToUse,
                    RvdLogAsn RecordAsn,
                    ULONGLONG Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                VOID
                StartReservedWrite(
                    ULONGLONG ReserveToUse,
                    RvdLogAsn RecordAsn,
                    ULONGLONG Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    BOOLEAN ForceFlush,
                    BOOLEAN * const SendToShared,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                VOID
                CompleteRequest(
                    NTSTATUS Status
                );

                inline void SetSendToShared(
                    BOOLEAN SendToShared
                )
                {
                    if (_SendToShared)
                    {
                        *_SendToShared = SendToShared;
                    }
                }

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
                enum { Initial, WriteToDestaging, Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Parameters to api
                //
                ULONGLONG _ReserveToUse;
                RvdLogAsn _RecordAsn;
                ULONGLONG _Version;
                KBuffer::SPtr _MetaDataBuffer;
                KIoBuffer::SPtr _IoBuffer;
                BOOLEAN* _SendToShared;
                BOOLEAN _ForceFlush;
                ULONGLONG* _LogSize;
                ULONGLONG* _LogSpaceRemaining;

                //
                // Members needed for functionality (reused)
                //
                OverlayStream::AsyncDestagingWriteContextOverlay::SPtr _DestagingWrite;
                BOOLEAN _RequestRefAcquired;
        };

        NTSTATUS
        CreateAsyncWriteContext(AsyncWriteContext::SPtr& Context) override ;

        class AsyncReadContextOverlay : public AsyncReadContext
        {
            K_FORCE_SHARED(AsyncReadContextOverlay);

            public:
                AsyncReadContextOverlay(
                    OverlayStream& OStream,
                    OverlayStream::CoalesceRecords* CoalesceRecords,
                    RvdLogStream& SharedLogStream,
                    RvdLog& DedicatedLogContainer,
                    RvdLogStream& DedicatedLogStream
                    );

                VOID
                StartRead(
                    RvdLogAsn RecordAsn,
                    ULONGLONG* const Version,
                    KBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                VOID
                StartRead(
                    RvdLogAsn RecordAsn,
                    RvdLogStream::AsyncReadContext::ReadType Type,
                    RvdLogAsn* const ActualRecordAsn,
                    ULONGLONG* const Version,
                    KBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                VOID
                StartRead(
                    RvdLogAsn RecordAsn,
                    RvdLogStream::AsyncReadContext::ReadType Type,
                    RvdLogAsn* const ActualRecordAsn,
                    ULONGLONG* const Version,
                    KBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    BOOLEAN* const ReadFromDedicated,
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
                NTSTATUS
                DetermineRecordLocation(
                    BOOLEAN& ReadFromDedicated,
                    RvdLogAsn& AsnToRead,
                    RvdLogStream::AsyncReadContext::ReadType& ReadType
                    );

                NTSTATUS TrimLogicalLogRecord(
                    ULONGLONG& RecordStreamOffset,
                    ULONG& RecordFullDataSize,
                    ULONG& RecordTrimmedDataSize
                    );

                enum { Initial, ReadFromShared, ReadFromDedicated,
                       InitialCoalesce, ReadFromCoalesceBuffersExactContaining, ReadFromCoalesceDedicatedExactContaining,
                       VerifyRecord } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONGLONG* _VersionPtr;
                RvdLogAsn _ActualRecordAsnLocal;
                ULONGLONG _VersionLocal;
                KBuffer::SPtr* _MetaDataBuffer;
                KIoBuffer::SPtr* _IoBuffer;
                BOOLEAN* _ReadFromDedicated;

                //
                // Members needed for functionality (reused)
                //
                RvdLogAsn _AsnToRead;
                RvdLogStream::AsyncReadContext::SPtr _DedicatedRead;
                RvdLogStream::AsyncReadContext::SPtr _SharedRead;
                ULONGLONG _LogicalLogTailOffset;
                BOOLEAN _RequestRefAcquired;

                CoalesceRecords::AsyncReadContextCoalesce::SPtr _CoalesceRead;

                //
                // Number of times a read will be retried in case a
                // race condition causes a read error
                //
                const static ULONG _TryAgainRetries = 3;
                ULONG _TryAgainCounter;
        };

        NTSTATUS
        CreateAsyncReadContext(AsyncReadContext::SPtr& Context) override ;


        class AsyncMultiRecordReadContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncMultiRecordReadContextOverlay);

        public:
            AsyncMultiRecordReadContextOverlay(
                OverlayStream& OStream,
                RvdLog& DedicatedLogContainer
                );

            VOID
                StartRead(
                RvdLogAsn RecordAsn,
                KIoBuffer& MetaDataBuffer,
                KIoBuffer& IoBuffer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr);

        protected:
            VOID
                OnStart(
                ) override;

            VOID
                OnReuse(
                ) override;

            VOID
                OnCompleted(
                ) override;

            VOID
                OnCancel(
                ) override;

        private:
            enum { Initial, ReadFirstRecord, ReadSubsequentRecords, Completed } _State;

            VOID FSMContinue(
                NTSTATUS Status
                );

            VOID OperationCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
                );

        NTSTATUS
        VerifyRecordAndGatherStreamBlock(
            KIoBuffer& IoBuffer,
            KBuffer& MetadataBuffer,
            KLogicalLogInformation::MetadataBlockHeader*& RecordMetadataHeader,
            KLogicalLogInformation::StreamBlockHeader*& RecordStreamBlockHeader,
            ULONG& DataSizeInRecord,
            ULONG& DataOffsetInRecordMetadata
            );

        private:
            //
            // General members
            //
            static const ULONG _MinimumFirstReadCompleteSize = ((128 * 1024) - 0x110);   // TODO: Pick a number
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
            PUCHAR _MetadataBufferPtr;
            ULONG _MetadataBufferSizeLeft;
            ULONG _OffsetToDataLocation;
            PUCHAR _IoBufferPtr;
            ULONG _IoBufferSizeLeft;
            ULONG _TotalSize;

            OverlayStreamBase::AsyncReadContext::SPtr _UnderlyingRead;
            KBuffer::SPtr _RecordMetadataBuffer;
            KIoBuffer::SPtr _RecordIoBuffer;
            RvdLogAsn _ActualRecordAsn;
            ULONGLONG _ActualRecordVersion;
            RvdLogAsn _NextRecordAsn;

            BOOLEAN _RequestRefAcquired;
        };

        NTSTATUS
        CreateAsyncMultiRecordReadContextOverlay(AsyncMultiRecordReadContextOverlay::SPtr& Context);

        NTSTATUS
        QueryRecordAndVerifyCompleted(
            BOOLEAN ForSharedLog,
            RvdLogAsn& RecordAsn,
            RvdLogStream::AsyncReadContext::ReadType Type,
            ULONGLONG* const Version,
            RvdLogStream::RecordDisposition* const Disposition,
            ULONG* const IoBufferSize,
            ULONGLONG* const DebugInfo1);

        NTSTATUS
        QueryRecord(
            RvdLogAsn RecordAsn,
            ULONGLONG* const Version,
            RvdLogStream::RecordDisposition* const Disposition,
            ULONG* const IoBufferSize = nullptr,
            ULONGLONG* const DebugInfo1 = nullptr) override;

        NTSTATUS
        QueryRecord(
            RvdLogAsn& RecordAsn,
            RvdLogStream::AsyncReadContext::ReadType Type,
            ULONGLONG* const Version,
            RvdLogStream::RecordDisposition* const Disposition,
            ULONG* const IoBufferSize = nullptr,
            ULONGLONG* const DebugInfo1 = nullptr) override;

        NTSTATUS
        QueryRecords(
            RvdLogAsn LowestAsn,
            RvdLogAsn HighestAsn,
            KArray<RvdLogStream::RecordMetadata>& ResultsArray) override ;

        NTSTATUS
        DeleteRecord(
            RvdLogAsn RecordAsn,
            ULONGLONG Version) override;

        VOID
        TruncateSharedStreamIfPossible(
            RvdLogAsn DesiredTruncationPoint,
            ULONGLONG Version
            );

        VOID
        Truncate(RvdLogAsn TruncationPoint, RvdLogAsn PreferredTruncationPoint) override;

        VOID
        TruncateBelowVersion(RvdLogAsn TruncationPoint, ULONGLONG Version) override;

        class AsyncReservationContextOverlay : public AsyncReservationContext
        {
            K_FORCE_SHARED(AsyncReservationContextOverlay);

            public:
                AsyncReservationContextOverlay(
                    OverlayStream& OStream
                    );

                VOID
                StartUpdateReservation(
                    LONGLONG Delta,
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
                enum { Initial, ReserveFromDedicated, Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayStream::SPtr _OverlayStream;

                //
                // Parameters to api
                //
                LONGLONG _Delta;

                //
                // Members needed for functionality (reused)
                //
                RvdLogStream::AsyncReservationContext::SPtr _DedicatedReservation;
                BOOLEAN _RequestRefAcquired;
        };

        NTSTATUS
        CreateUpdateReservationContext(AsyncReservationContext::SPtr& Context) override ;

    private:
        //
        // Configuration
        //
        OverlayGlobalContext::SPtr _GlobalContext;

        RvdLogManager::SPtr _BaseLogManager;
        RvdLog::SPtr _BaseSharedLog;

        KGuid _DiskId;
        KString::CSPtr _Path;
        ULONG _MaxRecordSize;
        LONGLONG _StreamSize;
        ULONG _StreamMetadataSize;

        ULONG _PeriodicFlushTimeInSec;
        ULONG _PeriodicTimerIntervalInSec;

#if defined(UDRIVER) || defined(UPASSTHROUGH)
        ULONG _PeriodicTimerTestDelayInSec;
#endif

        BOOLEAN _IsStreamForLogicalLog;
        KtlLogAsn _LogicalLogTailOffset;
        ULONGLONG _LogicalLogLastVersion;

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

        std::atomic<LONGLONG> _ApplicationBytesWritten{0};
        std::atomic<LONGLONG> _SharedBytesWritten{0};
        std::atomic<LONGLONG> _DedicatedBytesWritten{0};
        
        //
        // Write processor values
        //
        BOOLEAN _IsNextRecordFirstWrite;
#if DBG
        ULONG _SharedTimerDelay;
        ULONG _DedicatedTimerDelay;
#endif
        ULONG _SharedMaximumRecordSize;
        KtlLogAsn _SharedTruncationAsn;
        ULONGLONG _SharedTruncationVersion;

        NTSTATUS _FailureStatus;
        BOOLEAN _WriteOnlyToDedicated;
        BOOLEAN _DisableCoalescing;

        NTSTATUS _LastSharedLogStatus;

        CoalesceRecords::SPtr _CoalesceRecords;

        std::mutex _SharedTruncationValuesLock;

        std::mutex _Lock;
        KNodeTable<AsyncDestagingWriteContextOverlay> _OutstandingDedicatedWriteTable;
        KNodeTable<AsyncDestagingWriteContextOverlay> _OutstandingSharedWriteTable;
        AsyncDestagingWriteContextOverlay::SPtr _WriteTableLookupKey;


        // Throttling
        LONG _StreamAllocation;
        LONGLONG _SharedLogQuota;
        std::atomic<LONGLONG> _DedicatedWriteBytesOutstanding;
        LONGLONG _DedicatedWriteBytesOutstandingThreshold;   // TODO: Make configurable
        
        
        KNodeList<AsyncDestagingWriteContextOverlay> _ThrottledWritesList;
        std::mutex _ThrottleWriteLock;
        ULONG _ThrottledAllocatorBytes;

        KAsyncEvent _SharedTruncationEvent;
        
        //
        // Open work
        //
        RvdLogManager::AsyncOpenLog::SPtr _OpenDedicatedLog;
        RvdLog::AsyncOpenLogStreamContext::SPtr _OpenStream;
        RvdLog::AsyncDeleteLogStreamContext::SPtr _DeleteStream;
        AsyncCopySharedToDedicatedContext::SPtr _CopySharedToDedicated;
        AsyncCopySharedToBackupContext::SPtr _CopySharedToBackup;
        NTSTATUS _FinalStatus;

        RvdLogStream::AsyncReadContext::SPtr _TailReadContext;
        KBuffer::SPtr _TailMetadataBuffer;
        KIoBuffer::SPtr _TailIoBuffer;
        
        RvdLogStream::AsyncReadContext::SPtr _LastReadContext;
        KBuffer::SPtr _LastMetadataBuffer;
        KIoBuffer::SPtr _LastIoBuffer;
        ULONGLONG _LastVersion;
        RvdLogAsn _LastDedicatedAsn;
        RvdLogAsn _FirstSharedAsn;
        
        KLogicalLogInformation::StreamBlockHeader _RecoveredLogicalLogHeader;
        BOOLEAN _GateAcquired;
        KSharedPtr<LogStreamOpenGateContext> _OpenGateContext;
        
    public:
        static const ULONG _ThrottleLinkageOffset;      
};

class OverlayLog;
class OverlayLogFreeService;

class OverlayStreamFreeService : public ServiceWrapper
{
    K_FORCE_SHARED(OverlayStreamFreeService);

    public:
        OverlayStreamFreeService(
            KtlLogStreamId& StreamId,
            KGuid DiskId,
            KString const * const Path,
            ULONG MaxRecordSize,
            LONGLONG StreamSize,
            ULONG StreamMetadataSize
            );

        BOOLEAN IsOpened()
        {
            return(GetObjectState() == ServiceWrapper::Opened);
        }

        static LONG CompareRoutine(
            KtlLogStreamId Left,
            KtlLogStreamId Right
            )
        {
            GUID leftGuid = Left.Get();
            GUID rightGuid = Right.Get();
            ULONG64 leftHi = *((PULONG64)&leftGuid);
            ULONG64 leftLo = *((PULONG64)((PUCHAR)&leftGuid + 8));
            ULONG64 rightHi = *((PULONG64)&rightGuid);
            ULONG64 rightLo = *((PULONG64)((PUCHAR)&rightGuid + 8));

            // -1 if Left < Right
            // +1 if Left > Right
            //  0 if Left == Right
            if (leftHi < rightHi)
            {
                return(-1);
            } else if (leftHi > rightHi) {
                return(+1);
            } else {
                if (leftLo < rightLo)
                {
                    return(-1);
                } else if (leftLo > rightLo) {
                    return(+1);
                }
            }
            return(0);
        }

        //
        // These manage the ref count for the number of times users are
        // referencing this while on the global list of streams.
        //
        VOID
        IncrementOnListCount(
            );

        BOOLEAN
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

        inline VOID SetLCMBEntryIndex(ULONG Index)
        {
            KInvariant(_LCMBEntryIndex == (ULONG)-1);
            KInvariant(Index != (ULONG)-1);
            _LCMBEntryIndex = Index;
        }

        inline ULONG GetLCMBEntryIndex()
        {
            return(_LCMBEntryIndex);
        }

        inline VOID SetStreamConfiguration(
            ULONG MaxRecordSize,
            LONGLONG StreamSize,
            ULONG StreamMetadataSize
        )
        {
            _MaxRecordSize = MaxRecordSize;
            _StreamSize = StreamSize;
            _StreamMetadataSize = StreamMetadataSize;
        }

        inline ULONG GetMaxRecordSize()
        {
            KInvariant(_MaxRecordSize != (ULONG)-1);

            return(_MaxRecordSize);
        }

        inline LONGLONG GetStreamSize()
        {
            KInvariant(_StreamSize != (ULONG)-1);

            return(_StreamSize);
        }

        inline ULONG GetStreamMetadataSize()
        {
            KInvariant(_StreamMetadataSize != (ULONG)-1);

            return(_StreamMetadataSize);
        }

        inline VOID SetSharedQuota(
            LONGLONG Quota
            )
        {
            _SharedLogQuota = Quota;
        }

        inline LONGLONG GetSharedQuota(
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
            K_FORCE_SHARED(AsyncInitializeStreamContext);

            friend OverlayStreamFreeService;

            public:
                AsyncInitializeStreamContext(
                    OverlayStreamFreeService& OS
                );

                KActivityId GetActivityId()
                {
                    return((KActivityId)_StreamId.Get().Data1);
                }

            private:
                VOID
                StartInitializeStream(
                    RvdLogManager& LogManager,
                    RvdLog& SharedLog,
                    SharedLCMBInfoAccess& LCMBInfo,
                    KGuid& DiskId,
                    KString const * const Path,
                    const RvdLogStreamType LogStreamType,
                    KtlLogStreamId& StreamId,
                    ULONG MaxRecordSize,
                    LONGLONG StreamSize,
                    ULONG StreamMetadataSize,
                    KString const * const Alias,
                    DWORD Flags,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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

                ULONGLONG DedicatedContainerSizeFudgeFactor(
                    ULONGLONG BaseSize
                    )
                {
                    return(BaseSize / 4);    // TODO: we need to make this more intelligent
                }

                enum { Initial,
                       AllocateResources, UpdateSharedMetadata, CreateSharedStream,
                       CreateDedicatedContainer, CreatedDedicatedMetadata, CreateDedicatedStream, MarkStreamCreated,
                       WaitForDedicatedContainerClose,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONG _MaxRecordSize;
                LONGLONG _StreamSize;
                ULONG _StreamMetadataSize;
                KString::CSPtr _Alias;
                KString::CSPtr _Path;
                RvdLogStreamType _LogStreamType;
                DWORD _Flags;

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

                ULONG _LCMBEntryIndex;

                KAsyncEvent _DedicatedLogShutdownEvent;
                KAsyncEvent::WaitContext::SPtr _DedicatedLogShutdownWait;
        };

        NTSTATUS
        CreateAsyncInitializeStreamContext(
            AsyncInitializeStreamContext::SPtr& Context
            );

    public:

        //
        // This async is used to delete a Stream and
        // metadata info file
        //
        class AsyncDeleteStreamContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncDeleteStreamContext);

            friend OverlayStreamFreeService;

            public:
                AsyncDeleteStreamContext(
                    OverlayStreamFreeService& OS
                );

                VOID
                StartDeleteStream(
                    RvdLogManager& LogManager,
                    RvdLog* const SharedLog,
                    SharedLCMBInfoAccess* const LCMBInfo,
                    KGuid& DiskId,
                    KString const * const Path,
                    KtlLogStreamId& StreamId,
                    ULONG LCMBEntryIndex,
                    ULONG StreamMetadataSize,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                enum { Initial,
                       AllocateResources, UpdateSharedMetadata1, DeleteDedMBInfo, DeleteDedicatedContainer,
                       DeleteSharedStream, UpdateSharedMetadata2,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONG _LCMBEntryIndex;
                ULONG _StreamMetadataSize;

                //
                // Members needed for functionality
                //
                RvdLogManager::AsyncDeleteLog::SPtr _DeleteLogContext;
                RvdLog::AsyncDeleteLogStreamContext::SPtr _DeleteStreamContext;
                DedicatedLCMBInfoAccess::SPtr _DedMBInfo;
                SharedLCMBInfoAccess::AsyncUpdateEntryContext::SPtr _UpdateEntryContext;
        };

        static NTSTATUS
        CreateAsyncDeleteStreamContext(
            AsyncDeleteStreamContext::SPtr& Context,
            KAllocator& Allocator,
            ULONG AllocationTag
            );

    private:
    //
    // Free Service mangement definitions
    //
        VOID
        OpenToCloseTransitionCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        NTSTATUS
        OpenToCloseTransitionWorker(
            NTSTATUS Status,
            ServiceWrapper::Operation& Op,
            KAsyncServiceBase::CloseCompletionCallback CloseCompletion
            ) override;

        VOID
        OperationCreateCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID
        OnOperationCreate(
            ServiceWrapper::Operation& Op
            );

        VOID
        OperationDeleteCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID
        OnOperationDelete(
            ServiceWrapper::Operation& Op
            );

    public:
        NTSTATUS CreateSyncWaitContext(
            KAsyncEvent::WaitContext::SPtr& WaitContext
            );

        VOID ResetSyncEvent(
            );

        class OperationCreate : public ServiceWrapper::Operation
        {
            K_FORCE_SHARED(OperationCreate);

            friend OverlayStreamFreeService;

            public:
                OperationCreate(
                    OverlayStreamFreeService& OS,
                    RvdLogManager& BaseLogManager,
                    RvdLog& BaseSharedLog,
                    KGuid& DiskId,
                    KString const * const Path,
                    KString const * const Alias,
                    DWORD Flags,
                    const RvdLogStreamType LogStreamType,
                    SharedLCMBInfoAccess& LCMBInfo
                );

            private:
                AsyncInitializeStreamContext::SPtr _InitializeStreamContext;
                RvdLogManager::SPtr _BaseLogManager;
                RvdLog::SPtr _BaseSharedLog;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                KtlLogContainerId _ContainerId;
                KString::CSPtr _Alias;
                DWORD _Flags;
                KGuid _DiskId;
                KString::CSPtr _Path;
                RvdLogStreamType _LogStreamType;
        };

        class OperationOpen : public ServiceWrapper::Operation
        {
            K_FORCE_SHARED(OperationOpen);

            friend OverlayStreamFreeService;

            public:
                OperationOpen(
                    OverlayStreamFreeService& OS,
                    OverlayLog& OverlayLog,
                    RvdLogManager& BaseLogManager,
                    RvdLog& BaseSharedLog,
                    SharedLCMBInfoAccess& LCMBInfo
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
            K_FORCE_SHARED(OperationDelete);

            friend OverlayStreamFreeService;

            public:
                OperationDelete(
                    OverlayStreamFreeService& OS,
                    RvdLogManager& BaseLogManager,
                    RvdLog& BaseSharedLog,
                    SharedLCMBInfoAccess& LCMBInfo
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
        ULONG _MaxRecordSize;
        LONGLONG _StreamSize;
        ULONG _StreamMetadataSize;
        DWORD _Flags;
        LONGLONG _SharedLogQuota;

        //
        // Index into shared log container metadata block
        //
        ULONG _LCMBEntryIndex;

        //
        // Count of number of times referenced on global streams list
        //
        std::atomic<LONG> _OnListCount;

        static constexpr std::wstring_view _DedicatedLogContainerType = L"Winfab Dedicated Logical Log";

        //
        // This is the maximum number of streams that can be created
        // within a dedicated log.
        //
        static const ULONG _DedicatedLogContainerStreamCount = 4;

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


class GlobalStreamsTable : public GlobalTable<OverlayStreamFreeService, KtlLogStreamId>
{
    public:
        GlobalStreamsTable(
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        ~GlobalStreamsTable();


        NTSTATUS
        CreateOrGetOverlayStream(
            BOOLEAN ReadOnly,
            KtlLogStreamId& StreamId,
            KGuid& DiskId,
            KString const * const Path,
            ULONG MaxRecordSize,
            LONGLONG StreamSize,
            ULONG StreamMetadataSize,
            OverlayStreamFreeService::SPtr& OS,
            BOOLEAN& StreamCreated
            );

        NTSTATUS
        FindOverlayStream(
            const KtlLogStreamId& StreamId,
            OverlayStreamFreeService::SPtr& OS
            );

        BOOLEAN
        ReleaseOverlayStream(
            OverlayStreamFreeService& OS
            );

        NTSTATUS
        GetFirstStream(
            OverlayStreamFreeService::SPtr& OS
            );

};

//
// Support for log stream aliases
//
class AliasToStreamEntry : public KShared<AliasToStreamEntry>, public KObject<AliasToStreamEntry>
{
    K_FORCE_SHARED(AliasToStreamEntry);

    public:
        AliasToStreamEntry(
            KtlLogStreamId& LogStreamId
        );

    public:
        //
        // CompareRoutine for ContainerAliasTable
        //
        static LONG CompareRoutine(
            KString::CSPtr Left,
            KString::CSPtr Right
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

class ContainerAliasToStreamTable : public GlobalTable<AliasToStreamEntry, KString::CSPtr>
{
    public:
        ContainerAliasToStreamTable(
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        ~ContainerAliasToStreamTable();

    private:
        VOID Clear();

};

class StreamToAliasEntry : public KShared<StreamToAliasEntry>, public KObject<StreamToAliasEntry>
{
    K_FORCE_SHARED(StreamToAliasEntry);

    public:
        StreamToAliasEntry(
            KString const & Alias
        );

    public:
        //
        // CompareRoutine for ContainerAliasTable
        //
        static LONG CompareRoutine(
            KtlLogStreamId Left,
            KtlLogStreamId Right
            )
        {
            // -1 if Left < Right
            // +1 if Left > Right
            //  0 if Left == Right
            int result = memcmp(&Left, &Right, sizeof(KtlLogStreamId));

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

class ContainerStreamToAliasTable : public GlobalTable<StreamToAliasEntry, KtlLogStreamId>
{
    public:
        ContainerStreamToAliasTable(
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        ~ContainerStreamToAliasTable();

    private:
        VOID Clear();

};


//
// OverlayLog is the object that provides a forwarding interface layer
// above the core logger RvdLog interface. It is also a service;
// opening the service accesses the RvdLog and metadata while closing
// the service closes access to them.
//
class GlobalContainersTable;
class KtlLogContainerKernel;

class OverlayLogBase : public WrappedServiceBase
{
#include "PhysLogContainer.h"
};

class OverlayLog : public OverlayLogBase
{
    K_FORCE_SHARED(OverlayLog);

    public:
        OverlayLog(
            OverlayManager& OM,
            RvdLogManager& LogManager,
            const KGuid& DiskId,
            KString const * const Path,
            const KtlLogContainerId& ContainerId,
            ThrottledKIoBufferAllocator& ThrottledAllocator
        );

        OverlayLog(
            RvdLogManager& LogManager,
            KGuid& DiskId,
            KString const * const Path,
            KtlLogContainerId& ContainerId,
            ThrottledKIoBufferAllocator& ThrottledAllocator
        );

        NTSTATUS
        CommonConstructor();
        
    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static NTSTATUS CreateUnderlyingService(
            WrappedServiceBase::SPtr& Context,
            ServiceWrapper& FreeService,
            ServiceWrapper::Operation& OperationOpen,
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        NTSTATUS StartServiceOpen(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr
        ) override ;

        NTSTATUS StartServiceClose(
            KAsyncContextBase* const ParentAsync,
            CloseCompletionCallback CloseCallbackPtr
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

        NTSTATUS GetStreamQuota(
            KtlLogStreamId StreamId,
            ULONGLONG& Quota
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
        NTSTATUS TryAcquireRequestRef();
        VOID ReleaseRequestRef();

        //
        // This overlay container tracks the KTL shim objects using it
        //
        VOID
        AddKtlLogContainer(
            KtlLogContainerKernel& ContainerUser
        );

        VOID
        RemoveKtlLogContainer(
            KtlLogContainerKernel& ContainerUser
        );

        VOID
        AccountForStreamOpen(
            OverlayStream& Osfs
            );

        VOID
        AccountForStreamClosed(
            OverlayStream& Osfs
            );

        VOID
        RecomputeStreamQuotas(
            BOOLEAN IncludeClosedStreams,
            ULONGLONG TotalDedicatedSpace
            );

        BOOLEAN IsAccelerateInActiveMode()
        {
            return(_IsAccelerateInActiveMode);
        }
        
        BOOLEAN
        IsUnderThrottleLimit(
            ULONGLONG& TotalSpace,
            ULONGLONG& FreeSpace
        );

        BOOLEAN
        ShouldThrottleSharedLog(
            OverlayStream::AsyncDestagingWriteContextOverlay& DestagingWriteContext,
            ULONGLONG& TotalSpace,
            ULONGLONG& FreeSpace,
            LONGLONG& LowestLsn,
            LONGLONG& HighestLsn,
            RvdLogStreamId& LowestLsnStreamId
        );

        VOID
        ShouldUnthrottleSharedLog(
            BOOLEAN ReleaseOne
        );

        VOID
        AccelerateFlushesIfNeeded(
            );

        VOID
        AccelerateFlushTimerCompletion(
            KAsyncContextBase* const,
            KAsyncContextBase&
        );

        VOID
        TruncateCompletedCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
        );      
        
        ULONG
        WaitingThrottledCount()
        {
            return(_ThrottledWritesList.Count());
        }               
        
    private:

        VOID
        StreamRecoveryCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID
        StreamFailedRecoveryCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID
        StreamFailedRecoveryQueueDeactivated(
            ServiceWrapper& Service
            );

        NTSTATUS
        LCEntryCallback(
            SharedLCMBInfoAccess::LCEntryEnumAsync& Async
            );

    protected:
        VOID OnServiceOpen() override ;
        VOID OnServiceClose() override ;
        VOID OnServiceReuse() override ;

    private:
        enum { Unassigned,

               OpenInitial = 0x100, OpenBaseContainer, OpenLCMBInfo,
               CloseInitial = 0x200, CleanupStreams, FlushStream, ClosedStream, CloseLCMBInfo, CloseBaseLog

              } _State;

        VOID OpenServiceFSM(
            NTSTATUS Status
            );

        VOID CloseServiceFSM(
            NTSTATUS Status
            );

        VOID OpenServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID CloseServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID
        StreamQueueDeactivated(
            ServiceWrapper& Service
            );

        VOID
        StreamQueueDeactivatedOnCleanup(
            ServiceWrapper& Service
            );

    private:
        RvdLogManager::SPtr _BaseLogManager;
        KGuid _DiskId;
        KString::CSPtr _Path;
        KtlLogContainerId _ContainerId;

        ULONGLONG _TotalDedicatedSpace;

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

        NTSTATUS _FinalStatus;
        OverlayStreamFreeService::SPtr _LastOverlayStreamFS;
        ServiceWrapper::Operation::SPtr _CloseFSOperation;

        //
        // This is a list of KtlLogContainerKernel objects exposed for
        // this container
        //
        KNodeList<KtlLogContainerKernel> _ContainerUsers;

        ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;

        ULONGLONG _ThrottleThreshold;
        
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

        ULONG _AccelerateFlushActiveTimerInMs;
        ULONG _AccelerateFlushPassiveTimerInMs;
        ULONG _AccelerateFlushActivePercent;
        ULONG _AccelerateFlushPassivePercent;
        
        ULONG _AccelerateFlushTimerInMs;
        ULONGLONG _AcceleratedFlushActiveThreshold;
        ULONGLONG _AcceleratedFlushPassiveThreshold;

        BOOLEAN _IsAccelerateInActiveMode;
        KTimer::SPtr _AccelerateFlushTimer;
        KAsyncEvent::WaitContext::SPtr _AcceleratedFlushInProgress;
        std::chrono::steady_clock::time_point _AcceleratedFlushInProgressTimestamp{};
        KtlLogStreamId _AcceleratedFlushInProgressStreamId;
        std::atomic<LONG> _ActiveFlushCount;
                
        
    //
    // Interface to the container should match that of the core logger
    //
    public:
        NTSTATUS
        QueryLogType(std::wstring& LogType) override ;

        VOID
        QueryLogId(KGuid& DiskId, RvdLogId& LogId) override ;

        VOID
        QuerySpaceInformation(
            ULONGLONG* const TotalSpace,
            ULONGLONG* const FreeSpace = nullptr) override ;

        ULONGLONG QueryReservedSpace() override ;

        ULONGLONG QueryCurrentReservation() override ;

        ULONG QueryMaxAllowedStreams() override ;

        ULONG QueryMaxRecordSize()  override ;

        ULONG QueryMaxUserRecordSize() override ;

        ULONG QueryUserRecordSystemMetadataOverhead() override ;

        VOID
        QueryLsnRangeInformation(
            LONGLONG& LowestLsn,
            LONGLONG& HighestLsn,
            RvdLogStreamId& LowestLsnStreamId
            ) override ;
        
        VOID
        QueryCacheSize(LONGLONG* const ReadCacheSizeLimit, LONGLONG* const ReadCacheUsage) override ;

        VOID
        SetCacheSize(LONGLONG CacheSizeLimit) override ;

        class AsyncCreateLogStreamContextOverlay : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextOverlay);

            public:
                AsyncCreateLogStreamContextOverlay(
                    OverlayLog& OContainer
                    );

                VOID
                StartCreateLogStream(
                    const RvdLogStreamId& LogStreamId,
                    const RvdLogStreamType& LogStreamType,
                    RvdLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                VOID
                StartCreateLogStream(
                    const RvdLogStreamId& LogStreamId,
                    const RvdLogStreamType& LogStreamType,
                    KGuid& DiskId,
                    KString const * const Path,
                    ULONG MaxRecordSize,
                    LONGLONG StreamSize,
                    ULONG StreamMetadataSize,
                    KString const * const Alias,
                    DWORD Flags,
                    OverlayStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                    );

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
                enum { Initial, SyncStreamAccess, CreateOverlayStream, OpenOverlayStream, DeactivateQueue,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID QueueDeactivated(
                    ServiceWrapper& Service
                    );

                VOID DoComplete(
                    NTSTATUS Status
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
                ULONG _MaxRecordSize;
                LONGLONG _StreamSize;
                ULONG _StreamMetadataSize;
                KString::CSPtr _Alias;
                KString::CSPtr _Path;
                DWORD _Flags;

                OverlayStream::SPtr* _ResultLogStreamPtr;

                //
                // Members needed for functionality (reused)
                //
                OverlayStreamFreeService::OperationCreate::SPtr _FSCreateOperation;
                OverlayStreamFreeService::OperationOpen::SPtr _FSOpenOperation;
                OverlayStreamFreeService::SPtr _OverlayStreamFS;
                BOOLEAN _OSRefCountTaken;
                BOOLEAN _QueueActivated;
                NTSTATUS _FinalStatus;
                BOOLEAN _OwnSyncEvent;
                KAsyncEvent::WaitContext::SPtr _SingleAccessWaitContext;
        };

        NTSTATUS
        CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context) override ;


        class AsyncDeleteLogStreamContextOverlay : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextOverlay);

            public:
                AsyncDeleteLogStreamContextOverlay(
                    OverlayLog& OContainer
                    );

                VOID
                StartDeleteLogStream(
                    const RvdLogStreamId& LogStreamId,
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
                enum { Initial, SyncStreamAccess, DeleteOnDisk, ShutdownQueue, Completed, CompletedWithError } _State;

                VOID QueueDeactivated(
                    ServiceWrapper& Service
                );

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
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
                BOOLEAN _OSRefCountTaken;
                KAsyncEvent::WaitContext::SPtr _SingleAccessWaitContext;
                BOOLEAN _OwnSyncEvent;
        };

        NTSTATUS
        CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context) override ;


        class AsyncOpenLogStreamContextOverlay : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED(AsyncOpenLogStreamContextOverlay);

            public:
                AsyncOpenLogStreamContextOverlay(
                    OverlayLog& OContainer
                    );

                VOID
                StartOpenLogStream(
                    const RvdLogStreamId& LogStreamId,
                    OverlayStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                VOID
                StartOpenLogStream(
                    const RvdLogStreamId& LogStreamId,
                    RvdLogStream::SPtr& LogStream,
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
                enum { Initial, SyncStreamAccess, OpenUp, Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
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
                BOOLEAN _OSRefCountTaken;
                KAsyncEvent::WaitContext::SPtr _SingleAccessWaitContext;
                BOOLEAN _OwnSyncEvent;
        };

        NTSTATUS
        CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context) override ;

        class AsyncEnumerateStreamsContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncEnumerateStreamsContextOverlay);

            friend OverlayLog;

            AsyncEnumerateStreamsContextOverlay(
                OverlayLog& OContainer
                );

            public:
                VOID
                StartEnumerateStreams(
                    KArray<KtlLogStreamId>& LogStreamIds,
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
                enum { Initial, Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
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

        NTSTATUS
        CreateAsyncEnumerateStreamsContext(AsyncEnumerateStreamsContextOverlay::SPtr& Context);

        //** Test support API
        BOOLEAN
        IsStreamIdValid(RvdLogStreamId StreamId) override ;

        BOOLEAN
        GetStreamState(
            RvdLogStreamId StreamId,
            BOOLEAN * const IsOpen = nullptr,
            BOOLEAN * const IsClosed = nullptr,
            BOOLEAN * const IsDeleted = nullptr) override ;

        BOOLEAN
        IsLogFlushed() override ;

        ULONG
        GetNumberOfStreams() override ;

        ULONG
        GetStreams(ULONG MaxResults, RvdLogStreamId* Streams) override ;

        NTSTATUS
        SetShutdownEvent(KAsyncEvent* const EventToSignal) override ;


        class AsyncCloseLogStreamContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCloseLogStreamContextOverlay);

            public:
                AsyncCloseLogStreamContextOverlay(
                    OverlayLog& OContainer
                );

                VOID
                StartCloseLogStream(
                    const OverlayStream::SPtr& OverlayStream,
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
                enum { Initial,
                       CloseStream,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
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
                BOOLEAN _OSRefCountTaken;
        };

        NTSTATUS
        CreateAsyncCloseLogStreamContext(AsyncCloseLogStreamContextOverlay::SPtr& Context);


        //
        // Support for aliases
        //
        class AliasOperationContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AliasOperationContext);

            public:
                AliasOperationContext(
                    OverlayLog& OC
                );

                VOID StartUpdateAlias(
                    KString const & String,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                VOID StartRemoveAlias(
                    KString const & String,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                enum { Unassigned = 0,
                       InitialAdd,
                       InitialRemove,
                       UpdateAliasEntry,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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

        NTSTATUS
        CreateAsyncAliasOperationContext(
            AliasOperationContext::SPtr& Context
            );

        NTSTATUS LookupAlias(
            KString const & String,
            KtlLogStreamId& LogStreamId
            );

        NTSTATUS AddOrUpdateAlias(
            KString const & Alias,
            KtlLogStreamId& LogStreamId
            );

        NTSTATUS
        RemoveAliasByAlias(
            KString const & Alias,
            KtlLogStreamId& StreamId
            );

        NTSTATUS
        RemoveAliasByAliasNoLock(
            KString const & Alias,
            KtlLogStreamId& StreamId
            );

        NTSTATUS
        RemoveAliasByStreamId(
            KtlLogStreamId& StreamId
            );
};


class OverlayLogFreeService : public ServiceWrapper
{
    K_FORCE_SHARED(OverlayLogFreeService);

    public:
        OverlayLogFreeService(
            OverlayManager& OM,
            RvdLogManager& BaseLogManager,
            KGuid DiskId,
            KtlLogContainerId ContainerId
        );

    public:
        static LONG CompareRoutine(
            KtlLogContainerId Left,
            KtlLogContainerId Right
            )
        {
            GUID leftGuid = Left.Get();
            GUID rightGuid = Right.Get();
            ULONG64 leftHi = *((PULONG64)&leftGuid);
            ULONG64 leftLo = *((PULONG64)((PUCHAR)&leftGuid + 8));
            ULONG64 rightHi = *((PULONG64)&rightGuid);
            ULONG64 rightLo = *((PULONG64)((PUCHAR)&rightGuid + 8));

            // -1 if Left < Right
            // +1 if Left > Right
            //  0 if Left == Right
            if (leftHi < rightHi)
            {
                return(-1);
            } else if (leftHi > rightHi) {
                return(+1);
            } else {
                if (leftLo < rightLo)
                {
                    return(-1);
                } else if (leftLo > rightLo) {
                    return(+1);
                }
            }
            return(0);
        }

        //
        // These manage the ref count for the number of times users are
        // referencing this while on the global list of containers.
        //
        VOID
        IncrementOnListCount(
            );

        BOOLEAN
        DecrementOnListCount(
            );

        class OperationOpen : public ServiceWrapper::Operation
        {
            K_FORCE_SHARED(OperationOpen);

            friend OverlayLogFreeService;

            public:
                OperationOpen(
                    OverlayLogFreeService& OC,
                    KGuid& DiskId,
                    KString const * const Path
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
            K_FORCE_SHARED(AsyncInitializeContainerContext);

            friend OverlayLogFreeService;

            public:
                AsyncInitializeContainerContext(
                    OverlayLogFreeService& OC
                );

            private:

                VOID
                StartInitializeContainer(
                    RvdLogManager& BaseLogManager,
                    KGuid DiskId,
                    KString const * const Path,
                    KtlLogContainerId ContainerId,
                    ULONG MaxRecordSize,
                    ULONG MaxNumberStreams,
                    std::wstring_view LogType,
                    LONGLONG LogSize,
                    DWORD Flags,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                enum { Initial,
                       DeleteTempContainer, DeleteTempMBInfo,
                       CreateBaseContainer, CreateLCMBInfo, WaitForContainerClose,
                       MarkContainerReady, MarkContainerReadyMetadata,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                ULONG _MaxNumberStreams;
                ULONG _MaxRecordSize;
                ktl::log::LogType _LogType;
                LONGLONG _LogSize;
                DWORD _Flags;

                //
                // Members needed for functionality
                //
                RvdLogManager::AsyncCreateLog::SPtr _CreateLogContext;
                SharedLCMBInfoAccess::SPtr _LCMBInfo;
                RvdLog::SPtr _BaseLogContainer;
                KAsyncEvent _BaseLogShutdownEvent;
                KAsyncEvent::WaitContext::SPtr _BaseLogShutdownWait;
        };

        NTSTATUS
        CreateAsyncInitializeContainerContext(
            AsyncInitializeContainerContext::SPtr& Context
            );

        //
        // This async is used to delete a container and
        // metadata info file
        //
        class AsyncDeleteContainerContext : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncDeleteContainerContext);

            friend OverlayLogFreeService;

            public:
                AsyncDeleteContainerContext(
                    OverlayLogFreeService& OC
                );

            private:

                VOID
                StartDeleteContainer(
                    RvdLogManager& BaseLogManager,
                    KGuid DiskId,
                    KString const * const Path,
                    KtlLogContainerId ContainerId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                );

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
                enum { Initial,
                       OpenBaseContainer, DeleteAllStreams, CloseLCMBInfo, CloseBaseContainer,
                       DeleteLCMBInfo, DeleteBaseContainer, WaitForAllDeleteStreams,
                       Completed, CompletedWithError } _State;

                VOID DoComplete(
                    NTSTATUS Status
                    );

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID DeleteStreamCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                NTSTATUS
                LCEntryCallback(
                    SharedLCMBInfoAccess::LCEntryEnumAsync& Async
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
                std::atomic<LONG> _DeleteStreamAsyncCount;
        };

        NTSTATUS
        CreateAsyncDeleteContainerContext(
            AsyncDeleteContainerContext::SPtr& Context
            );


    //
    // Free Service mangement definitions
    //
        VOID
        OperationCreateCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID
        OnOperationCreate(
            ServiceWrapper::Operation& Op
            );

        VOID
        OperationDeleteCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID
        OnOperationDelete(
            ServiceWrapper::Operation& Op
            );

    public:

        class OperationCreate : public ServiceWrapper::Operation
        {
            K_FORCE_SHARED(OperationCreate);

            friend OverlayLogFreeService;

            public:
                OperationCreate(OverlayLogFreeService& OC,
                                KGuid& DiskId,
                                KString const * const Path,
                                ULONG MaxRecordSize,
                                ULONG MaxNumberStreams,
                                std::wstring_view LogType,
                                LONGLONG LogSize,
                                DWORD Flags
                                );

            private:
                KGuid _DiskId;
                KString::CSPtr _Path;
                ULONG _MaxRecordSize;
                ULONG _MaxNumberStreams;
                ktl::log::LogType _LogType;
                LONGLONG _LogSize;
                DWORD _Flags;
        };

        class OperationDelete : public ServiceWrapper::Operation
        {
            K_FORCE_SHARED(OperationDelete);

            friend OverlayLogFreeService;

            public:
                OperationDelete(OverlayLogFreeService& OC,
                                KGuid DiskId,
                                KString const * const Path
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
        std::atomic<ULONG> _OnListCount;
};

class GlobalContainersTable : public GlobalTable<OverlayLogFreeService, KtlLogContainerId>
{
    public:
        GlobalContainersTable(
            OverlayManager& OM,
            KAllocator& Allocator,
            ULONG AllocationTag
            );

        ~GlobalContainersTable();

        NTSTATUS
        CreateOrGetOverlayContainer(
            const KGuid& DiskId,
            const KtlLogContainerId& ContainerId,
            OverlayLogFreeService::SPtr& OC,
            BOOLEAN& ContainerCreated
            );

        BOOLEAN
        ReleaseOverlayContainer(
            OverlayLogFreeService& OC
            );

        NTSTATUS
        GetFirstContainer(
            OverlayLogFreeService::SPtr& OC
            );

        VOID
        SetBaseLogManager(
            RvdLogManager& BaseLogManager
            )
        {
            _BaseLogManager = &BaseLogManager;
        }

    private:
        RvdLogManager::SPtr _BaseLogManager;
        OverlayManager& _OverlayManager;
};



class OverlayManagerBase : public KAsyncServiceBase
{
#include "PhysLogManager.h"
};



class LogStreamOpenGateContext : public KAsyncContextBase
{
    K_FORCE_SHARED(LogStreamOpenGateContext);

    public:
        LogStreamOpenGateContext(
            OverlayManager& OM
        );

        VOID
        StartWaitForGate(
            KGuid& DiskId,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr);

        VOID
        ReleaseGate(
            OverlayStream& OStream
        );

    private:
        enum { Initial, WaitForQuanta, Completed, CompletedWithError } _State;

        VOID FSMContinue(
            NTSTATUS Status
            );

        VOID OperationCompleted(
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

class OverlayManager : public OverlayManagerBase
{
    K_FORCE_SHARED(OverlayManager);

    public:
        OverlayManager::OverlayManager(
            KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
            KtlLogManager::SharedLogContainerSettings& SharedLogContainerSettings,
            KtlLogManager::AcceleratedFlushLimits& AcceleratedFlushLimits
            );

    public:
        static NTSTATUS Create(
           OverlayManager::SPtr& Result,
           KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
           KtlLogManager::SharedLogContainerSettings& SharedLogContainerSettings,
           KtlLogManager::AcceleratedFlushLimits& AcceleratedFlushLimits,
           KAllocator& Allocator,
           ULONG AllocationTag
        );

    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static NTSTATUS CreateUnderlyingService(
            WrappedServiceBase::SPtr& Context,
            ServiceWrapper& FreeService,
            ServiceWrapper::Operation& OperationOpen,
            KAllocator& Allocator,
            ULONG AllocationTag
        );

        NTSTATUS StartServiceOpen(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        NTSTATUS StartServiceClose(
            KAsyncContextBase* const ParentAsync,
            CloseCompletionCallback CloseCallbackPtr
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

#if !defined(PLATFORM_UNIX)
        KVolumeNamespace::VolumeInformationArray _VolumeList;
#endif

        std::mutex _GateTableSpinLock;
        KNodeList<GateTableEntry> _GateList;  // TODO: move these
        ULONG _GateCount;

        NTSTATUS CreateOrGetLogStreamGate(
            KGuid& DiskId,
            KQuotaGate::SPtr& Gate
        );

        NTSTATUS FindLogStreamGate(
            KGuid& DiskId,
            KQuotaGate::SPtr& Gate
        );

        ULONG DeactivateAllLogStreamGates();

        NTSTATUS CreateLogStreamOpenGateContext(
            LogStreamOpenGateContext::SPtr& Context
        );

        NTSTATUS MapPathToDiskId(
            KString const & Path,
            KGuid& DiskId
            );


        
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
        NTSTATUS TryAcquireRequestRef();
        VOID ReleaseRequestRef();

    protected:
        VOID OnServiceOpen() override ;
        VOID OnServiceClose() override ;
        VOID OnServiceReuse() override ;

    private:
        enum { Closed, Opened } _ObjectState;

        enum { Created, OpenAttempted, CloseInitial, CloseContainers, WaitForQuotaGateDeactivation, DeactivateBaseLogManager, CloseCleanup,
               Completed, CompletedWithError } _State;

        VOID DoCompleteClose(
            NTSTATUS Status
            );

        VOID CloseServiceFSM(
            NTSTATUS Status
            );

        VOID CloseServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID QueryVolumeListCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        VOID QueueDeactivated(
            ServiceWrapper& Service
        );

    //
    // RvdLogManager Methods
    //
    public:
        NTSTATUS
        Activate(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr) override ;

        VOID
        Deactivate() override;

        class AsyncEnumerateLogsOverlay : public AsyncEnumerateLogs
        {
            K_FORCE_SHARED(AsyncEnumerateLogsOverlay);

            public:
                AsyncEnumerateLogsOverlay(
                    OverlayManager& OM
                );

                VOID
                StartEnumerateLogs(
                    const KGuid& DiskId,
                    KArray<RvdLogId>& LogIdArray,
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
                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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

        NTSTATUS
        CreateAsyncEnumerateLogsContext(AsyncEnumerateLogs::SPtr& Context) override;


        class AsyncCreateLogOverlay : public AsyncCreateLog
        {
            K_FORCE_SHARED(AsyncCreateLogOverlay);

            public:
                AsyncCreateLogOverlay(
                    OverlayManager& OM
                );

                VOID
                StartCreateLog(
                    KGuid const& DiskId,
                    KString const * const Path,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    LONGLONG LogSize,
                    ULONG MaxAllowedStreams,
                    ULONG MaxRecordSize,
                    DWORD Flags,
                    OverlayLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                VOID
                StartCreateLog(
                    KGuid const& DiskId,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    LONGLONG LogSize,
                    RvdLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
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
                    KInvariant(false);
                }

                VOID
                StartCreateLog(
                    KGuid const& DiskId,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    LONGLONG LogSize,
                    ULONG MaxAllowedStreams,
                    ULONG MaxRecordSize,
                    RvdLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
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
                    KInvariant(false);
                }

                VOID
                StartCreateLog(
                    std::wstring_view FullyQualifiedLogFilePath,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    LONGLONG LogSize,
                    ULONG MaxAllowedStreams,
                    ULONG MaxRecordSize,
                    RvdLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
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
                    KInvariant(false);
                }

                VOID
                StartCreateLog(
                    KGuid const& DiskId,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    LONGLONG LogSize,
                    ULONG MaxAllowedStreams,
                    ULONG MaxRecordSize,
                    DWORD Flags,
                    RvdLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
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
                    KInvariant(false);
                }

                VOID
                StartCreateLog(
                    std::wstring_view FullyQualifiedLogFilePath,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    LONGLONG LogSize,
                    ULONG MaxAllowedStreams,
                    ULONG MaxRecordSize,
                    DWORD Flags,
                    RvdLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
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
                    KInvariant(false);
                }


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
                enum { Initial,
                       InitializeContainer, ReopenContainer, Cleanup,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
                );

                VOID
                QueueDeactivated(
                    ServiceWrapper& Service
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;
                static const ULONG _DefaultMaxNumberStreams = 1024; // Should match RvdLogOnDiskConfig::_DefaultMaxNumberOfStreams

                //
                // Parameters to api
                //
                KGuid _DiskId;
                KString::CSPtr _Path;
                RvdLogId _LogId;
                ktl::log::LogType _LogType;
                LONGLONG _LogSize;
                ULONG _MaxNumberStreams;
                ULONG _MaxRecordSize;
                DWORD _Flags;
                OverlayLog::SPtr* _LogPtr;

                //
                // Members needed for functionality
                //
                OverlayLogFreeService::SPtr _OC;
                OverlayLogFreeService::OperationCreate::SPtr _OCOperation;
                BOOLEAN _OCReferenced;
                NTSTATUS _FinalStatus;
        };

        NTSTATUS
        CreateAsyncCreateLogContext(AsyncCreateLog::SPtr& Context) override ;


        class AsyncOpenLogOverlay : public AsyncOpenLog
        {
            K_FORCE_SHARED(AsyncOpenLogOverlay);

            public:
                AsyncOpenLogOverlay(
                    OverlayManager& OM
                );

                VOID
                StartOpenLog(
                    const KGuid& DiskId,
                    KString const * const Path,
                    const RvdLogId& LogId,
                    OverlayLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                VOID
                StartOpenLog(
                    const KGuid& DiskId,
                    const RvdLogId& LogId,
                    RvdLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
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
                    KInvariant(false);
                }

                VOID
                StartOpenLog(
                    std::wstring_view FullyQualifiedLogFilePath,
                    RvdLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(FullyQualifiedLogFilePath);
                    static_cast<void>(Log);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    //
                    // Callers should use one that returns
                    // OverlayContainer
                    //
                    KInvariant(false);
                }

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
                enum { Initial,
                       OpenLog, Cleanup,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
                );

                VOID
                QueueDeactivated(
                    ServiceWrapper& Service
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
                BOOLEAN _OCReferenced;
                NTSTATUS _FinalStatus;
        };

        NTSTATUS
        CreateAsyncOpenLogContext(AsyncOpenLog::SPtr& Context) override ;


        class AsyncQueryLogIdOverlay : public AsyncQueryLogId
        {
            K_FORCE_SHARED(AsyncQueryLogIdOverlay);

            public:
                AsyncQueryLogIdOverlay(
                    OverlayManager& OM
                );

            VOID
            StartQueryLogId(
                std::wstring_view FullyQualifiedLogFilePath,
                RvdLogId& LogId,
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
                enum { Initial,
                       QueryLogId,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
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
                NTSTATUS _PathStatus;

                //
                // Members needed for functionality
                //
        };

        NTSTATUS
        CreateAsyncQueryLogIdContext(AsyncQueryLogId::SPtr& Context) override ;

        class AsyncCloseLogOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCloseLogOverlay);

            public:
                AsyncCloseLogOverlay(
                    OverlayManager& OM
                );

                VOID
                StartCloseLog(
                    const OverlayLog::SPtr& OverlayLog,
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
                enum { Initial,
                       CloseLog, Cleanup,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
                );

                VOID
                QueueDeactivated(
                    ServiceWrapper& Service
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
                BOOLEAN _OCReferenced;
                NTSTATUS _FinalStatus;
        };

        NTSTATUS
        CreateAsyncCloseLogContext(AsyncCloseLogOverlay::SPtr& Context);


        class AsyncDeleteLogOverlay : public AsyncDeleteLog
        {
            K_FORCE_SHARED(AsyncDeleteLogOverlay);

            public:
                AsyncDeleteLogOverlay(
                    OverlayManager& OM
                );

                VOID
                StartDeleteLog(
                    const KGuid& DiskId,
                    const RvdLogId& LogId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(DiskId);
                    static_cast<void>(LogId);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    KInvariant(false);
                }

                VOID
                StartDeleteLog(
                    std::wstring_view FullyQualifiedLogFilePath,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override
                {
                    static_cast<void>(FullyQualifiedLogFilePath);
                    static_cast<void>(ParentAsyncContext);
                    static_cast<void>(CallbackPtr);

                    KInvariant(false);
                }

                VOID
                StartDeleteLog(
                    const KGuid& DiskId,
                    KString const * const Path,
                    const RvdLogId& LogId,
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
                enum { Initial,
                       DeleteLog, Cleanup,
                       Completed, CompletedWithError } _State;

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                VOID DoComplete(
                    NTSTATUS Status
                );

                VOID
                QueueDeactivated(
                    ServiceWrapper& Service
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
                BOOLEAN _OCReferenced;
                NTSTATUS _FinalStatus;
        };

        NTSTATUS
        CreateAsyncDeleteLogContext(AsyncDeleteLog::SPtr& Context) override ;

        class AsyncConfigureContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncConfigureContextOverlay);

            public:
                AsyncConfigureContextOverlay(
                    OverlayManager& OM
                    );

                VOID
                StartConfigure(
                    ULONG ControlCode,
                    KBuffer* const InBuffer,
                    ULONG& Result,
                    KBuffer::SPtr& OutBuffer,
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
                enum { Initial, Completed } _State;

                VOID
                DoComplete(
                    NTSTATUS Status
                );

                VOID FSMContinue(
                    NTSTATUS Status
                    );

                VOID OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;

                //
                // Parameters to api
                //
                ULONG _Code;
                KBuffer::SPtr _InBuffer;
                ULONG* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality (reused)
                //
        };

        NTSTATUS
        CreateAsyncConfigureContext(AsyncConfigureContextOverlay::SPtr& Context);


        NTSTATUS
        RegisterVerificationCallback(
            const RvdLogStreamType& LogStreamType,
            RvdLogManager::VerificationCallback Callback) override ;

        RvdLogManager::VerificationCallback
        UnRegisterVerificationCallback(const RvdLogStreamType& LogStreamType) override ;

        RvdLogManager::VerificationCallback
        QueryVerificationCallback(const RvdLogStreamType& LogStreamType) override ;

        VOID FreeKIoBuffer(
            KActivityId ActivityId,
            ULONG Size
        );

        NTSTATUS
        CreateAsyncAllocateKIoBufferContext(
            ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr& Context);

        ThrottledKIoBufferAllocator* GetThrottledAllocator()
        {
            return(_ThrottledAllocator.RawPtr());
        }

        LONGLONG GetPinnedMemoryLimit()
        {
            return(_MemoryThrottleLimits.PinnedMemoryLimit);
        }

        VOID GetPeriodicTimerSettings(
            ULONG& PeriodicFlushTimeInSec,
            ULONG& PeriodicTimerIntervalInSec
        )
        {
            PeriodicFlushTimeInSec = _MemoryThrottleLimits.PeriodicFlushTimeInSec;
            PeriodicTimerIntervalInSec = _MemoryThrottleLimits.PeriodicTimerIntervalInSec;
        }

        ULONG GetAllocationTimeoutInMs()
        {
            return(_MemoryThrottleLimits.AllocationTimeoutInMs);
        }

        KtlLogManager::MemoryThrottleLimits& GetMemoryThrottleLimits()
        {
            return(_MemoryThrottleLimits);
        }

        LONGLONG GetMaximumDestagingWriteOutstanding()
        {
            return(_MemoryThrottleLimits.MaximumDestagingWriteOutstanding);
        }

        ULONG GetSharedLogThrottleLimit()
        {
            return(_MemoryThrottleLimits.SharedLogThrottleLimit);
        }
        
        NTSTATUS MapSharedLogDefaultSettings(
            KGuid& DiskId,
            KString::CSPtr& Path,
            KtlLogContainerId& LogId,
            LONGLONG& LogSize,
            ULONG& MaxAllowedStreams,
            ULONG& MaxRecordSize,
            DWORD& Flags
        );

#if DBG
        inline VOID IncrementPinMemoryFailureCount()
        {
            ++_PinMemoryFailureCount;
        }

        inline LONG GetPinMemoryFailureCount()
        {
            return(_PinMemoryFailureCount);
        }
#endif
    public:
        inline LONGLONG IncrementPinnedIoBufferUsage(
            ULONG IoBufferElementSize
            )
        {
            LONGLONG pinnedIoBufferUsage = (_PinnedIoBufferUsage += IoBufferElementSize);
            KInvariant(pinnedIoBufferUsage >= 0);
            return(pinnedIoBufferUsage);
        }

        inline LONGLONG DecrementPinnedIoBufferUsage(
            ULONG IoBufferElementSize
            )
        {
            LONGLONG pinnedIoBufferUsage = (_PinnedIoBufferUsage -= IoBufferElementSize);
            KInvariant(pinnedIoBufferUsage >= 0);
            return(pinnedIoBufferUsage);
        }

        inline LONGLONG GetPinnedIoBufferLimit()
        {
            return(_MemoryThrottleLimits.PinnedMemoryLimit);
        }

        inline LONGLONG GetPinnedIoBufferUsage()
        {
            return _PinnedIoBufferUsage.load();
        }

        inline BOOLEAN IsPinnedIoBufferUsageOverLimit()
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

#if defined(UDRIVER) || defined(UPASSTHROUGH)
        LONG IncrementUsageCount()
        {
            LONG count;

            count = ++_UsageCount;
            return(count);
        }

        LONG DecrementUsageCount()
        {
            LONG count;

            count = --_UsageCount;
            return(count);
        }
#endif

#if defined(UPASSTHROUGH)
        NTSTATUS CreateOpenWaitContext(
            KAsyncEvent::WaitContext::SPtr & WaitContext
            );
#endif      
                
        RvdLogManager::SPtr GetBaseLogManager()
        {
            return(_BaseLogManager);
        }
        
    private:
        GlobalContainersTable _ContainersTable;
        RvdLogManager::SPtr _BaseLogManager;
        LONG _ActiveCount;
                
        OverlayLogFreeService::SPtr _LastOverlayLogFS;
        ServiceWrapper::Operation::SPtr _CloseOperation;
        NTSTATUS _FinalStatus;

        ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;
        KtlLogManager::MemoryThrottleLimits _MemoryThrottleLimits;
        KtlLogManager::SharedLogContainerSettings _SharedLogContainerSettings;
        KtlLogManager::AcceleratedFlushLimits _AcceleratedFlushLimits;
        
        std::atomic<LONGLONG> _PinnedIoBufferUsage;
#if DBG
        std::atomic<LONG> _PinMemoryFailureCount;
#endif

#if defined(UDRIVER) || defined(UPASSTHROUGH)
        std::atomic<LONG> _UsageCount;
#endif

#if defined(UPASSTHROUGH)
        KAsyncEvent _OpenWaitEvent;
#endif
        
};


