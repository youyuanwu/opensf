/*++

Module Name:

    kspinlock.cpp

Abstract:

    This file contains the user mode implementation of a KSpinLock object.

Author:

    Norbert P. Kusters (norbertk) 27-Oct-2010

Environment:

    User mode

Notes:

Revision History:

--*/

#include <ktl.h>

namespace
{
    thread_local char ownerToken;
}

void KSPINLOCK_SAL_ACQUIRE KSpinLock::Acquire()
{
    _Lock.lock();
    _Owner.store(&ownerToken, std::memory_order_relaxed);
}

BOOLEAN KSPINLOCK_SAL_ACQUIRE KSpinLock::TryAcquire()
{
    if (IsOwned() || !_Lock.try_lock()) { return FALSE; }
    _Owner.store(&ownerToken, std::memory_order_relaxed);
    return TRUE;
}

void KSPINLOCK_SAL_RELEASE KSpinLock::Release()
{
    _Owner.store(nullptr, std::memory_order_relaxed);
    _Lock.unlock();
}

BOOLEAN KSpinLock::IsOwned()
{
    return _Owner.load(std::memory_order_relaxed) == &ownerToken;
}

KSTACKSPINLOCK_CTOR_SAL
KInStackSpinLock::KInStackSpinLock(
    __in KSpinLock& Lock
    )
{
    _Lock = &Lock;
    _Lock->Acquire();
    _HasLock = TRUE;
}

KSTACKSPINLOCK_DTOR_SAL
KInStackSpinLock::~KInStackSpinLock(
    )
{
    if (_HasLock != FALSE) {
        _HasLock = FALSE;        
        _Lock->Release();
    }
}

_Post_satisfies_(return == this->_HasLock)
BOOLEAN
KInStackSpinLock::HasLock(
    ) const
{
    return _HasLock;
}

VOID
KSTACKSPINLOCK_SAL_ACQUIRE
KInStackSpinLock::AcquireLock(
    )
{
    KFatal(!_HasLock);

    _Lock->Acquire();
    _HasLock = TRUE;
}

VOID
KSTACKSPINLOCK_SAL_RELEASE
KInStackSpinLock::ReleaseLock(
    )
{
    KFatal(_HasLock);

    _HasLock = FALSE;
    _Lock->Release();
}


void KReaderWriterSpinLock::AcquireExclusive() noexcept
{
    _Lock.lock();
}

void KReaderWriterSpinLock::ReleaseExclusive() noexcept
{
    _Lock.unlock();
}

void KReaderWriterSpinLock::AcquireShared() noexcept
{
    _Lock.lock_shared();
}

void KReaderWriterSpinLock::ReleaseShared() noexcept
{
    _Lock.unlock_shared();
}

BOOLEAN KReaderWriterSpinLock::TryAcquireExclusive() noexcept
{
    return _Lock.try_lock();
}

BOOLEAN KReaderWriterSpinLock::TryAcquireShared() noexcept
{
    return _Lock.try_lock_shared();
}

