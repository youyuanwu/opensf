// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include "Common/Atomics.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"

#define TimerTagDefault __func__

namespace opensf::timer_service { struct timer; }

namespace Common
{
    class Timer;
    using TimerSPtr = std::shared_ptr<Timer>;
    using TimerWPtr = std::weak_ptr<Timer>;

    class Timer : public std::enable_shared_from_this<Timer>
    {
    public:
        using TimerCallback = std::function<void(TimerSPtr const &)>;
        enum class Dispatch { Default, Monitor };

        static TimerSPtr Create(StringLiteral tag, TimerCallback const & callback,
            bool allowConcurrency = true, Dispatch dispatch = Dispatch::Default);
        Timer(StringLiteral tag, TimerCallback const & callback, bool allowConcurrency, Dispatch dispatch);
        virtual ~Timer();

        void SetCallback(TimerCallback const & callback);
        void SetCancelWait();
        void LimitToOneShot();
        void Change(TimeSpan dueTime, TimeSpan period = TimeSpan::MaxValue);
        void ChangeWithLowerBoundDelay(TimeSpan dueTime, TimeSpan lowerBound = TimeSpan::FromMilliseconds(100));

        // Permanently disarm and release captured state. SetCancelWait also drains
        // running callbacks, except when cancellation comes from that callback.
        void Cancel();
        bool Test_IsSet() const;
        static atomic_uint64 ObjCount;

    private:
        void ArmLocked(TimeSpan delay, TimeSpan period);
        void Fire(std::uint64_t generation);
        void FinishCallback();

        std::shared_ptr<opensf::timer_service::timer> timer_;
        mutable std::mutex lock_;
        std::condition_variable drained_;
        TimerCallback callback_;
        const bool allowConcurrency_;
        const Dispatch dispatch_;
        bool waitOnCancel_ = false;
        bool oneShot_ = false;
        bool cancelled_ = false;
        bool armed_ = false;
        bool recurring_ = false;
        std::uint64_t generation_ = 0;
        unsigned running_ = 0;
        std::thread::id callbackThread_;
    };
}
