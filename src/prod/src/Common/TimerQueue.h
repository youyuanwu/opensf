// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <functional>
#include <memory>
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"

namespace Common
{
    class TimerQueue
    {
    public:
        using Callback = std::function<void()>;
        class Timer;
        using TimerSPtr = std::shared_ptr<Timer>;

        static TimerQueue & GetDefault();
        explicit TimerQueue(bool asyncDispatch = true);
        TimerSPtr CreateTimer(StringLiteral tag, Callback const & callback);
        void Enqueue(TimerSPtr const & timer, TimeSpan dueTime);
        void Enqueue(StringLiteral tag, Callback const & callback, TimeSpan dueTime);
        bool Dequeue(TimerSPtr const & timer);
        bool IsTimerArmed(TimerSPtr const & timer);

    private:
        const bool asyncDispatch_;
        const TimeSpan dispatchTimeThreshold_;
    };
}
