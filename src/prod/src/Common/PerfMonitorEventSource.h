// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/LogLevel.h"
#include "Common/StringLiteral.h"
#include "Common/TraceEventMacros.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
#define PERFMONITOR_STRUCTURED_TRACE(trace_name, trace_id, trace_level, ...) \
    STRUCTURED_TRACE(trace_name, PerfMonitor, trace_id, trace_level, __VA_ARGS__)

    class PerfMonitorEventSource
    {
    public:
        DECLARE_STRUCTURED_TRACE(Sample, std::int32_t, std::int32_t, std::int64_t, std::int64_t, std::int64_t);

        PerfMonitorEventSource()
            : PERFMONITOR_STRUCTURED_TRACE(Sample, 4, Info, "Thread: {0}, ActiveCallback: {1}, Memory: {2}, Memory Average: {3}/{4}", "threadCount", "activeCallback", "memory", "shortavg", "longavg"
            )
        {
        }
    };
}
