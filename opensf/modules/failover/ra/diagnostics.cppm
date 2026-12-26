module;

#include "Reliability/Failover/ra/Diagnostics.PerformanceTypes.h"

export module opensf.failover.ra.diagnostics;

export namespace Reliability::ReconfigurationAgentComponent::Infrastructure
{
    using ::Reliability::ReconfigurationAgentComponent::Infrastructure::Clock;
    using ::Reliability::ReconfigurationAgentComponent::Infrastructure::IClock;
    using ::Reliability::ReconfigurationAgentComponent::Infrastructure::RAStopwatch;
}

export namespace Reliability::ReconfigurationAgentComponent::Diagnostics
{
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::CommitEntityPerformanceData;
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::ExecuteEntityJobItemListPerformanceData;
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::FilterEntityMapPerformanceData;
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::FMMessageRetryPerformanceData;
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::PerformanceCountersSPtr;
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::RAPerformanceCounters;
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::ReconfigurationPerformanceData;
    using ::Reliability::ReconfigurationAgentComponent::Diagnostics::ScheduleEntityPerformanceData;
}
