// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/Timer.h"

namespace Common { class ProcessInfo; }

namespace Transport
{
    class Throttle : Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
        DENY_COPY(Throttle)

    public:
        static Throttle * GetThrottle();
#ifdef PLATFORM_UNIX
        static constexpr auto MonitorDispatch = Common::Timer::Dispatch::Default;
#else
        static constexpr auto MonitorDispatch = Common::Timer::Dispatch::Monitor;
#endif
        bool ShouldThrottle(Message const & message, bool mayThrottleReply);

        static void Enable();
        static bool IsEnabled();
        
        // Helper function to reload config values for fabric test
        static void Test_Reload();

    private:
        class SampleHistory
        {
        public:
            SampleHistory();
            void Initialize(size_t samplesPerCycle);
            std::int64_t AddSample(std::int64_t sample);

        private:
            std::vector<std::int64_t> data_;
            size_t samplePerEntry_;
            size_t boundaryIndex_;
            size_t index1_;
            size_t index2_;
            std::int64_t total1_;
            std::int64_t total2_;
        };

        friend Common::Global<Throttle> Common::make_global<Throttle>();
        Throttle();
        void EnableInternal();
        void TimerCallback();
        void QueryPerfData();
        void GetMemorySize();
        void IncreaseMemoryThrottle(std::int64_t baseValue, std::int64_t upperLimit);

        bool IsThreadThresholdExceeded(Common::Win32Long count);
        bool IsMemoryThresholdExceeded();

        void ReloadThreadThrottle();
        void ReloadMemoryThrottle();
        void ReloadMemoryThrottleUpperLimit();
        void ReloadMonitorInterval();
        void ReloadMonitorTraceRatio();

#ifdef PLATFORM_UNIX
        Common::ProcessInfo& processInfo_;
#endif

        Common::Win32Long threadThrottle_;
        Common::StopwatchTime threadThrottleStartedTime_;
        Common::StopwatchTime memoryThrottleStartedTime_;
        Common::TimeSpan throttleTestAssertThreshold_;
        Common::TimeSpan memoryThrottleInterval_;
        bool throttleEnabled_;
        int threadCount_;
        std::int64_t memorySize_;
        std::int64_t memoryThrottle_;
        std::int64_t memoryThrottleUpperLimit_;
        double memoryThrottleIncrementRatio_;
        unsigned int perMonitorTraceRatio_;
        unsigned int perfQueryCount_;
        std::shared_ptr<Common::Timer> monitorTimer_;
        std::shared_ptr<PerfCounters> perfCounters_;
        MUTABLE_RWLOCK(Transport.Throttle, lock_);
        SampleHistory shortMemoryHistory_;
        SampleHistory longMemoryHistory_;
    };
}
