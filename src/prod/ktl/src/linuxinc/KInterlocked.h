#pragma once

#include <FabricAbi.h>
#include <atomic>

namespace ktl::detail
{
    // libc++ cannot exchange or compare-exchange through atomic_ref<volatile T>.
    // Keep the volatile ABI here rather than casting away the caller's qualifier.
    template<class T>
    inline T compare_exchange(volatile T* target, T value, T expected)
    {
        __atomic_compare_exchange_n(target, &expected, value, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        return expected;
    }

    template<class T>
    inline T exchange(volatile T* target, T value)
    {
        return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
    }
}

inline LONG InterlockedIncrement(volatile LONG *target)
{
    return ++std::atomic_ref(*target);
}

inline LONGLONG InterlockedIncrement64(volatile LONGLONG *target)
{
    return ++std::atomic_ref(*target);
}

inline LONG InterlockedDecrement(volatile LONG *target)
{
    return --std::atomic_ref(*target);
}

inline LONGLONG InterlockedDecrement64(volatile LONGLONG *target)
{
    return --std::atomic_ref(*target);
}

inline LONG InterlockedExchange(volatile LONG *target, LONG value)
{
    return ktl::detail::exchange(target, value);
}

inline LONGLONG InterlockedExchange64(volatile LONGLONG *target, LONGLONG value)
{
    return ktl::detail::exchange(target, value);
}

inline LONG InterlockedCompareExchange(volatile LONG *target, LONG value, LONG expected)
{
    return ktl::detail::compare_exchange(target, value, expected);
}

inline LONGLONG InterlockedCompareExchange64(volatile LONGLONG *target, LONGLONG value, LONGLONG expected)
{
    return ktl::detail::compare_exchange(target, value, expected);
}

inline LONG InterlockedExchangeAdd(volatile LONG *target, LONG value)
{
    return std::atomic_ref(*target).fetch_add(value);
}

inline LONGLONG InterlockedExchangeAdd64(volatile LONGLONG *target, LONGLONG value)
{
    return std::atomic_ref(*target).fetch_add(value);
}

inline void *InterlockedExchangePointer(void *volatile *target, void *value)
{
    return ktl::detail::exchange(target, value);
}

inline void *InterlockedCompareExchangePointer(void *volatile *target, void *value, void *expected)
{
    return ktl::detail::compare_exchange(target, value, expected);
}

inline void MemoryBarrier()
{
    std::atomic_thread_fence(std::memory_order_seq_cst);
}

#define _InterlockedCompareExchange InterlockedCompareExchange
#define _InterlockedIncrement InterlockedIncrement
#define _InterlockedDecrement InterlockedDecrement
