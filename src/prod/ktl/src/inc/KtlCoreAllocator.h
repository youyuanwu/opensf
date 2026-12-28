/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KtlCoreAllocator.h

    Description:
        Types and definition published by the KtlSystemBase class

    History:

--*/

#pragma once

#if DBG
#ifndef TRACK_ALLOCATIONS
#define TRACK_ALLOCATIONS
#endif
#endif

#include <atomic>
#include <ktl.h>
#if !defined(KTL_CORE_LIB)
#include <ktrace.h>
#endif

class KtlSystemBase;
class KtlCoreAllocator : public KAllocator
{
public:
    KtlCoreAllocator(KtlSystemBase* const System);
    virtual ~KtlCoreAllocator();

    PVOID
    Alloc(__in size_t Size);

    KtlSystem&
    GetKtlSystem();

		#if DBG
			ULONGLONG 
			GetTotalAllocations() override { return _TotalAllocations.load(); }
		#endif

protected:
    VOID
    HeapWentEmptyNotification();

protected:
    KSpinLock           _ThisLock;
    std::atomic<bool>   _IsLocked{false};
		#if defined(TRACK_ALLOCATIONS)
			std::atomic<ULONGLONG> _TotalAllocations{0};
		#endif

private:
    // API for KtlSystemBase
    friend class KtlSystemBase;

    VOID
    SignalWhenEmpty(KEvent& HeapEmptyEvent);

    VOID
    ClearHeapEmptyEvent();

    BOOLEAN
    GetIsLocked();

    virtual VOID
    DebugDump() = 0;

private:
    KtlSystem* const    _System;
    KEvent*             _HeapEmptyEvent;
};

//* Non-page aligned allocator (paged and non-paged)

class KtlCoreNonPageAlignedAllocator : public KtlCoreAllocator
{
public:
    explicit KtlCoreNonPageAlignedAllocator(KtlSystemBase* system) : KtlCoreAllocator(system) {}

    PVOID
    AllocWithTag(__in size_t Size, __in ULONG Tag);

    VOID
    Free(__in PVOID Mem);

    ULONGLONG
    GetAllocsRemaining();

    void SetEnableAllocationCounters(bool enabled) { _AllocationCountsEnabled = enabled; }

protected:
    VOID
    DebugDump();

private:
    std::atomic<bool> _AllocationCountsEnabled{true};
#if defined(TRACK_ALLOCATIONS)
    struct alignas(16) Preamble
    {
        KListEntry ListEntry;
    };
    KNodeList<Preamble> _AllocatedEntries{offsetof(Preamble, ListEntry)};
    std::atomic<size_t> _TrackedCount{0};
#else
    static constexpr size_t BucketCount = 64;
    alignas(16) std::atomic<LONG> _AllocationCounts[BucketCount]{};

    std::atomic<LONG>& Counter(void* address)
    {
        return _AllocationCounts[(reinterpret_cast<uintptr_t>(address) >> 4) & (BucketCount - 1)];
    }
#endif

};

inline VOID
KtlCoreNonPageAlignedAllocator::DebugDump()
{
#ifndef PLATFORM_UNIX
#if defined(TRACK_ALLOCATIONS)
    K_LOCK_BLOCK(_ThisLock)
    {
        Preamble*   next = _AllocatedEntries.PeekHead();
        while (next != nullptr)
        {
            auto object = reinterpret_cast<UCHAR*>(next + 1) + KAllocatorSupport::AllocationBlockOverhead;
            KDbgPrintf("\t\t@:  0x%016llx: Allocation Caller: 0x%016llx; Size: %u\n",
                next,
                KAllocatorSupport::GetAllocationCaller(object),
                KAllocatorSupport::GetAllocatedSize(object));

            next = _AllocatedEntries.Successor(next);
        }
    }
#else
    KDbgPrintf("Debug dump not available for retail builds + user mode");
#endif
#endif
}


//* Page-aligned allocator
class KtlCorePageAlignedAllocator : public KtlCoreAllocator
{
public:
    KtlCorePageAlignedAllocator(KtlSystemBase* const system);
    virtual ~KtlCorePageAlignedAllocator();

    PVOID
    AllocWithTag(__in size_t Size, __in ULONG Tag);

    VOID
    Free(__in PVOID Mem);

    ULONGLONG
    GetAllocsRemaining();

protected:
    VOID
    DebugDump();

protected:
    std::atomic<LONGLONG> _AllocationCount{0};
};

