// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/macro.h"
#include "Common/PerformanceCounter.h"
#include "Common/PerformanceCounterData.h"

namespace Common
{
    class PerformanceCounterAverageTimerData
    {
    private:
        DENY_COPY(PerformanceCounterAverageTimerData)

    public:
        explicit PerformanceCounterAverageTimerData(PerformanceCounterData & counter);
        ~PerformanceCounterAverageTimerData();

        void Update(std::int64_t operationStartTime);

        void UpdateWithNormalizedTime(std::int64_t elapsedTicks);

        __declspec(property(get=get_Value, put=set_Value)) PerformanceCounterValue Value;
        inline PerformanceCounterValue get_Value(void) const { return counter_.Value; }
        inline void set_Value(PerformanceCounterValue value) { counter_.Value = value; }

    private:
        PerformanceCounterData & counter_;
        std::int64_t operationCount_;
        std::int64_t averageTicks_;
    };
}

