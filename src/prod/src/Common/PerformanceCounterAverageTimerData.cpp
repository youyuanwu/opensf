// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterAverageTimerData.h"
#include <cstdint>
#include "Common/PerformanceCounterData.h"
#include "Common/Stopwatch.h"
#include "Common/TimeSpan.h"

import std;

using namespace Common;

PerformanceCounterAverageTimerData::PerformanceCounterAverageTimerData(PerformanceCounterData & counter)
    : counter_(counter)
    , operationCount_(0)
    , averageTicks_(0)
{
}

PerformanceCounterAverageTimerData::~PerformanceCounterAverageTimerData()
{
}

void PerformanceCounterAverageTimerData::Update(std::int64_t operationStartTime)
{
    std::int64_t operationEndTime = Stopwatch::GetTimestamp();
    
    ++operationCount_;

    auto elapsedTicks = operationEndTime - operationStartTime;
    auto delta = (elapsedTicks - averageTicks_) / operationCount_;
    averageTicks_  += delta;

    counter_.Value = TimeSpan::FromTicks(averageTicks_).TotalMilliseconds();
}

void PerformanceCounterAverageTimerData::UpdateWithNormalizedTime(std::int64_t elapsedTicks)
{
    ++operationCount_;
    auto delta = (elapsedTicks - averageTicks_) / operationCount_;
    averageTicks_ += delta;

    counter_.Value = TimeSpan::FromTicks(averageTicks_).TotalMilliseconds();
}
