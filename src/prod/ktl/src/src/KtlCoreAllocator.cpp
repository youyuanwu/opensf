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
    _ThisLock.Acquire();
    {
        KAssert(_HeapEmptyEvent == nullptr);
    }
    _ThisLock.Release();
}

PVOID
KtlCoreAllocator::Alloc(__in size_t Size)
{
    return AllocWithTag(Size, KTL_TAG_BASE);
}

KtlSystem&
KtlCoreAllocator::GetKtlSystem()
{
    KInvariant(_System != nullptr);
    return *_System;
}

VOID
KtlCoreAllocator::SignalWhenEmpty(KEvent& HeapEmptyEvent)
{
    _ThisLock.Acquire();
    {
        KAssert(_HeapEmptyEvent == nullptr);
        _HeapEmptyEvent = &HeapEmptyEvent;
    }
    _ThisLock.Release();

    HeapWentEmptyNotification();
}

VOID
KtlCoreAllocator::HeapWentEmptyNotification()
{
    _ThisLock.Acquire();
    {
        if (_HeapEmptyEvent && GetAllocsRemaining() == 0)
        {
            // Heap is empty and notification and locking is being requested - signal empty
            // and lock the allocator
            _IsLocked = TRUE;
            _HeapEmptyEvent->SetEvent();
            _HeapEmptyEvent = nullptr;
        }
    }
    _ThisLock.Release();
}

VOID
KtlCoreAllocator::ClearHeapEmptyEvent()
{
    _ThisLock.Acquire();
    {
        _HeapEmptyEvent = nullptr;
        // NOTE: Leaves _IsLocked set
    }
    _ThisLock.Release();
}

BOOLEAN
KtlCoreAllocator::GetIsLocked()
{
    return _IsLocked;
}

void* KtlCoreNonPageAlignedAllocator::AllocWithTag(size_t size, ULONG)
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

void KtlCoreNonPageAlignedAllocator::Free(void* block)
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

ULONGLONG KtlCoreNonPageAlignedAllocator::GetAllocsRemaining()
{
#if defined(TRACK_ALLOCATIONS)
    return _TrackedCount.load();
#else
    ULONGLONG count = 0;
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

PVOID
KtlCorePageAlignedAllocator::AllocWithTag(__in size_t Size, __in ULONG)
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

VOID
KtlCorePageAlignedAllocator::Free(__in PVOID Mem)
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

ULONGLONG
KtlCorePageAlignedAllocator::GetAllocsRemaining()
{
    return _AllocationCount.load();
}

VOID
KtlCorePageAlignedAllocator::DebugDump()
{
}

//
// KInvariant hook support
//
BOOLEAN DefaultKInvariantCallout(
    __in LPCSTR Condition,
    __in LPCSTR File,
    __in ULONG Line
    )
{
    UNREFERENCED_PARAMETER(Condition);
    UNREFERENCED_PARAMETER(File);
    UNREFERENCED_PARAMETER(Line);

    //
    // Default behavior is to assert or crash system
    //
    return(TRUE);
}

std::atomic<KInvariantCalloutType> KInvariantCallout{DefaultKInvariantCallout};

KInvariantCalloutType SetKInvariantCallout(
    __in KInvariantCalloutType Callout
)
{
    return KInvariantCallout.exchange(Callout);
}
