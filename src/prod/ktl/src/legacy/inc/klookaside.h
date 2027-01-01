/*++

Copyright (c) 2011,2017  Microsoft Corporation

Module Name:

    klookaside.h

Abstract:

    This file defines a lookaside allocator for KShared objects that have Reuse method, such as a KAsyncBaseContext.

Author:
    Norbert P. Kusters (norbertk) 15-Nov-2011
    Richhas 2/2/17 - updated docs and style

Environment:
    Kernel mode and User mode

Notes:

--*/

#pragma once
#include <mutex>

#include <chrono>
#include <vector>

template <class T>
class KLookaside : public KObject<KLookaside<T>>,
                   public KShared<KLookaside<T>> 
{
    K_FORCE_SHARED(KLookaside);

    public:

        // Caller supplied allocation and deallocation methods for this KLookaside's T
        typedef KDelegate<T* ()> AllocateRoutine;
        typedef KDelegate<void (/* [in] */ T*)> FreeRoutine;

        /* KLookaside instance factory
            This routine creates a lookaside allocator for the given type.  The base allocate and free routine are provided as delegates.
            This lookaside allocator will keep an array of the given 'LookasideSize' to store pre-allocated objects.

            Arguments:
                Allocate            - Supplies the base allocate routine.
                LookasideAllocator  - Returns the newly created lookaside allocator.
                Allocator           - Supplies the allocator.
                AllocationTag       - Supplies the allocation tag.
                MinimumDepth        - Minimum number of items kept in the cache - default 4
                MaximumDepth        - Maximum number of items kept in the cache - default 256
                BalanceIntervalInMs - Balance interval in ms (UINT32_MAX == forever) - default 3 secs
				      This interval control the maximum rate at which the pool size of cached T's will be adjusted - this 
				      adjusting only happens when Allocate() or Free() are called. 

            Return Value:
                STATUS_INSUFFICIENT_RESOURCES
                STATUS_SUCCESS
        */
        static ktl::StatusCode
        Create(
            /* [in] */ AllocateRoutine Allocate,
            /* [in] */ FreeRoutine Free,
            /* [out] */ KSharedPtr<KLookaside<T>>& LookasideAllocator,
            /* [in] */ KAllocator& Allocator,
            /* [in] */ std::uint32_t AllocationTag,
            /* [in] */ std::uint32_t MinimumDepth = 4,
            /* [in] */ std::uint32_t MaximumDepth = 256,
            /* [in] */ std::uint32_t BalanceIntervalInMs = 3000
            );

        /*  Allocate an instanse of T from the pool
            
            This routine allocates a new item of type T.  The allocation is made by checking the lookaside list first and otherwise
            defaults to the base allocator.

            Arguments:
                None.

            Return Value:
                A pointer to the newly allocate object or nullptr if out of resource.
        */
        T* Allocate();


        /*++ Release an instance of T back into the current KLookaside pool

            This routine frees the given element, adding to the lookaside list if the lookaside list is not full, otherwise
            sending the free to the base allocator.

            Arguments:
                ToFree  - Supplies the item to free.
                          NOTE: The caller is responsible for making sure that the T instance being freed is in a re-usable state. There 
                                are number of ways this is typically done: explicitly clear it field-by-field, call the dtor that cleans up, 
				and/or call the in_place ctor "new (&T) T(....)

            Return Value:
                None.
        */
        void Free(/* [in] */ T* ToFree);

        //* Reset the cache
        void Clear();

        //* Get current cache size
        std::uint32_t Count();

    private:
        KLookaside(
            /* [in] */ AllocateRoutine AllocateCallback,
            /* [in] */ FreeRoutine FreeCallback,
            /* [in] */ std::uint32_t MinimumDepth,
            /* [in] */ std::uint32_t MaximumDepth,
            /* [in] */ std::uint32_t BalanceIntervalInMs);

        void AdjustDepth();

private:
        std::mutex _SpinLock;
        std::vector<T*> _LookasideList;
        AllocateRoutine _AllocateCallback;
        FreeRoutine _FreeCallback;
        std::chrono::steady_clock::time_point _NextBalance{};
        std::uint32_t _TargetDepth;
        std::uint64_t _TotalAllocates;
        std::uint64_t _TotalAllocateMisses;
        std::uint32_t _MinimumDepth;
        std::uint32_t _MaximumDepth;
        std::chrono::milliseconds _BalanceInterval;
};

template <class T> inline
KLookaside<T>::KLookaside(
    /* [in] */ AllocateRoutine AllocateCallback,
    /* [in] */ FreeRoutine FreeCallback,
    /* [in] */ std::uint32_t MinimumDepth,
    /* [in] */ std::uint32_t MaximumDepth,
    /* [in] */ std::uint32_t BalanceIntervalInMs
    )
{
    _AllocateCallback = AllocateCallback;
    _FreeCallback = FreeCallback;
    _TargetDepth = MinimumDepth;
    _TotalAllocates = 0;
    _TotalAllocateMisses = 0;
    _MinimumDepth = MinimumDepth;
    _MaximumDepth = MaximumDepth;
    _BalanceInterval = std::chrono::milliseconds(BalanceIntervalInMs);
    try { _LookasideList.reserve(MaximumDepth); }
    catch (std::bad_alloc const&) { this->SetConstructorStatus(ktl::status::insufficient_resources); }
}

