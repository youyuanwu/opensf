/*++

Module Name:

    kevent.cpp

Abstract:

    This file contains the user mode implementation of a KEvent object.

Author:

    Norbert P. Kusters (norbertk) 27-Oct-2010

Environment:

    User mode

Notes:

Revision History:

--*/

#include <ktl.h>

KEvent::KEvent(BOOLEAN IsManualReset, BOOLEAN InitialState)
    : _manual(IsManualReset), _signaled(InitialState)
{
}

KEvent::~KEvent()
{
    std::unique_lock lock(_mutex);
    if (_waiters)
    {
        _closed = true;
        _cond.notify_all();
        _cond.wait(lock, [this] { return _waiters == 0; });
    }
}

void KEvent::SetEvent()
{
    std::lock_guard lock(_mutex);
    _signaled = true;
    if (_manual) { _cond.notify_all(); }
    else { _cond.notify_one(); }
}

void KEvent::ResetEvent()
{
    std::lock_guard lock(_mutex);
    _signaled = false;
}

BOOLEAN KEvent::WaitUntilSet(ULONG TimeoutInMilliseconds)
{
    std::unique_lock lock(_mutex);
    auto ready = [this] { return _signaled || _closed; };
    ++_waiters;
    bool signaled = true;
    if (TimeoutInMilliseconds == Infinite)
    {
        _cond.wait(lock, ready);
    }
    else
    {
        signaled = _cond.wait_for(lock, std::chrono::milliseconds(TimeoutInMilliseconds), ready);
    }
    if (signaled && !_manual) { _signaled = false; }
    if (--_waiters == 0 && _closed) { _cond.notify_one(); }
    return signaled;
}
