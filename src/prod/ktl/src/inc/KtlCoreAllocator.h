/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KtlCoreAllocator.h

    Description:
        Types and definition published by the KtlSystemBase class

    History:

--*/

#pragma once

#include <cstdint>
#include <mutex>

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

    void*
    Alloc(/* [in] */ size_t Size) override;

    KtlSystem&
    GetKtlSystem() override;

		#if DBG
			std::uint64_t
			GetTotalAllocations() override { return _TotalAllocations.load(); }
		#endif

protected:
    void
    HeapWentEmptyNotification();

protected:
    std::mutex           _ThisLock;
    std::atomic<bool>   _IsLocked{false};
		#if defined(TRACK_ALLOCATIONS)
			std::atomic<std::uint64_t> _TotalAllocations{0};
		#endif

private:
    // API for KtlSystemBase
    friend class KtlSystemBase;

    void
    SignalWhenEmpty(KEvent& HeapEmptyEvent);

    void
    ClearHeapEmptyEvent();

    bool
    GetIsLocked();

    virtual void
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

    void*
    AllocWithTag(/* [in] */ size_t Size, /* [in] */ std::uint32_t Tag);

    void
    Free(/* [in] */ void* Mem);

    std::uint64_t
    GetAllocsRemaining();

    void SetEnableAllocationCounters(bool enabled) { _AllocationCountsEnabled = enabled; }

protected:
    void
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
    alignas(16) std::atomic<std::int32_t> _AllocationCounts[BucketCount]{};

    std::atomic<std::int32_t>& Counter(void* address)
    {
        return _AllocationCounts[(reinterpret_cast<std::uintptr_t>(address) >> 4) & (BucketCount - 1)];
    }
#endif

};

inline void
KtlCoreNonPageAlignedAllocator::DebugDump()
{
}


//* Page-aligned allocator
class KtlCorePageAlignedAllocator : public KtlCoreAllocator
{
public:
    KtlCorePageAlignedAllocator(KtlSystemBase* const system);
    virtual ~KtlCorePageAlignedAllocator();

    void*
    AllocWithTag(/* [in] */ size_t Size, /* [in] */ std::uint32_t Tag);

    void
    Free(/* [in] */ void* Mem);

    std::uint64_t
    GetAllocsRemaining();

protected:
    void
    DebugDump();

protected:
    std::atomic<std::int64_t> _AllocationCount{0};
};

