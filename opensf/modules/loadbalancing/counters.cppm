module;

#include <deque>
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"
#include "Common/macro.h"
#include "Reliability/LoadBalancing/Accumulator.h"
#include "Reliability/LoadBalancing/IntervalCounter.h"
#include "Reliability/LoadBalancing/TimedCounter.h"

export module opensf.loadbalancing.counters;

export namespace Common
{
    using ::Common::StopwatchTime;
    using ::Common::TimeSpan;
}

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::Accumulator;
    using ::Reliability::LoadBalancingComponent::IntervalCounter;
    using ::Reliability::LoadBalancingComponent::TimedCounter;
}
