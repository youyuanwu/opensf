// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/DateTime.h"
#include "Common/LogLevel.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"
#include "Common/TraceEventWriter.h"
#include "Common/TraceTaskCodes.h"

namespace Common 
{
#define TIMER_STRUCTURED_TRACE(trace_name, trace_id, trace_level, ...) \
    STRUCTURED_TRACE(trace_name, Timer, trace_id, trace_level, __VA_ARGS__)

    class TimerEventSource
    {
    public:
        DECLARE_STRUCTURED_TRACE(Created, std::uint64_t, StringLiteral, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(CreatedQueued, std::uint64_t, StringLiteral, std::uint64_t, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(Destructed, std::uint64_t, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(DestructedQueued, std::uint64_t, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(Scheduled, std::uint64_t, bool, TimeSpan, TimeSpan);
        DECLARE_STRUCTURED_TRACE(Scheduled2, std::uint64_t, bool, DateTime, TimeSpan);
        DECLARE_STRUCTURED_TRACE(CancelCalled, std::uint64_t, bool);
        DECLARE_STRUCTURED_TRACE(CancelWaitSkipped, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(CancelWait, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(EnterCallback, std::uint64_t);
        DECLARE_STRUCTURED_TRACE(LeaveCallback, std::uint64_t);

        TimerEventSource()
            : TIMER_STRUCTURED_TRACE(
                Created,
                4,
                Noise,
                "{0:x} tag='{1}', count={2}",
                "timerPtr",
                "tag",
                "count")
            , TIMER_STRUCTURED_TRACE(
                Destructed,
                5,
                Noise,
                "{0:x} destructed, count={1}",
                "timerPtr",
                "count")
            , TIMER_STRUCTURED_TRACE(
                Scheduled,
                6,
                Noise,
                "{0:x} scheduled = {1}, dueTime = {2}, period = {3}",
                "timerPtr",
                "set",
                "dueTime",
                "period")
            , TIMER_STRUCTURED_TRACE(
                CancelCalled,
                7,
                Noise,
                "{0:x} cancel called, waitForCallbackOnCancel = {1}",
                "timerPtr",
                "waitForCallbackOnCancel")
            , TIMER_STRUCTURED_TRACE(
                CancelWaitSkipped,
                8,
                Noise,
                "{0:x} cancel is called from callback",
                "timerPtr")
            , TIMER_STRUCTURED_TRACE(
                EnterCallback,
                9,
                Noise,
                "{0:x} enter callback",
                "timerPtr")
            , TIMER_STRUCTURED_TRACE(
                LeaveCallback,
                10,
                Noise,
                "{0:x} leave callback",
                "timerPtr")
            , TIMER_STRUCTURED_TRACE(
                Scheduled2,
                11,
                Noise,
                "{0:x} scheduled = {1}, dueTime = {2}, period = {3}",
                "timerPtr",
                "set",
                "dueTime",
                "period")
            , TIMER_STRUCTURED_TRACE(
                CancelWait,
                12,
                Noise,
                "{0:x} wait for cancel completion",
                "timerPtr")
            , TIMER_STRUCTURED_TRACE(
                CreatedQueued,
                13,
                Noise,
                "{0:x} tag='{1}', count={2}, queue={3:x}",
                "timerPtr",
                "tag",
                "count",
                "queue")
            , TIMER_STRUCTURED_TRACE(
                DestructedQueued,
                14,
                Noise,
                "{0:x} destructed, count={1}",
                "timerPtr",
                "count")
        {
        }
    };
}
