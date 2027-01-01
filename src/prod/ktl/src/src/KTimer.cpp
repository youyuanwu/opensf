/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    KTimer.cpp

    Description:
      Kernel Template Library (KTL): Timer Implementation

    History:
      richhas          21-Oct-2010         Initial version.

--*/

#include "TimerService.h"
#include "ktl.h"

import std;

//** KTimer Implementation
//
// KAsyncContextBase retains the timer until Complete(). Expiry and cancellation
// compete for the same callback, so only the winner can complete this operation.
//
ktl::StatusCode
KTimer::Create(KTimer::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag)
{
    KTimer* result = _new(Tag, Allocator) KTimer();
    Result = result;
    if (result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = result->Status();
    if (!ktl::status::succeeded(status))
    {
        result = nullptr;
        Result.Reset();     // Should do a release and cause destruction of failed instance
    }
    return status;
}

KTimer::KTimer()
    : _ExpiryWork(this, [](KTimer* timer) { timer->UnsafeOnTimerFiring(); })
{
    try
    {
        _Timer = opensf::timer_service::create();
    }
    catch (std::exception const &)
    {
        SetConstructorStatus(ktl::status::insufficient_resources);
    }
}

KTimer::~KTimer() = default;

void
KTimer::StartTimer(
    std::uint32_t MSecsToWait,
    KAsyncContextBase* const Parent,
    KAsyncContextBase::CompletionCallback Callback)
{
    _MSecsToWait = MSecsToWait;
    Start(Parent, Callback);
}

bool
KTimer::ResetTimer(std::uint32_t MSecsToWait)
{
    if (TryAcquireActivities())
    {
        KFinally([&]() { ReleaseActivities(); });

        // Start() makes the operation pending before dispatching OnStart().
        {
            std::lock_guard guard(_StartLock);
            if (!_Scheduled)
            {
                _MSecsToWait = MSecsToWait;
                return true;
            }
        }

        if (MSecsToWait != 0)
        {
            return opensf::timer_service::reset(*_Timer, std::chrono::milliseconds(MSecsToWait));
        }
        if (CancelTimer())
        {
            UnsafeOnTimerFiring();
            return true;
        }
    }

    return false;
}

void
KTimer::OnStart()
{
    ScheduleTimer();
}

void
KTimer::OnCancel()
{
    // Cancel the timer
    CancelTimerAndComplete(ktl::status::cancelled);
}

void
KTimer::OnReuse()
{
    _Scheduled = false;
}

void
KTimer::OnCompleted()
{
    CancelTimer();
}

void
KTimer::CancelTimerAndComplete(ktl::StatusCode Status)
{
    if (CancelTimer())
    {
        Complete(Status);
    }
}

bool
KTimer::CancelTimer()
{
    return opensf::timer_service::cancel(*_Timer);
}

void
KTimer::ScheduleTimer()
{
    {
        std::lock_guard guard(_StartLock);
        _Scheduled = true;
        if (_MSecsToWait != 0)
        {
            opensf::timer_service::arm(*_Timer, std::chrono::milliseconds(_MSecsToWait), [this]
            {
                // Expiry has claimed completion. The async context stays alive
                // until the worker runs the virtual hook and calls Complete().
                GetThisKtlSystem().DefaultSystemThreadPool().QueueWorkItem(_ExpiryWork);
            });
            return;
        }
    }
    UnsafeOnTimerFiring();
}

void
KTimer::UnsafeOnTimerFiring()
{
    Complete(ktl::status::success);
}
