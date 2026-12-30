/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KtlCoreAllocator.cpp

    Description:
        Types and definition published by the KtlSystemBase class

    History:

--*/

#include <cstdlib>
#include <cstring>
#include <new>
#include <unistd.h>
#include <ktl.h>

//** KtlCoreAllocator implementation
KtlCoreAllocator::KtlCoreAllocator(KtlSystemBase* const System)
    :   _System(reinterpret_cast<KtlSystem * const>(System)),
        _HeapEmptyEvent(nullptr)
{
}

KtlCoreAllocator::~KtlCoreAllocator()
{
    // Hold dtor until HeapWentEmptyNotification() is not in interlocked section
    {
        std::lock_guard guard(_ThisLock);
        KAssert(_HeapEmptyEvent == nullptr);
    }
}

void*
KtlCoreAllocator::Alloc(/* [in] */ size_t Size)
{
    return AllocWithTag(Size, KTL_TAG_BASE);
}

KtlSystem&
KtlCoreAllocator::GetKtlSystem()
{
    KInvariant(_System != nullptr);
    return *_System;
}

void
KtlCoreAllocator::SignalWhenEmpty(KEvent& HeapEmptyEvent)
{
    {
        std::lock_guard guard(_ThisLock);
        KAssert(_HeapEmptyEvent == nullptr);
        _HeapEmptyEvent = &HeapEmptyEvent;
    }

    HeapWentEmptyNotification();
}

void
KtlCoreAllocator::HeapWentEmptyNotification()
{
    {
        std::lock_guard guard(_ThisLock);
        if (_HeapEmptyEvent && GetAllocsRemaining() == 0)
        {
            // Heap is empty and notification and locking is being requested - signal empty
            // and lock the allocator
            _IsLocked = true;
            _HeapEmptyEvent->SetEvent();
            _HeapEmptyEvent = nullptr;
        }
    }
}

void
KtlCoreAllocator::ClearHeapEmptyEvent()
{
    {
        std::lock_guard guard(_ThisLock);
        _HeapEmptyEvent = nullptr;
        // NOTE: Leaves _IsLocked set
    }
}

bool
KtlCoreAllocator::GetIsLocked()
{
    return _IsLocked;
}

void* KtlCoreNonPageAlignedAllocator::AllocWithTag(/* [in] */ size_t size, std::uint32_t)
{
#if defined(TRACK_ALLOCATIONS)
    if (size > SIZE_MAX - sizeof(Preamble)) { return nullptr; }
    auto block = std::malloc(sizeof(Preamble) + size);
    if (!block) { return nullptr; }
    K_LOCK_BLOCK(_ThisLock)
    {
        if (!_IsLocked)
        {
            auto header = new (block) Preamble{};
            _AllocatedEntries.AppendTail(header);
            ++_TrackedCount;
            _TotalAllocations += size;
            return header + 1;
        }
    }
    std::free(block);
    return nullptr;
#else
    auto block = std::malloc(size);
    if (!block) { return nullptr; }
    if (_AllocationCountsEnabled) { ++Counter(block); }
    if (_IsLocked)
    {
        Free(block);
        return nullptr;
    }
    return block;
#endif
}

void KtlCoreNonPageAlignedAllocator::Free(/* [in] */ void* block)
{
    if (!block) { return; }
    bool maybeEmpty = false;
#if defined(TRACK_ALLOCATIONS)
    auto header = static_cast<Preamble*>(block) - 1;
    K_LOCK_BLOCK(_ThisLock)
    {
        _AllocatedEntries.Remove(header);
        maybeEmpty = --_TrackedCount == 0;
    }
    header->~Preamble();
    std::free(header);
#else
    if (_AllocationCountsEnabled) { maybeEmpty = --Counter(block) == 0; }
    std::free(block);
#endif
    if (maybeEmpty) { HeapWentEmptyNotification(); }
}

std::uint64_t KtlCoreNonPageAlignedAllocator::GetAllocsRemaining()
{
#if defined(TRACK_ALLOCATIONS)
    return _TrackedCount.load();
#else
    std::uint64_t count = 0;
    for (auto const& bucket : _AllocationCounts) { count += bucket.load(); }
    return count;
#endif
}

//* page-aligned allocator implementation
KtlCorePageAlignedAllocator::KtlCorePageAlignedAllocator(KtlSystemBase* const System)
    :   KtlCoreAllocator(System)
{
}

KtlCorePageAlignedAllocator::~KtlCorePageAlignedAllocator()
{
}

void*
KtlCorePageAlignedAllocator::AllocWithTag(/* [in] */ size_t Size, /* [in] */ std::uint32_t)
{
    auto result = ::operator new(Size, static_cast<std::align_val_t>(::getpagesize()), std::nothrow);
    if (!result) { return nullptr; }
    ++_AllocationCount;
    if (_IsLocked)
    {
        Free(result);
        return nullptr;
    }
    std::memset(result, 0, Size);
#if defined(TRACK_ALLOCATIONS)
    _TotalAllocations += Size;
#endif
    return result;
}

void
KtlCorePageAlignedAllocator::Free(/* [in] */ void* Mem)
{
    if (Mem != nullptr)
    {
        KInvariant(_AllocationCount > 0);
        ::operator delete(Mem, static_cast<std::align_val_t>(::getpagesize()));
        if (--_AllocationCount == 0)
        {
            // Report possible empty heap
            HeapWentEmptyNotification();
        }
    }
}

std::uint64_t
KtlCorePageAlignedAllocator::GetAllocsRemaining()
{
    return _AllocationCount.load();
}

void
KtlCorePageAlignedAllocator::DebugDump()
{
}

//
// KInvariant hook support
//
std::uint8_t DefaultKInvariantCallout(
    /* [in] */ const char* Condition,
    /* [in] */ const char* File,
    /* [in] */ std::uint32_t Line
    )
{
    static_cast<void>(Condition);
    static_cast<void>(File);
    static_cast<void>(Line);

    //
    // Default behavior is to assert or crash system
    //
    return(true);
}

std::atomic<KInvariantCalloutType> KInvariantCallout{DefaultKInvariantCallout};

KInvariantCalloutType SetKInvariantCallout(
    /* [in] */ KInvariantCalloutType Callout
)
{
    return KInvariantCallout.exchange(Callout);
}
