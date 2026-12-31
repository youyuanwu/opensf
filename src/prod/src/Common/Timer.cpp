// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Timer.h"
#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "Common/OneShotTimer.h"
#include "Common/Threadpool.h"
#include "Common/TimerEventSource.h"
#include "Common/TracePointer.h"
#include "Common/macro.h"
#include "TimerService.h"

import std;
import opensf.common.tracing;

using namespace Common;
namespace timers = opensf::timer_service;

namespace
{
    auto trace = make_global<TimerEventSource>();

    Threadpool const & Scheduler(Timer::Dispatch dispatch)
    {
        if (dispatch == Timer::Dispatch::Monitor)
        {
            static auto monitor = Threadpool::CreateCustomPool(1, 10);
            return *monitor;
        }
        static Threadpool const shared;
        return shared;
    }
}

atomic_uint64 Timer::ObjCount(0);

Timer::Timer(StringLiteral tag, TimerCallback const & callback, bool allowConcurrency, Dispatch dispatch)
    : timer_(timers::create())
    , callback_(callback)
    , allowConcurrency_(allowConcurrency)
    , dispatch_(dispatch)
{
    Invariant(tag.size());
    trace->Created(TraceThis, tag, ++ObjCount);
}

Timer::~Timer()
{
    trace->Destructed(TraceThis, --ObjCount);
}

TimerSPtr Timer::Create(StringLiteral tag, TimerCallback const & callback, bool allowConcurrency, Dispatch dispatch)
{
    return std::make_shared<Timer>(tag, callback, allowConcurrency, dispatch);
}

void Common::StartOneShotTimer(TimeSpan delay, std::function<void()> const & callback)
{
    auto timer = Timer::Create("threadpool", [callback](TimerSPtr const & self)
    {
        self->Cancel();
        callback();
    }, false);
    timer->LimitToOneShot();
    timer->Change(delay);
}

void Timer::SetCallback(TimerCallback const & callback)
{
    std::lock_guard guard(lock_);
    Invariant(!callback_ && callback && !cancelled_);
    callback_ = callback;
}

void Timer::SetCancelWait()
{
    std::lock_guard guard(lock_);
    Invariant(!generation_ && !allowConcurrency_);
    waitOnCancel_ = true;
}

void Timer::LimitToOneShot()
{
    std::lock_guard guard(lock_);
    Invariant(!generation_ && !oneShot_);
    oneShot_ = true;
}

void Timer::ChangeWithLowerBoundDelay(TimeSpan dueTime, TimeSpan lowerBound)
{
    Change(std::max(dueTime, lowerBound));
}

void Timer::Change(TimeSpan dueTime, TimeSpan period)
{
    {
        std::lock_guard guard(lock_);
        if (cancelled_) { return; }
        Invariant(!oneShot_ || (!generation_ && (period <= TimeSpan::Zero || period == TimeSpan::MaxValue)));
        ++generation_;
        recurring_ = period > TimeSpan::Zero && period != TimeSpan::MaxValue;
        armed_ = dueTime != TimeSpan::MaxValue;
        if (armed_) { ArmLocked(dueTime, period); }
        else { timers::cancel(*timer_); }
    }
    trace->Scheduled(TraceThis, true, dueTime, period);
}

void Timer::ArmLocked(TimeSpan delay, TimeSpan period)
{
    timers::arm(*timer_, timers::duration(delay.Ticks), [self = shared_from_this(), generation = generation_]
    {
        // Drop an overlapping tick even if no worker is free to check it yet.
        if (!self->allowConcurrency_)
        {
            std::lock_guard guard(self->lock_);
            if (self->cancelled_ || generation != self->generation_) { return; }
            if (self->recurring_ && self->running_) { return; }
        }
        Scheduler(self->dispatch_).Submit([self, generation] { self->Fire(generation); });
    }, recurring_ ? timers::duration(period.Ticks) : timers::duration::zero());
}

void Timer::Fire(std::uint64_t generation)
{
    TimerCallback callback;
    {
        std::lock_guard guard(lock_);
        // The deadline may already have been posted when Change or Cancel wins.
        if (cancelled_ || generation != generation_) { return; }
        armed_ = recurring_;
        if (!allowConcurrency_ && running_) { return; }
        callback = callback_;
        ++running_;
        if (waitOnCancel_) { callbackThread_ = std::this_thread::get_id(); }
    }

    struct Completion
    {
        Timer & timer;
        ~Completion() { timer.FinishCallback(); }
    } completion{*this};

    trace->EnterCallback(TraceThis);
    if (callback) { callback(shared_from_this()); }
    trace->LeaveCallback(TraceThis);
}

void Timer::FinishCallback()
{
    std::lock_guard guard(lock_);
    if (--running_ == 0)
    {
        callbackThread_ = {};
        if (waitOnCancel_) { drained_.notify_all(); }
    }
}

void Timer::Cancel()
{
    // Releasing the callback can destroy objects that in turn cancel this timer.
    TimerCallback released;
    std::unique_lock guard(lock_);
    trace->CancelCalled(TraceThis, waitOnCancel_);
    if (!cancelled_)
    {
        cancelled_ = true;
        armed_ = false;
        released.swap(callback_);
        timers::cancel(*timer_);
    }
    if (waitOnCancel_ && running_)
    {
        if (callbackThread_ == std::this_thread::get_id())
        {
            trace->CancelWaitSkipped(TraceThis);
            return;
        }
        trace->CancelWait(TraceThis);
        drained_.wait(guard, [this] { return running_ == 0; });
    }
}

bool Timer::Test_IsSet() const
{
    std::lock_guard guard(lock_);
    return !cancelled_ && (armed_ || running_);
}
