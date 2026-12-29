// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <array>
#include <bit>
#include <mutex>

#include <atomic>
#include <chrono>
#include "servicewrapper.h"

namespace ktl::log
{
    inline std::int32_t compare_ids(opensf::guid const& left, opensf::guid const& right)
    {
        // The overlay orders IDs by two native-endian words, not GUID fields.
        using Words = std::array<std::uint64_t, 2>;
        auto order = std::bit_cast<Words>(left) <=> std::bit_cast<Words>(right);
        return order < 0 ? -1 : order > 0 ? 1 : 0;
    }
}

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
            std::uint32_t AllocationTag
        );

        ~GlobalTable<T, Key>();

        ktl::StatusCode AddObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        ktl::StatusCode AddObjectNoLock(
            KSharedPtr<T>& Object,
            const Key& ObjectKey
        );

        ktl::StatusCode AddOrUpdateObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        ktl::StatusCode AddOrUpdateObjectNoLock(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        ktl::StatusCode RemoveObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );

        ktl::StatusCode RemoveObjectNoLock(
            KSharedPtr<T>& Object,
            const Key& ObjectKey
        );
        ktl::StatusCode LookupObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey
        );
        ktl::StatusCode LookupObjectNoLock(
            KSharedPtr<T>& Object,
            const Key& ObjectKey
        );

        ktl::StatusCode GetFirstObject(
            KSharedPtr<T>& Object,
            Key& ObjectKey,
            void*& Index
        );

        ktl::StatusCode GetFirstObjectNoLock(
            KSharedPtr<T>& Object,
            Key& ObjectKey,
            void*& Index
        );

        ktl::StatusCode GetNextObject(
            void*& Index,
            KSharedPtr<T>& Object
        );

        ktl::StatusCode GetNextObjectNoLock(
            void*& Index,
            KSharedPtr<T>& Object
        );

        void Clear(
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

                static std::int32_t
                Comparator(Entry& Left, Entry& Right)
                {
                    // -1 if Left < Right
                    // +1 if Left > Right
                    //  0 if Left == Right
                    return(T::CompareRoutine(Left._ObjectKey, Right._ObjectKey));
                };

                static std::uint32_t
                GetLinksOffset() { return FIELD_OFFSET(Entry, _TableEntry); };

            private:
                KTableEntry _TableEntry;
                Key _ObjectKey;
                KSharedPtr<T> _Object;
        };

        friend Entry;

    protected:
        KAllocator& _Allocator;
        std::uint32_t _AllocationTag;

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
    std::uint32_t AllocationTag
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
ktl::StatusCode GlobalTable<T,Key>::AddObjectNoLock(
    KSharedPtr<T>& Object,
    const Key& ObjectKey
)
{
    ktl::StatusCode status;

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
ktl::StatusCode GlobalTable<T,Key>::AddObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    ktl::StatusCode status;

    K_LOCK_BLOCK(_Lock)
    {
        status = AddObjectNoLock(Object,
                                 ObjectKey);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::AddOrUpdateObjectNoLock(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    ktl::StatusCode status;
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
ktl::StatusCode GlobalTable<T,Key>::AddOrUpdateObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = AddOrUpdateObjectNoLock(Object,
                                         ObjectKey);
    }

    return(status);
}


template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::RemoveObjectNoLock(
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
ktl::StatusCode GlobalTable<T,Key>::RemoveObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = RemoveObjectNoLock(Object, ObjectKey);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::LookupObjectNoLock(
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
ktl::StatusCode GlobalTable<T,Key>::LookupObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = LookupObjectNoLock(Object,
                                    ObjectKey);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetFirstObjectNoLock(
    KSharedPtr<T>& Object,
    Key& ObjectKey,
    void*& Index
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
    Index = (void*)entry;

    return(STATUS_SUCCESS);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetFirstObject(
    KSharedPtr<T>& Object,
    Key& ObjectKey,
    void*& Index
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = GetFirstObjectNoLock(Object, ObjectKey, Index);
    }

    return(status);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetNextObjectNoLock(
    void*& Index,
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
    Index = (void*)entry;

    return(STATUS_SUCCESS);
}

template <class T, class Key>
ktl::StatusCode GlobalTable<T,Key>::GetNextObject(
    void*& Index,
    KSharedPtr<T>& Object
)
{
    ktl::StatusCode status = STATUS_SUCCESS;

    K_LOCK_BLOCK(_Lock)
    {
        status = GetNextObjectNoLock(Index, Object);
    }

    return(status);
}

template <class T, class Key>
void GlobalTable<T,Key>::Clear(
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

    static ktl::StatusCode
    CreateThrottledKIoBufferAllocator(
        KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
        KAllocator& Allocator,
        std::uint32_t AllocationTag,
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

            void CompleteRequest(
                ktl::StatusCode Status
            )
            {
                Complete(Status);
            }

            //
            // Accessors
            //
            static const std::uint32_t _AllocationExtentSize = 64 * 1024;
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
                KIoBuffer* IoBufferPtr
            )
            {
                *_IoBufferPtr = IoBufferPtr;
            }

            //
            // Size must be a multiple of 4K
            //
            void
            StartAllocateKIoBuffer(
                std::uint32_t Size,
                std::uint64_t Timeout,
                KIoBuffer::SPtr& IoBuffer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr);

            void DoComplete(
                ktl::StatusCode Status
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
                ktl::StatusCode Status
                );

            void OperationCompletion(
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
        AsyncAllocateKIoBufferContext::SPtr& Context);

    void FreeKIoBuffer(
        KActivityId ActivityId,
        std::int32_t Size
    );

    void SetLimit(
        std::int64_t Min,
        std::int64_t Max,
        std::int32_t PerStream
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
    static const std::uint32_t _PingTimerInMs = 1000;

    private:
        ktl::StatusCode AllocateIfPossible(
            bool RetryAllocation,
            AsyncAllocateKIoBufferContext& WaitingAlloc
        );

        void ProcessFreedMemory();

        void ProcessTimedOutRequests();

        void AddToList(
            bool InsertHead,
            AsyncAllocateKIoBufferContext& WaitingAlloc
        );

        ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr RemoveTopOfList();

        void TimerCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        bool RestartTimerIfNeeded();

        std::uint32_t GetAllocationTimeoutInMs()
        {
            return(_AllocationTimeoutInMs);
        }
        
    private:
        static const std::uint32_t _ThrottleLinkageOffset;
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

    static ktl::StatusCode Create(
        OverlayStream& OS,
        KAllocator& Allocator,
        std::uint32_t AllocationTag,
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
            std::uint32_t MaxRecordSize,
            std::int64_t StreamSize,
            std::uint32_t StreamMetadataSize,
            ThrottledKIoBufferAllocator &ThrottledAllocator
            );

    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static ktl::StatusCode CreateUnderlyingService(
            WrappedServiceBase::SPtr& Context,
            ServiceWrapper& FreeService,
            ServiceWrapper::Operation& OperationOpen,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );

        ktl::StatusCode StartServiceOpen(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr
        ) override ;

        ktl::StatusCode StartServiceClose(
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
        ktl::StatusCode TryAcquireRequestRef();
        void ReleaseRequestRef();

        //
        // This overlay container tracks the KTL shim objects using it
        //
        void
        AddKtlLogStream(
            KtlLogStreamKernel& StreamUser
        );

        void
        RemoveKtlLogStream(
            KtlLogStreamKernel& StreamUser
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
            KInvariant(_IsNextRecordFirstWrite);
            _IsNextRecordFirstWrite = false;
        }

        inline void SetThrottledAllocatorBytes(
            std::uint32_t ThrottledAllocatorBytes
        )
        {
            _ThrottledAllocatorBytes = ThrottledAllocatorBytes;
        }

        inline void SetDisableCoalescing(bool Flag)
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

        inline void SetSharedTimerDelay(std::uint32_t Delay)
        {
            _SharedTimerDelay = Delay;
        }

        inline std::uint32_t GetDedicatedTimerDelay()
        {
            return(_DedicatedTimerDelay);
        }

        inline void SetDedicatedTimerDelay(std::uint32_t Delay)
        {
            _DedicatedTimerDelay = Delay;
        }

#endif
        inline OverlayGlobalContext::SPtr GetGlobalContext()
        {
            return(_GlobalContext);
        }

        static inline bool IsStreamEmpty(
            RvdLogAsn LowAsn,
            RvdLogAsn HighAsn,
            RvdLogAsn TruncationAsn
        )
        {
            return( (LowAsn == HighAsn) && (HighAsn <= TruncationAsn) );
        }

        inline bool IsStreamForLogicalLog()
        {
            return(_IsStreamForLogicalLog);
        }

        void SetSharedQuota(
            std::int64_t Quota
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
            ktl::StatusCode Status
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
            std::uint32_t NumberBytes
            )
        {
            _DedicatedWriteBytesOutstanding.fetch_add(NumberBytes);
        }

        void SubtractDedicatedWriteBytesOutstanding(
            std::uint32_t NumberBytes
            )
        {
            _DedicatedWriteBytesOutstanding.fetch_sub(NumberBytes);
        }

        void SetDedicatedWriteBytesOutstandingThreshold(std::int64_t Number)
        {
            _DedicatedWriteBytesOutstandingThreshold = Number;
        }

        //
        // This is the delay time to use when debugging the scenario
        // where the shared or dedicated log is delayed to force
        // completions at different times.
        //
        static const std::uint32_t DebugDelayTimeInMs = 250;

        ktl::StatusCode ComputeLogPercentageUsed(std::uint32_t& PercentageUsed);

        ktl::StatusCode ComputeLogSizeAndSpaceRemaining(
            std::uint64_t& LogSize,
            std::uint64_t& SpaceRemaining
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

        inline std::uint64_t GetLogicalLogLastVersion()
        {
            return(_LogicalLogLastVersion);
        }

        inline void SetIfLargerLogicalLogLastVersion(std::uint64_t Version)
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

        inline void SetFailureStatus(ktl::StatusCode Status)
        {
            _FailureStatus = Status;
        }

        inline std::uint32_t GetSharedMaximumRecordSize()
        {
            return(_SharedMaximumRecordSize);
        }

        inline void SetWriteOnlyToDedicated(bool Flag)
        {
            _WriteOnlyToDedicated = Flag;
        }

        inline bool GetWriteOnlyToDedicated()
        {
            return(_WriteOnlyToDedicated);
        }

        inline KtlLogAsn GetSharedTruncationAsn()
        {
            return(_SharedTruncationAsn);
        }

        inline void SetSharedTruncationAsn(KtlLogAsn TruncationAsn)
        {
            _SharedTruncationAsn = TruncationAsn;
        }

        inline void SetIfLargerSharedTruncationAsn(KtlLogAsn TruncationAsn)
        {
            _SharedTruncationAsn.SetIfLarger(TruncationAsn);
        }

        inline std::uint64_t GetSharedTruncationVersion(void)
        {
            return(_SharedTruncationVersion);
        }

        inline void UpdateSharedTruncationVersion(std::uint64_t Version)
        {
            K_LOCK_BLOCK(_SharedTruncationValuesLock)
            {
                if (_SharedTruncationVersion < Version)
                {
                    _SharedTruncationVersion = Version;
                }
            }
        }

        ktl::StatusCode CreateTruncateCompletedWaiter(
            KAsyncEvent::WaitContext::SPtr& WaitContext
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

#if defined(UDRIVER) || defined(UPASSTHROUGH)
        inline void SetPeriodicFlushTimeInSec(std::uint32_t Time)
        {
            _PeriodicFlushTimeInSec = Time;
        }

        inline void SetPeriodicTimerIntervalInSec(std::uint32_t Interval)
        {
            _PeriodicTimerIntervalInSec = Interval;
        }

        inline void SetPeriodicTimerTestDelayInSec(std::uint32_t Seconds)
        {
            _PeriodicTimerTestDelayInSec = Seconds;
        }

        inline std::uint32_t GetPeriodicTimerTestDelayInSec()
        {
            return(_PeriodicTimerTestDelayInSec);
        }
#endif

    private:

        void DeleteTailTruncatedRecords(
            bool ForSharedLog,
            RvdLogAsn RecordAsn
        );

        ktl::StatusCode DetermineStreamTailAsn(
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

                void
                StartCopySharedToDedicated(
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
                enum { Initial, ReadRecord, WriteRecord } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
                std::uint64_t _CopyVersion;
                KBuffer::SPtr _CopyMetadataBuffer;
                KIoBuffer::SPtr _CopyIoBuffer;
        };

        ktl::StatusCode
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

                void
                StartCopySharedToBackup(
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
                enum { Initial, CreateBackupLog, CreateBackupStream,
                      CopyRecords, ReadRecord, WriteRecord } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
                std::uint64_t _CopyVersion;
                KBuffer::SPtr _CopyMetadataBuffer;
                KIoBuffer::SPtr _CopyIoBuffer;
                static constexpr std::wstring_view _LogType = L"Winfab Backup Logical Log";
        };

        ktl::StatusCode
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

        typedef KDelegate<void(
            OverlayStream& OverlayStream,
            OpenCloseState OldState,
            OpenCloseState NewState
            )> OpenServiceFSMCallout;

        void SetOpenServiceFSMCallout(OpenServiceFSMCallout Callout)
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

        void AdvanceState(OpenCloseState NewState)
        {
            if (_OpenServiceFSMCallout)
            {
                _OpenServiceFSMCallout(*this, _State, NewState);
            }
            _State = NewState;
        }


        void
        DoCompleteOpen(
            ktl::StatusCode Status
            );

        void OpenServiceFSM(
            ktl::StatusCode Status
            );

        void CloseServiceFSM(
            ktl::StatusCode Status
            );

        void OpenServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void OpenServiceReadRecordCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void CloseServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void CheckThresholdNotifications(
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

                void
                StartWriteMetadata(
                    const KIoBuffer::SPtr& IoBuffer,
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
                enum { Initial, OpenDedMBInfo, WriteMetadata, CloseDedMBInfo } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
                bool _RequestRefAcquired;
                ktl::StatusCode _LastStatus;
        };

        ktl::StatusCode
        CreateAsyncWriteMetadataContext(AsyncWriteMetadataContextOverlay::SPtr& Context);


        class AsyncReadMetadataContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncReadMetadataContextOverlay);

            public:
                AsyncReadMetadataContextOverlay(
                    OverlayStream& OStream
                    );

                void
                StartReadMetadata(
                    KIoBuffer::SPtr& IoBuffer,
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
                enum { Initial, OpenDedMBInfo, ReadMetadata, CloseDedMBInfo } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
                bool _RequestRefAcquired;
                ktl::StatusCode _LastStatus;
        };

        ktl::StatusCode
        CreateAsyncReadMetadataContext(AsyncReadMetadataContextOverlay::SPtr& Context);

        class AsyncIoctlContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncIoctlContextOverlay);

            public:
                AsyncIoctlContextOverlay(
                    OverlayStream& OStream,
                    RvdLog& DedicatedLogContainer
                    );

                void
                StartIoctl(
                    std::uint32_t ControlCode,
                    KBuffer* const InBuffer,
                    std::uint32_t& Result,
                    KBuffer::SPtr& OutBuffer,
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
                enum { Initial, Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
        CreateAsyncIoctlContext(AsyncIoctlContextOverlay::SPtr& Context);



    //
    // Interface to the stream should match that of the core logger
    //
    public:
        std::int64_t
        QueryLogStreamUsage() override ;

        void
        QueryLogStreamType(RvdLogStreamType& LogStreamType) override ;

        void
        QueryLogStreamId(RvdLogStreamId& LogStreamId) override ;

        ktl::StatusCode
        QueryRecordRange(
            RvdLogAsn* const LowestAsn,
            RvdLogAsn* const HighestAsn,
            RvdLogAsn* const LogTruncationAsn) override ;

        std::uint64_t QueryCurrentReservation() override ;

        ktl::StatusCode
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
                std::uint32_t IoBufferSize,
                std::uint32_t MetadataBufferSize,
                std::uint32_t ReservedMetadataSize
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
                    OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext* Context
                )
                {
                    _CoalescingWrites.AppendTail(Context);
                }

                void CompleteFlushingAsyncs(
                    ktl::StatusCode Status
                );

                void StartFlushRecords(
                    std::uint64_t ReserveToUse,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);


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
                ktl::StatusCode Status
                );

            void OperationCompletion(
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

                void
                CompleteRequest(
                    ktl::StatusCode Status
                    );

                void
                StartAppend(
                    KBuffer& RecordMetadataBuffer,
                    KIoBuffer& RecordIoBuffer,
                    std::uint64_t ReserveToUse,
                    bool ForceFlush,
                    KIoBuffer* CoalesceIoBuffer,
                    AsyncDestagingWriteContextOverlay& DestagingWriteContext,
                    // ParentAsync is always OverlayStream object to ensure proper ordering
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartFlush(
                    bool IsClosing,
                    // ParentAsync is always OverlayStream object to ensure proper ordering
                    KAsyncContextBase::CompletionCallback CallbackPtr);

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
                    ktl::StatusCode Status
                    );

                void FlushFSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                static const std::uint32_t _MaxBytesPaddingWhenUnderPressure = 32;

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

                    void
                    StartRead(
                        RvdLogAsn RecordAsn,
                        std::uint64_t* const Version,
                        KBuffer::SPtr& MetaDataBuffer,
                        KIoBuffer::SPtr& IoBuffer,
                        KAsyncContextBase* const ParentAsyncContext,
                        KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                    void
                    StartRead(
                        RvdLogAsn RecordAsn,
                        RvdLogStream::AsyncReadContext::ReadType Type,
                        RvdLogAsn* const ActualRecordAsn,
                        std::uint64_t* const Version,
                        KBuffer::SPtr& MetaDataBuffer,
                        KIoBuffer::SPtr& IoBuffer,
                        KAsyncContextBase* const ParentAsyncContext,
                        KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                    void
                    StartRead(
                        RvdLogAsn RecordAsn,
                        RvdLogStream::AsyncReadContext::ReadType Type,
                        RvdLogAsn* const ActualRecordAsn,
                        std::uint64_t* const Version,
                        KBuffer::SPtr& MetaDataBuffer,
                        KIoBuffer::SPtr& IoBuffer,
                        // ParentAsync is always OverlayStream object to ensure proper ordering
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

                    enum { Initial, PerformRead } _State;

                    void FSMContinue(
                        ktl::StatusCode Status
                        );

                    void OperationCompletion(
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
                    std::uint64_t* _Version;
                    KBuffer::SPtr* _MetaDataBuffer;
                    KIoBuffer::SPtr* _IoBuffer;

                    //
                    // Members needed for functionality (reused)
                    //
                    bool _RequestRefAcquired;
            };

            ktl::StatusCode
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
                        ktl::StatusCode Status
                        );

                    void OperationCompletion(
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
                    bool _RequestRefAcquired;
            };

            ktl::StatusCode
            CreateAsyncFlushAllRecordsForClose(AsyncFlushAllRecordsForClose::SPtr& Context);

            void FlushAllRecordsForClose(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                KAsyncContextBase::CompletionCallback CallbackPtr);
            
#if defined(UDRIVER) || defined(UPASSTHROUGH)
            void ForcePeriodicFlush(
                // ParentAsync is always OverlayStream object to ensure proper ordering
                KAsyncContextBase::CompletionCallback CallbackPtr);
#endif
            void RestartPeriodicTimer();

            std::uint32_t ComputeIoBufferNeeded(
                std::uint32_t RecordDataSize
            );

            inline bool IsCurrentlyExecuting(AsyncAppendOrFlushContext& Async)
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
                std::uint64_t StreamOffset,
                std::uint64_t Version,
                std::uint64_t HeadTruncationPoint
                )
            {
                _LLDestination.UpdateHeaderInformation(StreamOffset, Version, HeadTruncationPoint);
            }

            inline void ClearDestination()
            {
                _LLDestination.Clear();
            }

            inline ktl::StatusCode ExtendDestinationIoBuffer(
                KIoBuffer& IoBuffer,
                std::uint32_t IoBufferOffset,
                std::uint32_t SizeToExtend
                )
            {
                ktl::StatusCode status;

                status = _LLDestination.ExtendIoBuffer(IoBuffer,
                                                       IoBufferOffset,
                                                       SizeToExtend);
                return(status);
            }

            inline bool DestinationCopyFrom(
                LLRecordObject& Source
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
                std::uint32_t Marker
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
                KAsyncContextBase::CompletionCallback CallbackPtr)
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
                KAsyncEvent::WaitContext::SPtr& Wait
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
                ktl::StatusCode Status,
                AsyncFlushingRecordsContext& FlushingRecordsContext
                        );

            void RemoveAllFailedFlushingRecordsContext();

            ktl::StatusCode FindDataInFlushingRecords(
                RvdLogAsn& RecordAsn,
                RvdLogStream::AsyncReadContext::ReadType Type,
                std::uint64_t& Version,
                KBuffer::SPtr& MetaDataBuffer,
                KIoBuffer::SPtr& IoBuffer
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
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
            );

            void RemoveWriteFromWaitingList(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
                );

            void AddWriteToIndependentList(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
            );

            void RemoveWriteFromIndependentList(
                OverlayStream::CoalesceRecords::AsyncAppendOrFlushContext& AppendContext
                );

            void StartNextWrite(
                );

            void CompleteFlushingAsyncs(
                ktl::StatusCode Status
                );

            void PeriodicTimerCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
                );

            void PeriodicFlushCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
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
            static const std::uint32_t _CoalescingLinkageOffset;
            KNodeList<AsyncAppendOrFlushContext> _WaitingCoalescingWrites;
            bool _IsClosing;

            AsyncFlushingRecordsContext::SPtr _FlushingRecordsContext;
            AsyncFlushAllRecordsForClose::SPtr _FlushAllRecordsForClose;

            std::uint32_t _MaxCoreLoggerRecordSize;

            KAsyncEvent _AlwaysSetEvent;
            std::mutex _FRListLock;
            static const std::uint32_t _FlushingRecordsLinkageOffset;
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
            CoalesceRecords::SPtr& Context,
            std::uint32_t IoBufferSize,
            std::uint32_t MetadataBufferSize,
            std::uint32_t ReservedMetadataSize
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
                static ktl::StatusCode Create(
                    AsyncDestagingWriteContextOverlay::SPtr& Context,
                    KAllocator& Allocator,
                    std::uint32_t AllocationTag,
                    KActivityId ActivityId
                    );

                AsyncDestagingWriteContextOverlay(
                    OverlayStream& OStream,
                    ThrottledKIoBufferAllocator& ThrottledAllocator,
                    RvdLogStream& SharedLogStream,
                    RvdLog& DedicatedLogContainer,
                    RvdLogStream& DedicatedLogStream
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

                void SetOrResetTruncateOnCompletion(bool DoTruncate)
                {
                    _TruncateOnDedicatedCompletion = DoTruncate;
                }
                                
                static inline std::uint32_t
                GetDedicatedLinksOffset() { return FIELD_OFFSET(AsyncDestagingWriteContextOverlay, _DedicatedTableEntry); };

                static inline std::uint32_t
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

                void
                StartReservedWrite(
                    std::uint64_t ReserveToUse,
                    RvdLogAsn RecordAsn,
                    std::uint64_t Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    bool ForceFlush,
                    AsyncWriteContextOverlay& ParentAsyncContext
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
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DedicatedFlushCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void SharedWriteCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void SharedWriteCompletion2(
                    ktl::StatusCode Status
                    );

                void SharedWriteCompletionAfterEventSet(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void ProcessWriteCompletion(
                    bool SharedWriteCompleted,
                    ktl::StatusCode Status
                    );

                void
                ReservationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                AllocateKIoBufferCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                ReservationCompletionWorker(
                    ktl::StatusCode Status
                    );

                void
                DedicatedTimerWaitCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                SharedTimerWaitCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void
                SharedLogFullTimerWaitCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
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
                static const std::uint32_t _SharedLogFullRetryTimerInMs = 3 * 1000;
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
        CreateAsyncDestagingWriteContext(AsyncDestagingWriteContextOverlay::SPtr& Context);

        ktl::StatusCode
        CreateAsyncDestagingWriteContextObject(AsyncDestagingWriteContextOverlay::SPtr& Context);

        void UnthrottleWritesIfPossible(
            bool ReleaseOne
            );

        bool ThrottleWriteIfNeeded(
            OverlayStream::AsyncDestagingWriteContextOverlay& DestagingWriteContext
            );

        ktl::StatusCode
        AddDestagingWrite(
            KNodeTable<AsyncDestagingWriteContextOverlay>* WriteTable,
            AsyncDestagingWriteContextOverlay& DestagingWrite
        );

        ktl::StatusCode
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

        bool
        IsAsnInDestagingList(
            KNodeTable<AsyncDestagingWriteContextOverlay>& WriteTable,
            RvdLogAsn Asn
            );


        void FreeKIoBuffer(
            KActivityId ActivityId,
            std::uint32_t Size);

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

                void
                StartWrite(
                    bool LowPriorityIO,
                    RvdLogAsn RecordAsn,
                    std::uint64_t Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartWrite(
                    RvdLogAsn RecordAsn,
                    std::uint64_t Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    std::uint64_t ReserveToUse,
                    RvdLogAsn RecordAsn,
                    std::uint64_t Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    std::uint64_t ReserveToUse,
                    RvdLogAsn RecordAsn,
                    std::uint64_t Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    std::uint64_t& LogSize,
                    std::uint64_t& LogSpaceRemaining,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    bool LowPriorityIO,
                    std::uint64_t ReserveToUse,
                    RvdLogAsn RecordAsn,
                    std::uint64_t Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override;

                void
                StartReservedWrite(
                    std::uint64_t ReserveToUse,
                    RvdLogAsn RecordAsn,
                    std::uint64_t Version,
                    const KBuffer::SPtr& MetaDataBuffer,
                    const KIoBuffer::SPtr& IoBuffer,
                    bool ForceFlush,
                    bool * const SendToShared,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                CompleteRequest(
                    ktl::StatusCode Status
                );

                inline void SetSendToShared(
                    bool SendToShared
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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

                void
                StartRead(
                    RvdLogAsn RecordAsn,
                    std::uint64_t* const Version,
                    KBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartRead(
                    RvdLogAsn RecordAsn,
                    RvdLogStream::AsyncReadContext::ReadType Type,
                    RvdLogAsn* const ActualRecordAsn,
                    std::uint64_t* const Version,
                    KBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartRead(
                    RvdLogAsn RecordAsn,
                    RvdLogStream::AsyncReadContext::ReadType Type,
                    RvdLogAsn* const ActualRecordAsn,
                    std::uint64_t* const Version,
                    KBuffer::SPtr& MetaDataBuffer,
                    KIoBuffer::SPtr& IoBuffer,
                    bool* const ReadFromDedicated,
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
                ktl::StatusCode
                DetermineRecordLocation(
                    bool& ReadFromDedicated,
                    RvdLogAsn& AsnToRead,
                    RvdLogStream::AsyncReadContext::ReadType& ReadType
                    );

                ktl::StatusCode TrimLogicalLogRecord(
                    std::uint64_t& RecordStreamOffset,
                    std::uint32_t& RecordFullDataSize,
                    std::uint32_t& RecordTrimmedDataSize
                    );

                enum { Initial, ReadFromShared, ReadFromDedicated,
                       InitialCoalesce, ReadFromCoalesceBuffersExactContaining, ReadFromCoalesceDedicatedExactContaining,
                       VerifyRecord } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
        CreateAsyncReadContext(AsyncReadContext::SPtr& Context) override ;


        class AsyncMultiRecordReadContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncMultiRecordReadContextOverlay);

        public:
            AsyncMultiRecordReadContextOverlay(
                OverlayStream& OStream,
                RvdLog& DedicatedLogContainer
                );

            void
                StartRead(
                RvdLogAsn RecordAsn,
                KIoBuffer& MetaDataBuffer,
                KIoBuffer& IoBuffer,
                KAsyncContextBase* const ParentAsyncContext,
                KAsyncContextBase::CompletionCallback CallbackPtr);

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
                ktl::StatusCode Status
                );

            void OperationCompletion(
                KAsyncContextBase* const ParentAsync,
                KAsyncContextBase& Async
                );

        ktl::StatusCode
        VerifyRecordAndGatherStreamBlock(
            KIoBuffer& IoBuffer,
            KBuffer& MetadataBuffer,
            KLogicalLogInformation::MetadataBlockHeader*& RecordMetadataHeader,
            KLogicalLogInformation::StreamBlockHeader*& RecordStreamBlockHeader,
            std::uint32_t& DataSizeInRecord,
            std::uint32_t& DataOffsetInRecordMetadata
            );

        private:
            //
            // General members
            //
            static const std::uint32_t _MinimumFirstReadCompleteSize = ((128 * 1024) - 0x110);   // TODO: Pick a number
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
            std::uint8_t* _MetadataBufferPtr;
            std::uint32_t _MetadataBufferSizeLeft;
            std::uint32_t _OffsetToDataLocation;
            std::uint8_t* _IoBufferPtr;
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
        CreateAsyncMultiRecordReadContextOverlay(AsyncMultiRecordReadContextOverlay::SPtr& Context);

        ktl::StatusCode
        QueryRecordAndVerifyCompleted(
            bool ForSharedLog,
            RvdLogAsn& RecordAsn,
            RvdLogStream::AsyncReadContext::ReadType Type,
            std::uint64_t* const Version,
            RvdLogStream::RecordDisposition* const Disposition,
            std::uint32_t* const IoBufferSize,
            std::uint64_t* const DebugInfo1);

        ktl::StatusCode
        QueryRecord(
            RvdLogAsn RecordAsn,
            std::uint64_t* const Version,
            RvdLogStream::RecordDisposition* const Disposition,
            std::uint32_t* const IoBufferSize = nullptr,
            std::uint64_t* const DebugInfo1 = nullptr) override;

        ktl::StatusCode
        QueryRecord(
            RvdLogAsn& RecordAsn,
            RvdLogStream::AsyncReadContext::ReadType Type,
            std::uint64_t* const Version,
            RvdLogStream::RecordDisposition* const Disposition,
            std::uint32_t* const IoBufferSize = nullptr,
            std::uint64_t* const DebugInfo1 = nullptr) override;

        ktl::StatusCode
        QueryRecords(
            RvdLogAsn LowestAsn,
            RvdLogAsn HighestAsn,
            KArray<RvdLogStream::RecordMetadata>& ResultsArray) override ;

        ktl::StatusCode
        DeleteRecord(
            RvdLogAsn RecordAsn,
            std::uint64_t Version) override;

        void
        TruncateSharedStreamIfPossible(
            RvdLogAsn DesiredTruncationPoint,
            std::uint64_t Version
            );

        void
        Truncate(RvdLogAsn TruncationPoint, RvdLogAsn PreferredTruncationPoint) override;

        void
        TruncateBelowVersion(RvdLogAsn TruncationPoint, std::uint64_t Version) override;

        class AsyncReservationContextOverlay : public AsyncReservationContext
        {
            K_FORCE_SHARED(AsyncReservationContextOverlay);

            public:
                AsyncReservationContextOverlay(
                    OverlayStream& OStream
                    );

                void
                StartUpdateReservation(
                    std::int64_t Delta,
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
                enum { Initial, ReserveFromDedicated, Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
                std::int64_t _Delta;

                //
                // Members needed for functionality (reused)
                //
                RvdLogStream::AsyncReservationContext::SPtr _DedicatedReservation;
                bool _RequestRefAcquired;
        };

        ktl::StatusCode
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
        std::uint32_t _MaxRecordSize;
        std::int64_t _StreamSize;
        std::uint32_t _StreamMetadataSize;

        std::uint32_t _PeriodicFlushTimeInSec;
        std::uint32_t _PeriodicTimerIntervalInSec;

#if defined(UDRIVER) || defined(UPASSTHROUGH)
        std::uint32_t _PeriodicTimerTestDelayInSec;
#endif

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
        KNodeTable<AsyncDestagingWriteContextOverlay> _OutstandingDedicatedWriteTable;
        KNodeTable<AsyncDestagingWriteContextOverlay> _OutstandingSharedWriteTable;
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
        
        KLogicalLogInformation::StreamBlockHeader _RecoveredLogicalLogHeader;
        bool _GateAcquired;
        KSharedPtr<LogStreamOpenGateContext> _OpenGateContext;
        
    public:
        static const std::uint32_t _ThrottleLinkageOffset;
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
            std::uint32_t MaxRecordSize,
            std::int64_t StreamSize,
            std::uint32_t StreamMetadataSize
            );

        bool IsOpened()
        {
            return(GetObjectState() == ServiceWrapper::Opened);
        }

        static std::int32_t CompareRoutine(
            KtlLogStreamId Left,
            KtlLogStreamId Right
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
            KInvariant(_LCMBEntryIndex == (std::uint32_t)-1);
            KInvariant(Index != (std::uint32_t)-1);
            _LCMBEntryIndex = Index;
        }

        inline std::uint32_t GetLCMBEntryIndex()
        {
            return(_LCMBEntryIndex);
        }

        inline void SetStreamConfiguration(
            std::uint32_t MaxRecordSize,
            std::int64_t StreamSize,
            std::uint32_t StreamMetadataSize
        )
        {
            _MaxRecordSize = MaxRecordSize;
            _StreamSize = StreamSize;
            _StreamMetadataSize = StreamMetadataSize;
        }

        inline std::uint32_t GetMaxRecordSize()
        {
            KInvariant(_MaxRecordSize != (std::uint32_t)-1);

            return(_MaxRecordSize);
        }

        inline std::int64_t GetStreamSize()
        {
            KInvariant(_StreamSize != (std::uint32_t)-1);

            return(_StreamSize);
        }

        inline std::uint32_t GetStreamMetadataSize()
        {
            KInvariant(_StreamMetadataSize != (std::uint32_t)-1);

            return(_StreamMetadataSize);
        }

        inline void SetSharedQuota(
            std::int64_t Quota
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
                void
                StartInitializeStream(
                    RvdLogManager& LogManager,
                    RvdLog& SharedLog,
                    SharedLCMBInfoAccess& LCMBInfo,
                    KGuid& DiskId,
                    KString const * const Path,
                    const RvdLogStreamType LogStreamType,
                    KtlLogStreamId& StreamId,
                    std::uint32_t MaxRecordSize,
                    std::int64_t StreamSize,
                    std::uint32_t StreamMetadataSize,
                    KString const * const Alias,
                    std::uint32_t Flags,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                    std::uint64_t BaseSize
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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

                void
                StartDeleteStream(
                    RvdLogManager& LogManager,
                    RvdLog* const SharedLog,
                    SharedLCMBInfoAccess* const LCMBInfo,
                    KGuid& DiskId,
                    KString const * const Path,
                    KtlLogStreamId& StreamId,
                    std::uint32_t LCMBEntryIndex,
                    std::uint32_t StreamMetadataSize,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
            AsyncDeleteStreamContext::SPtr& Context,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
            );

    private:
    //
    // Free Service mangement definitions
    //
        void
        OpenToCloseTransitionCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        ktl::StatusCode
        OpenToCloseTransitionWorker(
            ktl::StatusCode Status,
            ServiceWrapper::Operation& Op,
            KAsyncServiceBase::CloseCompletionCallback CloseCompletion
            ) override;

        void
        OperationCreateCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void
        OnOperationCreate(
            ServiceWrapper::Operation& Op
            );

        void
        OperationDeleteCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void
        OnOperationDelete(
            ServiceWrapper::Operation& Op
            );

    public:
        ktl::StatusCode CreateSyncWaitContext(
            KAsyncEvent::WaitContext::SPtr& WaitContext
            );

        void ResetSyncEvent(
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
                    std::uint32_t Flags,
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
                std::uint32_t _Flags;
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
        static const std::uint32_t _DedicatedLogContainerStreamCount = 4;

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
            std::uint32_t AllocationTag
        );

        ~GlobalStreamsTable();


        ktl::StatusCode
        CreateOrGetOverlayStream(
            bool ReadOnly,
            KtlLogStreamId& StreamId,
            KGuid& DiskId,
            KString const * const Path,
            std::uint32_t MaxRecordSize,
            std::int64_t StreamSize,
            std::uint32_t StreamMetadataSize,
            OverlayStreamFreeService::SPtr& OS,
            bool& StreamCreated
            );

        ktl::StatusCode
        FindOverlayStream(
            const KtlLogStreamId& StreamId,
            OverlayStreamFreeService::SPtr& OS
            );

        bool
        ReleaseOverlayStream(
            OverlayStreamFreeService& OS
            );

        ktl::StatusCode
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
        static std::int32_t CompareRoutine(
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
            std::uint32_t AllocationTag
        );

        ~ContainerAliasToStreamTable();

    private:
        void Clear();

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
        static std::int32_t CompareRoutine(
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
            std::uint32_t AllocationTag
        );

        ~ContainerStreamToAliasTable();

    private:
        void Clear();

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

        ktl::StatusCode
        CommonConstructor();
        
    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static ktl::StatusCode CreateUnderlyingService(
            WrappedServiceBase::SPtr& Context,
            ServiceWrapper& FreeService,
            ServiceWrapper::Operation& OperationOpen,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );

        ktl::StatusCode StartServiceOpen(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr
        ) override ;

        ktl::StatusCode StartServiceClose(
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

        ktl::StatusCode GetStreamQuota(
            KtlLogStreamId StreamId,
            std::uint64_t& Quota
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
            KtlLogContainerKernel& ContainerUser
        );

        void
        RemoveKtlLogContainer(
            KtlLogContainerKernel& ContainerUser
        );

        void
        AccountForStreamOpen(
            OverlayStream& Osfs
            );

        void
        AccountForStreamClosed(
            OverlayStream& Osfs
            );

        void
        RecomputeStreamQuotas(
            bool IncludeClosedStreams,
            std::uint64_t TotalDedicatedSpace
            );

        bool IsAccelerateInActiveMode()
        {
            return(_IsAccelerateInActiveMode);
        }
        
        bool
        IsUnderThrottleLimit(
            std::uint64_t& TotalSpace,
            std::uint64_t& FreeSpace
        );

        bool
        ShouldThrottleSharedLog(
            OverlayStream::AsyncDestagingWriteContextOverlay& DestagingWriteContext,
            std::uint64_t& TotalSpace,
            std::uint64_t& FreeSpace,
            std::int64_t& LowestLsn,
            std::int64_t& HighestLsn,
            RvdLogStreamId& LowestLsnStreamId
        );

        void
        ShouldUnthrottleSharedLog(
            bool ReleaseOne
        );

        void
        AccelerateFlushesIfNeeded(
            );

        void
        AccelerateFlushTimerCompletion(
            KAsyncContextBase* const,
            KAsyncContextBase&
        );

        void
        TruncateCompletedCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
        );      
        
        std::uint32_t
        WaitingThrottledCount()
        {
            return(_ThrottledWritesList.Count());
        }               
        
    private:

        void
        StreamRecoveryCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void
        StreamFailedRecoveryCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void
        StreamFailedRecoveryQueueDeactivated(
            ServiceWrapper& Service
            );

        ktl::StatusCode
        LCEntryCallback(
            SharedLCMBInfoAccess::LCEntryEnumAsync& Async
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
            ktl::StatusCode Status
            );

        void CloseServiceFSM(
            ktl::StatusCode Status
            );

        void OpenServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void CloseServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void
        StreamQueueDeactivated(
            ServiceWrapper& Service
            );

        void
        StreamQueueDeactivatedOnCleanup(
            ServiceWrapper& Service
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

        //
        // This is a list of KtlLogContainerKernel objects exposed for
        // this container
        //
        KNodeList<KtlLogContainerKernel> _ContainerUsers;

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
        QueryLogType(std::wstring& LogType) override ;

        void
        QueryLogId(KGuid& DiskId, RvdLogId& LogId) override ;

        void
        QuerySpaceInformation(
            std::uint64_t* const TotalSpace,
            std::uint64_t* const FreeSpace = nullptr) override ;

        std::uint64_t QueryReservedSpace() override ;

        std::uint64_t QueryCurrentReservation() override ;

        std::uint32_t QueryMaxAllowedStreams() override ;

        std::uint32_t QueryMaxRecordSize()  override ;

        std::uint32_t QueryMaxUserRecordSize() override ;

        std::uint32_t QueryUserRecordSystemMetadataOverhead() override ;

        void
        QueryLsnRangeInformation(
            std::int64_t& LowestLsn,
            std::int64_t& HighestLsn,
            RvdLogStreamId& LowestLsnStreamId
            ) override ;
        
        void
        QueryCacheSize(std::int64_t* const ReadCacheSizeLimit, std::int64_t* const ReadCacheUsage) override ;

        void
        SetCacheSize(std::int64_t CacheSizeLimit) override ;

        class AsyncCreateLogStreamContextOverlay : public AsyncCreateLogStreamContext
        {
            K_FORCE_SHARED(AsyncCreateLogStreamContextOverlay);

            public:
                AsyncCreateLogStreamContextOverlay(
                    OverlayLog& OContainer
                    );

                void
                StartCreateLogStream(
                    const RvdLogStreamId& LogStreamId,
                    const RvdLogStreamType& LogStreamType,
                    RvdLogStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr) override ;

                void
                StartCreateLogStream(
                    const RvdLogStreamId& LogStreamId,
                    const RvdLogStreamType& LogStreamType,
                    KGuid& DiskId,
                    KString const * const Path,
                    std::uint32_t MaxRecordSize,
                    std::int64_t StreamSize,
                    std::uint32_t StreamMetadataSize,
                    KString const * const Alias,
                    std::uint32_t Flags,
                    OverlayStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void QueueDeactivated(
                    ServiceWrapper& Service
                    );

                void DoComplete(
                    ktl::StatusCode Status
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
        CreateAsyncCreateLogStreamContext(AsyncCreateLogStreamContext::SPtr& Context) override ;


        class AsyncDeleteLogStreamContextOverlay : public AsyncDeleteLogStreamContext
        {
            K_FORCE_SHARED(AsyncDeleteLogStreamContextOverlay);

            public:
                AsyncDeleteLogStreamContextOverlay(
                    OverlayLog& OContainer
                    );

                void
                StartDeleteLogStream(
                    const RvdLogStreamId& LogStreamId,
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
                enum { Initial, SyncStreamAccess, DeleteOnDisk, ShutdownQueue, Completed, CompletedWithError } _State;

                void QueueDeactivated(
                    ServiceWrapper& Service
                );

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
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
        CreateAsyncDeleteLogStreamContext(AsyncDeleteLogStreamContext::SPtr& Context) override ;


        class AsyncOpenLogStreamContextOverlay : public AsyncOpenLogStreamContext
        {
            K_FORCE_SHARED(AsyncOpenLogStreamContextOverlay);

            public:
                AsyncOpenLogStreamContextOverlay(
                    OverlayLog& OContainer
                    );

                void
                StartOpenLogStream(
                    const RvdLogStreamId& LogStreamId,
                    OverlayStream::SPtr& LogStream,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartOpenLogStream(
                    const RvdLogStreamId& LogStreamId,
                    RvdLogStream::SPtr& LogStream,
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
                enum { Initial, SyncStreamAccess, OpenUp, Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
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
        CreateAsyncOpenLogStreamContext(AsyncOpenLogStreamContext::SPtr& Context) override ;

        class AsyncEnumerateStreamsContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncEnumerateStreamsContextOverlay);

            friend OverlayLog;

            AsyncEnumerateStreamsContextOverlay(
                OverlayLog& OContainer
                );

            public:
                void
                StartEnumerateStreams(
                    KArray<KtlLogStreamId>& LogStreamIds,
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
                enum { Initial, Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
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
        CreateAsyncEnumerateStreamsContext(AsyncEnumerateStreamsContextOverlay::SPtr& Context);

        //** Test support API
        bool
        IsStreamIdValid(RvdLogStreamId StreamId) override ;

        bool
        GetStreamState(
            RvdLogStreamId StreamId,
            bool * const IsOpen = nullptr,
            bool * const IsClosed = nullptr,
            bool * const IsDeleted = nullptr) override ;

        bool
        IsLogFlushed() override ;

        std::uint32_t
        GetNumberOfStreams() override ;

        std::uint32_t
        GetStreams(std::uint32_t MaxResults, RvdLogStreamId* Streams) override ;

        ktl::StatusCode
        SetShutdownEvent(KAsyncEvent* const EventToSignal) override ;


        class AsyncCloseLogStreamContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCloseLogStreamContextOverlay);

            public:
                AsyncCloseLogStreamContextOverlay(
                    OverlayLog& OContainer
                );

                void
                StartCloseLogStream(
                    const OverlayStream::SPtr& OverlayStream,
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
                enum { Initial,
                       CloseStream,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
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

                void StartUpdateAlias(
                    KString const & String,
                    KtlLogStreamId LogStreamId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
                    );

                void StartRemoveAlias(
                    KString const & String,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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

        ktl::StatusCode
        CreateAsyncAliasOperationContext(
            AliasOperationContext::SPtr& Context
            );

        ktl::StatusCode LookupAlias(
            KString const & String,
            KtlLogStreamId& LogStreamId
            );

        ktl::StatusCode AddOrUpdateAlias(
            KString const & Alias,
            KtlLogStreamId& LogStreamId
            );

        ktl::StatusCode
        RemoveAliasByAlias(
            KString const & Alias,
            KtlLogStreamId& StreamId
            );

        ktl::StatusCode
        RemoveAliasByAliasNoLock(
            KString const & Alias,
            KtlLogStreamId& StreamId
            );

        ktl::StatusCode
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
        static std::int32_t CompareRoutine(
            KtlLogContainerId Left,
            KtlLogContainerId Right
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

                void
                StartInitializeContainer(
                    RvdLogManager& BaseLogManager,
                    KGuid DiskId,
                    KString const * const Path,
                    KtlLogContainerId ContainerId,
                    std::uint32_t MaxRecordSize,
                    std::uint32_t MaxNumberStreams,
                    std::wstring_view LogType,
                    std::int64_t LogSize,
                    std::uint32_t Flags,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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

                void
                StartDeleteContainer(
                    RvdLogManager& BaseLogManager,
                    KGuid DiskId,
                    KString const * const Path,
                    KtlLogContainerId ContainerId,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr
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
                    ktl::StatusCode Status
                    );

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void DeleteStreamCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                ktl::StatusCode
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
                std::atomic<std::int32_t> _DeleteStreamAsyncCount;
        };

        ktl::StatusCode
        CreateAsyncDeleteContainerContext(
            AsyncDeleteContainerContext::SPtr& Context
            );


    //
    // Free Service mangement definitions
    //
        void
        OperationCreateCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void
        OnOperationCreate(
            ServiceWrapper::Operation& Op
            );

        void
        OperationDeleteCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void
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
                                std::uint32_t MaxRecordSize,
                                std::uint32_t MaxNumberStreams,
                                std::wstring_view LogType,
                                std::int64_t LogSize,
                                std::uint32_t Flags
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
        std::atomic<std::uint32_t> _OnListCount;
};

class GlobalContainersTable : public GlobalTable<OverlayLogFreeService, KtlLogContainerId>
{
    public:
        GlobalContainersTable(
            OverlayManager& OM,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
            );

        ~GlobalContainersTable();

        ktl::StatusCode
        CreateOrGetOverlayContainer(
            const KGuid& DiskId,
            const KtlLogContainerId& ContainerId,
            OverlayLogFreeService::SPtr& OC,
            bool& ContainerCreated
            );

        bool
        ReleaseOverlayContainer(
            OverlayLogFreeService& OC
            );

        ktl::StatusCode
        GetFirstContainer(
            OverlayLogFreeService::SPtr& OC
            );

        void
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

        void
        StartWaitForGate(
            KGuid& DiskId,
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr);

        void
        ReleaseGate(
            OverlayStream& OStream
        );

    private:
        enum { Initial, WaitForQuanta, Completed, CompletedWithError } _State;

        void FSMContinue(
            ktl::StatusCode Status
            );

        void OperationCompleted(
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
        static ktl::StatusCode Create(
           OverlayManager::SPtr& Result,
           KtlLogManager::MemoryThrottleLimits& MemoryThrottleLimits,
           KtlLogManager::SharedLogContainerSettings& SharedLogContainerSettings,
           KtlLogManager::AcceleratedFlushLimits& AcceleratedFlushLimits,
           KAllocator& Allocator,
           std::uint32_t AllocationTag
        );

    //
    // Methods needed to satisfy WrappedServiceBase
    //
        static ktl::StatusCode CreateUnderlyingService(
            WrappedServiceBase::SPtr& Context,
            ServiceWrapper& FreeService,
            ServiceWrapper::Operation& OperationOpen,
            KAllocator& Allocator,
            std::uint32_t AllocationTag
        );

        ktl::StatusCode StartServiceOpen(
            KAsyncContextBase* const ParentAsync,
            OpenCompletionCallback OpenCallbackPtr,
            KAsyncGlobalContext* const GlobalContextOverride = nullptr
        );

        ktl::StatusCode StartServiceClose(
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
        std::uint32_t _GateCount;

        ktl::StatusCode CreateOrGetLogStreamGate(
            KGuid& DiskId,
            KQuotaGate::SPtr& Gate
        );

        ktl::StatusCode FindLogStreamGate(
            KGuid& DiskId,
            KQuotaGate::SPtr& Gate
        );

        std::uint32_t DeactivateAllLogStreamGates();

        ktl::StatusCode CreateLogStreamOpenGateContext(
            LogStreamOpenGateContext::SPtr& Context
        );

        ktl::StatusCode MapPathToDiskId(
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
            ktl::StatusCode Status
            );

        void CloseServiceFSM(
            ktl::StatusCode Status
            );

        void CloseServiceCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void QueryVolumeListCompletion(
            KAsyncContextBase* const ParentAsync,
            KAsyncContextBase& Async
            );

        void QueueDeactivated(
            ServiceWrapper& Service
        );

    //
    // RvdLogManager Methods
    //
    public:
        ktl::StatusCode
        Activate(
            KAsyncContextBase* const ParentAsyncContext,
            KAsyncContextBase::CompletionCallback CallbackPtr) override ;

        void
        Deactivate() override;

        class AsyncEnumerateLogsOverlay : public AsyncEnumerateLogs
        {
            K_FORCE_SHARED(AsyncEnumerateLogsOverlay);

            public:
                AsyncEnumerateLogsOverlay(
                    OverlayManager& OM
                );

                void
                StartEnumerateLogs(
                    const KGuid& DiskId,
                    KArray<RvdLogId>& LogIdArray,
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
                void OperationCompletion(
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

        ktl::StatusCode
        CreateAsyncEnumerateLogsContext(AsyncEnumerateLogs::SPtr& Context) override;


        class AsyncCreateLogOverlay : public AsyncCreateLog
        {
            K_FORCE_SHARED(AsyncCreateLogOverlay);

            public:
                AsyncCreateLogOverlay(
                    OverlayManager& OM
                );

                void
                StartCreateLog(
                    KGuid const& DiskId,
                    KString const * const Path,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    std::int64_t LogSize,
                    std::uint32_t MaxAllowedStreams,
                    std::uint32_t MaxRecordSize,
                    std::uint32_t Flags,
                    OverlayLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                void
                StartCreateLog(
                    KGuid const& DiskId,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    std::int64_t LogSize,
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

                void
                StartCreateLog(
                    KGuid const& DiskId,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    std::int64_t LogSize,
                    std::uint32_t MaxAllowedStreams,
                    std::uint32_t MaxRecordSize,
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

                void
                StartCreateLog(
                    std::wstring_view FullyQualifiedLogFilePath,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    std::int64_t LogSize,
                    std::uint32_t MaxAllowedStreams,
                    std::uint32_t MaxRecordSize,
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

                void
                StartCreateLog(
                    KGuid const& DiskId,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    std::int64_t LogSize,
                    std::uint32_t MaxAllowedStreams,
                    std::uint32_t MaxRecordSize,
                    std::uint32_t Flags,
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

                void
                StartCreateLog(
                    std::wstring_view FullyQualifiedLogFilePath,
                    RvdLogId const& LogId,
                    std::wstring_view LogType,
                    std::int64_t LogSize,
                    std::uint32_t MaxAllowedStreams,
                    std::uint32_t MaxRecordSize,
                    std::uint32_t Flags,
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
                );

                void
                QueueDeactivated(
                    ServiceWrapper& Service
                    );

            private:
                //
                // General members
                //
                OverlayManager::SPtr _OM;
                static const std::uint32_t _DefaultMaxNumberStreams = 1024; // Should match RvdLogOnDiskConfig::_DefaultMaxNumberOfStreams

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
        CreateAsyncCreateLogContext(AsyncCreateLog::SPtr& Context) override ;


        class AsyncOpenLogOverlay : public AsyncOpenLog
        {
            K_FORCE_SHARED(AsyncOpenLogOverlay);

            public:
                AsyncOpenLogOverlay(
                    OverlayManager& OM
                );

                void
                StartOpenLog(
                    const KGuid& DiskId,
                    KString const * const Path,
                    const RvdLogId& LogId,
                    OverlayLog::SPtr& Log,
                    KAsyncContextBase* const ParentAsyncContext,
                    KAsyncContextBase::CompletionCallback CallbackPtr);

                void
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

                void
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
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
                );

                void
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
                bool _OCReferenced;
                ktl::StatusCode _FinalStatus;
        };

        ktl::StatusCode
        CreateAsyncOpenLogContext(AsyncOpenLog::SPtr& Context) override ;


        class AsyncQueryLogIdOverlay : public AsyncQueryLogId
        {
            K_FORCE_SHARED(AsyncQueryLogIdOverlay);

            public:
                AsyncQueryLogIdOverlay(
                    OverlayManager& OM
                );

            void
            StartQueryLogId(
                std::wstring_view FullyQualifiedLogFilePath,
                RvdLogId& LogId,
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
                enum { Initial,
                       QueryLogId,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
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
        CreateAsyncQueryLogIdContext(AsyncQueryLogId::SPtr& Context) override ;

        class AsyncCloseLogOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncCloseLogOverlay);

            public:
                AsyncCloseLogOverlay(
                    OverlayManager& OM
                );

                void
                StartCloseLog(
                    const OverlayLog::SPtr& OverlayLog,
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
                enum { Initial,
                       CloseLog, Cleanup,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
                );

                void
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
                bool _OCReferenced;
                ktl::StatusCode _FinalStatus;
        };

        ktl::StatusCode
        CreateAsyncCloseLogContext(AsyncCloseLogOverlay::SPtr& Context);


        class AsyncDeleteLogOverlay : public AsyncDeleteLog
        {
            K_FORCE_SHARED(AsyncDeleteLogOverlay);

            public:
                AsyncDeleteLogOverlay(
                    OverlayManager& OM
                );

                void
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

                void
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

                void
                StartDeleteLog(
                    const KGuid& DiskId,
                    KString const * const Path,
                    const RvdLogId& LogId,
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
                enum { Initial,
                       DeleteLog, Cleanup,
                       Completed, CompletedWithError } _State;

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
                    KAsyncContextBase* const ParentAsync,
                    KAsyncContextBase& Async
                    );

                void DoComplete(
                    ktl::StatusCode Status
                );

                void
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
                bool _OCReferenced;
                ktl::StatusCode _FinalStatus;
        };

        ktl::StatusCode
        CreateAsyncDeleteLogContext(AsyncDeleteLog::SPtr& Context) override ;

        class AsyncConfigureContextOverlay : public KAsyncContextBase
        {
            K_FORCE_SHARED(AsyncConfigureContextOverlay);

            public:
                AsyncConfigureContextOverlay(
                    OverlayManager& OM
                    );

                void
                StartConfigure(
                    std::uint32_t ControlCode,
                    KBuffer* const InBuffer,
                    std::uint32_t& Result,
                    KBuffer::SPtr& OutBuffer,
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
                enum { Initial, Completed } _State;

                void
                DoComplete(
                    ktl::StatusCode Status
                );

                void FSMContinue(
                    ktl::StatusCode Status
                    );

                void OperationCompletion(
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
                std::uint32_t _Code;
                KBuffer::SPtr _InBuffer;
                std::uint32_t* _Result;
                KBuffer::SPtr* _OutBuffer;

                //
                // Members needed for functionality (reused)
                //
        };

        ktl::StatusCode
        CreateAsyncConfigureContext(AsyncConfigureContextOverlay::SPtr& Context);


        ktl::StatusCode
        RegisterVerificationCallback(
            const RvdLogStreamType& LogStreamType,
            RvdLogManager::VerificationCallback Callback) override ;

        RvdLogManager::VerificationCallback
        UnRegisterVerificationCallback(const RvdLogStreamType& LogStreamType) override ;

        RvdLogManager::VerificationCallback
        QueryVerificationCallback(const RvdLogStreamType& LogStreamType) override ;

        void FreeKIoBuffer(
            KActivityId ActivityId,
            std::uint32_t Size
        );

        ktl::StatusCode
        CreateAsyncAllocateKIoBufferContext(
            ThrottledKIoBufferAllocator::AsyncAllocateKIoBufferContext::SPtr& Context);

        ThrottledKIoBufferAllocator* GetThrottledAllocator()
        {
            return(_ThrottledAllocator.RawPtr());
        }

        std::int64_t GetPinnedMemoryLimit()
        {
            return(_MemoryThrottleLimits.PinnedMemoryLimit);
        }

        void GetPeriodicTimerSettings(
            std::uint32_t& PeriodicFlushTimeInSec,
            std::uint32_t& PeriodicTimerIntervalInSec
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
        
        ktl::StatusCode MapSharedLogDefaultSettings(
            KGuid& DiskId,
            KString::CSPtr& Path,
            KtlLogContainerId& LogId,
            std::int64_t& LogSize,
            std::uint32_t& MaxAllowedStreams,
            std::uint32_t& MaxRecordSize,
            std::uint32_t& Flags
        );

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
            std::uint32_t IoBufferElementSize
            )
        {
            std::int64_t pinnedIoBufferUsage = (_PinnedIoBufferUsage += IoBufferElementSize);
            KInvariant(pinnedIoBufferUsage >= 0);
            return(pinnedIoBufferUsage);
        }

        inline std::int64_t DecrementPinnedIoBufferUsage(
            std::uint32_t IoBufferElementSize
            )
        {
            std::int64_t pinnedIoBufferUsage = (_PinnedIoBufferUsage -= IoBufferElementSize);
            KInvariant(pinnedIoBufferUsage >= 0);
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

#if defined(UDRIVER) || defined(UPASSTHROUGH)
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
#endif

#if defined(UPASSTHROUGH)
        ktl::StatusCode CreateOpenWaitContext(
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
        std::int32_t _ActiveCount;
                
        OverlayLogFreeService::SPtr _LastOverlayLogFS;
        ServiceWrapper::Operation::SPtr _CloseOperation;
        ktl::StatusCode _FinalStatus;

        ThrottledKIoBufferAllocator::SPtr _ThrottledAllocator;
        KtlLogManager::MemoryThrottleLimits _MemoryThrottleLimits;
        KtlLogManager::SharedLogContainerSettings _SharedLogContainerSettings;
        KtlLogManager::AcceleratedFlushLimits _AcceleratedFlushLimits;
        
        std::atomic<std::int64_t> _PinnedIoBufferUsage;
#if DBG
        std::atomic<std::int32_t> _PinMemoryFailureCount;
#endif

#if defined(UDRIVER) || defined(UPASSTHROUGH)
        std::atomic<std::int32_t> _UsageCount;
#endif

#if defined(UPASSTHROUGH)
        KAsyncEvent _OpenWaitEvent;
#endif
        
};