template <class T> inline
KLookaside<T>::~KLookaside()
{
    Clear();
}

template <class T> inline
void
KLookaside<T>::Clear()
{
    _SpinLock.lock();

    for (auto item : _LookasideList)
    {
        _FreeCallback(item);
    }

    _LookasideList.clear();
    _SpinLock.unlock();
}

template <class T> inline
std::uint32_t
KLookaside<T>::Count()
{
    std::uint32_t n;

    _SpinLock.lock();
        n = static_cast<std::uint32_t>(_LookasideList.size());
    _SpinLock.unlock();
    return n;
}

template <class T> inline
ktl::StatusCode KLookaside<T>::Create(
    /* [in] */ AllocateRoutine Allocate,
    /* [in] */ FreeRoutine Free,
    /* [out] */ KSharedPtr<KLookaside<T>>& LookasideAllocator,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ std::uint32_t MinimumDepth,
    /* [in] */ std::uint32_t MaximumDepth,
    /* [in] */ std::uint32_t BalanceIntervalInMs
    )
{
    ktl::StatusCode status;

    LookasideAllocator = _new(AllocationTag, Allocator) KLookaside(Allocate, Free, MinimumDepth, MaximumDepth, BalanceIntervalInMs);

    if (!LookasideAllocator) 
    {
        return ktl::status::insufficient_resources;
    }

    status = LookasideAllocator->Status();
    if (!ktl::status::succeeded(status))
    {
        LookasideAllocator = nullptr;
        return status;
    }

    return ktl::status::success;
}

template <class T> inline
T* KLookaside<T>::Allocate()
{
    _SpinLock.lock();

    auto const now = std::chrono::steady_clock::now();
    if (now >= _NextBalance)
    {
        // Re-adjust the depth of the lookaside list based on the allocation statistics.
        _NextBalance = now + _BalanceInterval;
        AdjustDepth();
    }

    _TotalAllocates++;

    if (!_LookasideList.empty())
    {
        auto r = _LookasideList.back();
        _LookasideList.pop_back();
        _SpinLock.unlock();
        return r;
    }

    _TotalAllocateMisses++;
    _SpinLock.unlock();
    return _AllocateCallback();
}

template <class T> inline
void KLookaside<T>::Free(/* [in] */ T* ToFree)
{
    _SpinLock.lock();

    auto const now = std::chrono::steady_clock::now();
    if (now >= _NextBalance)
    {
        // Readjust the depth of the lookaside list based on the allocation statistics.
        _NextBalance = now + _BalanceInterval;
        AdjustDepth();
    }


    if (_LookasideList.size() < std::min(_TargetDepth, _MaximumDepth))
    {
        _LookasideList.push_back(ToFree);
        _SpinLock.unlock();
        return;
    }

    _SpinLock.unlock();
    _FreeCallback(ToFree);
}

template <class T> inline
void KLookaside<T>::AdjustDepth()
{
    const std::uint64_t SmallDeltaAllocationsThreshold = 75;
    const std::uint64_t SmallDeltaAllocationsAdjustment = 10;
    const std::uint64_t MissedVsCachedAllocationThresholdPercentage = 5;	// 0.5%
    const std::uint64_t MinLargeMissedCachedThreshold = 5;
    const std::uint64_t MaxLargeMissedCachedThreshold = 30;


    std::uint32_t r;
    std::uint32_t d;

    if (_TotalAllocates < SmallDeltaAllocationsThreshold)
    {
        // There were not very many allocations.  Reduce the depth by SmallDeltaAllocationsAdjustment.
        if (_TargetDepth > SmallDeltaAllocationsAdjustment + _MinimumDepth) 
        {
            _TargetDepth -= SmallDeltaAllocationsAdjustment;
        } else {
            _TargetDepth = _MinimumDepth;
        }
    } else {
        // Figure out the proportion of misses compared to allocates.
        r = (std::uint32_t) ((_TotalAllocateMisses*1000) / _TotalAllocates);

        if (r < MissedVsCachedAllocationThresholdPercentage) 
        {
            // The proportion of misses is less then MissedVsCachedAllocationThresholdPercentage.  Reduce the target depth by 1.
            _TargetDepth--;
            if (_TargetDepth < _MinimumDepth) 
            {
                _TargetDepth = _MinimumDepth;
            }
        } else {
            // Increase the depth according to 1/2 the proportion times the distance from the max-depth, and choosing
            // a minimum increase of MinLargeMissedCachedThreshold, and a maximum increase of MaxLargeMissedCachedThreshold.
            d = r * (_MaximumDepth - _TargetDepth) / (1000 * 2) + MinLargeMissedCachedThreshold;
            if (d > MaxLargeMissedCachedThreshold) 
            {
                d = MaxLargeMissedCachedThreshold;
            }

            if (_TargetDepth + d < _MaximumDepth) 
            {
                _TargetDepth = _TargetDepth + d;
            } else {
                _TargetDepth = _MaximumDepth;
            }
        }
    }

    // Reset the counters for the next rebalancing.
    _TotalAllocates = 0;
    _TotalAllocateMisses = 0;
}
