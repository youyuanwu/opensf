#pragma once

#include <FabricAbi.h>

inline LONG InterlockedIncrement(volatile LONG *target)
{
    return __sync_add_and_fetch(target, LONG{1});
}

inline LONGLONG InterlockedIncrement64(volatile LONGLONG *target)
{
    return __sync_add_and_fetch(target, LONGLONG{1});
}

inline LONG InterlockedDecrement(volatile LONG *target)
{
    return __sync_sub_and_fetch(target, LONG{1});
}

inline LONGLONG InterlockedDecrement64(volatile LONGLONG *target)
{
    return __sync_sub_and_fetch(target, LONGLONG{1});
}

inline LONG InterlockedExchange(volatile LONG *target, LONG value)
{
    return __sync_swap(target, value);
}

inline LONGLONG InterlockedExchange64(volatile LONGLONG *target, LONGLONG value)
{
    return __sync_swap(target, value);
}

inline LONG InterlockedCompareExchange(volatile LONG *target, LONG value, LONG expected)
{
    return __sync_val_compare_and_swap(target, expected, value);
}

inline LONGLONG InterlockedCompareExchange64(volatile LONGLONG *target, LONGLONG value, LONGLONG expected)
{
    return __sync_val_compare_and_swap(target, expected, value);
}

inline LONG InterlockedExchangeAdd(volatile LONG *target, LONG value)
{
    return __sync_fetch_and_add(target, value);
}

inline LONGLONG InterlockedExchangeAdd64(volatile LONGLONG *target, LONGLONG value)
{
    return __sync_fetch_and_add(target, value);
}

inline void *InterlockedExchangePointer(void *volatile *target, void *value)
{
    return __atomic_exchange_n(target, value, __ATOMIC_SEQ_CST);
}

inline void *InterlockedCompareExchangePointer(void *volatile *target, void *value, void *expected)
{
    __atomic_compare_exchange_n(target, &expected, value, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return expected;
}

inline void MemoryBarrier()
{
    __sync_synchronize();
}

#define _InterlockedCompareExchange InterlockedCompareExchange
#define _InterlockedIncrement InterlockedIncrement
#define _InterlockedDecrement InterlockedDecrement
