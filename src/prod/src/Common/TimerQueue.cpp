// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TimerQueue.h"
#include "Common/CommonConfig.h"
#include "Common/Global.h"
#include "Common/Stopwatch.h"
#include "Common/Threadpool.h"
#include "Common/TimerEventSource.h"
#include "Common/TracePointer.h"
#include "Common/TraceTaskCodes.h"
#include "TimerService.h"

import std;
import opensf.common.tracing;

using namespace Common;
namespace timers = opensf::timer_service;

namespace
{
    auto trace = make_global<TimerEventSource>();
    std::atomic<std::uint64_t> timerCount{0};
}

class TimerQueue::Timer
{
public:
    Timer(TimerQueue * queue, StringLiteral tag, Callback const & callback)
        : deadline(timers::create()), callback(callback), tag(tag.begin(), tag.end())
    {
        trace->CreatedQueued(TraceThis, tag, ++timerCount, TracePtr(queue));
    }

    ~Timer() { trace->DestructedQueued(TraceThis, --timerCount); }

    std::shared_ptr<timers::timer> const deadline;
    Callback const callback;
    std::string const tag;
};

TimerQueue::TimerQueue(bool asyncDispatch)
    : asyncDispatch_(asyncDispatch)
    , dispatchTimeThreshold_(asyncDispatch ? TimeSpan::MaxValue : CommonConfig::GetConfig().TimerQueueDispatchTimeThreshold)
{
}

TimerQueue & TimerQueue::GetDefault()
{
    static auto queue = make_global<TimerQueue>();
    return *queue;
}

TimerQueue::TimerSPtr TimerQueue::CreateTimer(StringLiteral tag, Callback const & callback)
{
    return std::make_shared<Timer>(this, tag, callback);
}

void TimerQueue::Enqueue(TimerSPtr const & timer, TimeSpan dueTime)
{
    if (asyncDispatch_)
    {
        timers::arm(*timer->deadline, timers::duration(dueTime.Ticks), [timer]
        {
            Threadpool::Post(timer->callback);
        });
        return;
    }

    // Lease callbacks must stay serialized without blocking the deadline service.
    auto dispatch = [timer, queueId = TraceThis, threshold = dispatchTimeThreshold_]
    {
        static auto lease = Threadpool::CreateCustomPool(1, 1);
        lease->Submit([timer, queueId, threshold]
        {
            auto start = Stopwatch::Now();
            timer->callback();
            auto elapsed = Stopwatch::Now() - start;
            if (elapsed >= threshold)
            {
                TraceInfo(TraceTaskCodes::Timer, "TimerQueue",
                    "{0:x}: {1} '{2}': slow callback, dispatchTimeThreshold_ = {3}, elapsed = {4}",
                    queueId, TextTracePtr(timer.get()), timer->tag, threshold, elapsed);
            }
        });
    };
    timers::arm(*timer->deadline, timers::duration(dueTime.Ticks), std::move(dispatch));
}

void TimerQueue::Enqueue(StringLiteral tag, Callback const & callback, TimeSpan dueTime)
{
    Enqueue(CreateTimer(tag, callback), dueTime);
}

bool TimerQueue::Dequeue(TimerSPtr const & timer)
{
    return timers::cancel(*timer->deadline);
}

bool TimerQueue::IsTimerArmed(TimerSPtr const & timer)
{
    return timers::pending(*timer->deadline);
}
