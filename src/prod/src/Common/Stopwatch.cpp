// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Stopwatch.h"
#include <cstdint>

#include <chrono>
#include "Common/DateTime.h"
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"

import opensf.os.system;

namespace Common
{
    namespace
    {
        using Ticks = std::chrono::duration<std::int64_t, std::ratio<1, TimeSpan::TicksPerSecond>>;

#ifdef PLATFORM_UNIX
        // Lease timestamps share the PAL's CLOCK_MONOTONIC_RAW nanosecond epoch.
        std::int64_t TimestampToTicks(std::int64_t timestamp)
        {
            return std::chrono::duration_cast<Ticks>(std::chrono::nanoseconds(timestamp)).count();
        }
#endif
    }

    std::int64_t const Stopwatch::Frequency = opensf::os::timestamp_frequency();
    double const Stopwatch::TickFrequency = Stopwatch::InitializeTickFrequency();
    std::int64_t const Stopwatch::Offset = Stopwatch::InitializeOffset();

    StopwatchTime Stopwatch::Now()
    {
#ifdef PLATFORM_UNIX
        return StopwatchTime(TimestampToTicks(GetTimestamp()));
#else
        return StopwatchTime(static_cast<std::int64_t>(GetTimestamp() * TickFrequency) + Offset);
#endif
    }

    std::int64_t Stopwatch::GetTimestamp()
    {
        return opensf::os::timestamp();
    }

    double Stopwatch::InitializeTickFrequency()
    {
        return static_cast<double>(Stopwatch::TicksPerSecond)/static_cast<double>(Stopwatch::Frequency);
    }

    std::int64_t Stopwatch::InitializeOffset()
    {
        return (DateTime::Now().Ticks - static_cast<std::int64_t>(GetTimestamp() * InitializeTickFrequency()));
    }

    void Stopwatch::Start()
    {
        if (!isRunning_)
        {
            startTimestamp_ = GetTimestamp();
            isRunning_ = true;
        }
    }

    void Stopwatch::Stop()
    {
        if (isRunning_)
        {
            std::int64_t endTimestamp = GetTimestamp();
            std::int64_t timeElapsedThisPeriod = endTimestamp - startTimestamp_;
            timeElapsed_ += timeElapsedThisPeriod;
            isRunning_ =false;
        }
    }

    void Stopwatch::Reset()
    {
        timeElapsed_ = 0;
        isRunning_ = false;
        startTimestamp_ = 0;
    }

    void Stopwatch::Restart()
    {
        timeElapsed_ = 0;
        startTimestamp_ = GetTimestamp();
        isRunning_ = true;
    }

    bool Stopwatch::get_IsRunning() const 
    { 
        return isRunning_;
    }

    TimeSpan Stopwatch::get_Elapsed() const 
    { 
        return TimeSpan::FromTicks(get_ElapsedTicks());
    }

    std::int64_t Stopwatch::get_ElapsedMicroseconds() const
    { 
        return Stopwatch::ConvertTicksToMicroseconds(get_ElapsedTicks());
    }

    std::int64_t Stopwatch::get_ElapsedMilliseconds() const
    { 
        return Stopwatch::ConvertTicksToMilliseconds(get_ElapsedTicks());
    }

    std::int64_t Stopwatch::get_ElapsedTicks() const
    { 
        std::int64_t elapsed = timeElapsed_;

        if (isRunning_) 
        {
            std::int64_t currentTimeStamp = GetTimestamp();
            std::int64_t elapsedUntilNow = currentTimeStamp - startTimestamp_;
            elapsed += elapsedUntilNow;
        }

#ifdef PLATFORM_UNIX
        return TimestampToTicks(elapsed);
#else
        return static_cast<std::int64_t>(Stopwatch::ConvertTimestampToTicks(elapsed));
#endif
    }

    std::int64_t Stopwatch::ConvertTicksToMicroseconds(std::int64_t ticks)
    {
        return std::chrono::duration_cast<std::chrono::microseconds>(Ticks(ticks)).count();
    }

    std::int64_t Stopwatch::ConvertTicksToMilliseconds(std::int64_t ticks)
    {
        return std::chrono::duration_cast<std::chrono::milliseconds>(Ticks(ticks)).count();
    }

    double Stopwatch::ConvertTicksToMilliseconds(double ticks)
    {
        return ticks / TicksPerMillisecond;
    }

    double Stopwatch::ConvertTimestampToTicks(std::int64_t timeStamp)
    {
        return timeStamp * TickFrequency;
    }
} // end namespace Common
