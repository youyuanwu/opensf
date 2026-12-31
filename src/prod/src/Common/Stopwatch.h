// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"

namespace Common
{
    class Stopwatch
    {
    public:
        Stopwatch()
        {
            Reset();
        }

        __declspec (property(get=get_IsRunning))            bool IsRunning;
        __declspec (property(get=get_Elapsed))              TimeSpan Elapsed;
        __declspec (property(get=get_ElapsedMilliseconds))  std::int64_t ElapsedMilliseconds;
        __declspec (property(get=get_ElapsedMicroseconds))  std::int64_t ElapsedMicroseconds;
        __declspec (property(get=get_ElapsedTicks))         std::int64_t ElapsedTicks;

        void Start();
        void Stop();
        void Reset();
        void Restart();
        bool get_IsRunning() const;
        TimeSpan get_Elapsed() const;
        std::int64_t get_ElapsedMilliseconds() const;
        std::int64_t get_ElapsedMicroseconds() const;
        std::int64_t get_ElapsedTicks() const;

        static StopwatchTime Now();
        static std::int64_t GetTimestamp();

        static std::int64_t const Frequency;
        static double const TickFrequency;
        static std::int64_t const Offset;

        static std::int64_t ConvertTicksToMicroseconds(std::int64_t ticks);

        static std::int64_t ConvertTicksToMilliseconds(std::int64_t ticks);

        static double ConvertTicksToMilliseconds(double ticks);

        // Convert value returned by QueryPerformanceCounter into ticks
        static double ConvertTimestampToTicks(std::int64_t timeStamp);

    private:
        static double InitializeTickFrequency();
        static std::int64_t InitializeOffset();

        static std::int64_t const TicksPerMicrosecond = 10;
        static std::int64_t const TicksPerMillisecond = 10000;
        static std::int64_t const TicksPerSecond = TicksPerMillisecond * 1000;

        std::int64_t timeElapsed_;
        std::int64_t startTimestamp_;
        bool isRunning_;
    };
};
