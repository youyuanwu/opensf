/*++

Module Name:

    ksemaphore.cpp

Abstract:

    This file contains the user mode implementation of a KSemaphore object.

Author:

    Norbert P. Kusters (norbertk) 27-Oct-2010

Environment:

    User mode

Notes:

Revision History:

--*/

#include <ktl.h>

KSemaphore::KSemaphore(LONG InitialCount, LONG MaximumCount)
    : _count(InitialCount), _maximum(MaximumCount)
{
    if (InitialCount < 0 || MaximumCount <= 0 || InitialCount > MaximumCount)
    {
        SetConstructorStatus(STATUS_INVALID_PARAMETER);
    }
}

void KSemaphore::Subtract()
{
    std::unique_lock lock(_mutex);
    _available.wait(lock, [this] { return _count != 0; });
    --_count;
}

void KSemaphore::Add(ULONG Count)
{
    std::lock_guard lock(_mutex);
    KFatal(Count > 0 && Count <= _maximum - _count);
    _count += Count;
    if (Count == 1) { _available.notify_one(); }
    else { _available.notify_all(); }
}
