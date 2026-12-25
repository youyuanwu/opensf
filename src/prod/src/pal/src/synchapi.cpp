// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <atomic>
#include "synchapi.h"
#include <pthread.h>

WINBASEAPI
BOOL
WINAPI
InitOnceExecuteOnce(
    _Inout_ PINIT_ONCE InitOnce,
    _In_ __callback PINIT_ONCE_FN InitFn,
    _Inout_opt_ PVOID Parameter,
    _Outptr_opt_result_maybenull_ LPVOID * Context
    )
{
    // RTL_RUN_ONCE_INIT initializes Ptr. Keep the PAL's pointer-sized storage
    // and state values without mixing plain reads and 32-bit interlocked writes.
    static_assert(alignof(INIT_ONCE) >= std::atomic_ref<PVOID>::required_alignment);
    std::atomic_ref state(InitOnce->Ptr);
    auto const initializing = reinterpret_cast<PVOID>(1);
    auto const complete = reinterpret_cast<PVOID>(2);

    for (;;)
    {
        auto current = state.load(std::memory_order_acquire);
        if (current == complete)
        {
            return TRUE;
        }
        if (current == initializing)
        {
            state.wait(initializing, std::memory_order_relaxed);
            continue;
        }
        if (state.compare_exchange_strong(current, initializing, std::memory_order_acquire))
        {
            break;
        }
    }

    BOOL success;
    try
    {
        success = InitFn(InitOnce, Parameter, Context);
    }
    catch (...)
    {
        state.store(nullptr, std::memory_order_release);
        state.notify_all();
        throw;
    }

    state.store(success ? complete : nullptr, std::memory_order_release);
    state.notify_all();
    return success;
}

WINBASEAPI
VOID
WINAPI
InitializeSRWLock(
    _Out_ PSRWLOCK SRWLock
    )
{
    pthread_rwlock_t *lock = (pthread_rwlock_t*)SRWLock;
    *lock = PTHREAD_RWLOCK_INITIALIZER;
    int result = pthread_rwlock_init(lock, NULL);
}


WINBASEAPI
_Releases_exclusive_lock_(*SRWLock)
VOID
WINAPI
ReleaseSRWLockExclusive(
    _Inout_ PSRWLOCK SRWLock
    )
{
    pthread_rwlock_t *lock = (pthread_rwlock_t*)SRWLock;
    int result = pthread_rwlock_unlock(lock);
}


WINBASEAPI
_Releases_shared_lock_(*SRWLock)
VOID
WINAPI
ReleaseSRWLockShared(
    _Inout_ PSRWLOCK SRWLock
    )
{
    pthread_rwlock_t *lock = (pthread_rwlock_t*)SRWLock;
    int result = pthread_rwlock_unlock(lock);
}


WINBASEAPI
_Acquires_exclusive_lock_(*SRWLock)
VOID
WINAPI
AcquireSRWLockExclusive(
    _Inout_ PSRWLOCK SRWLock
    )
{
    pthread_rwlock_t *lock = (pthread_rwlock_t*)SRWLock;
    int result = pthread_rwlock_wrlock(lock);
}


WINBASEAPI
_Acquires_shared_lock_(*SRWLock)
VOID
WINAPI
AcquireSRWLockShared(
    _Inout_ PSRWLOCK SRWLock
    )
{
    pthread_rwlock_t *lock = (pthread_rwlock_t*)SRWLock;
    int result = pthread_rwlock_rdlock(lock);
}

