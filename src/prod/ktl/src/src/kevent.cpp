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

module opensf.ktl.core;
import std;

KEvent::KEvent(/* [in] */ bool IsManualReset, /* [in] */ bool InitialState)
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

bool KEvent::WaitUntilSet(std::uint32_t TimeoutInMilliseconds)
{
    using namespace std::chrono;
    return WaitUntil(TimeoutInMilliseconds == Infinite
        ? steady_clock::time_point::max()
        : steady_clock::now() + milliseconds(TimeoutInMilliseconds));
}

bool KEvent::WaitUntil(std::chrono::steady_clock::time_point deadline)
{
    std::unique_lock lock(_mutex);
    auto ready = [this] { return _signaled || _closed; };
    ++_waiters;
    bool signaled = true;
    if (deadline == std::chrono::steady_clock::time_point::max())
    {
        _cond.wait(lock, ready);
    }
    else
    {
        signaled = _cond.wait_until(lock, deadline, ready);
    }
    if (signaled && !_manual) { _signaled = false; }
    if (--_waiters == 0 && _closed) { _cond.notify_one(); }
    return signaled;
}
