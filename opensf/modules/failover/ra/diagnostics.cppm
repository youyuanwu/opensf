module;

#include "Common/DateTime.h"
#include "Common/JobQueuePerfCounters.h"
#include "Common/Stopwatch.h"
#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Reliability/Failover/ra/Infrastructure.IClock.h"
#include "Reliability/Failover/ra/Infrastructure.Clock.h"
#include "Reliability/Failover/ra/Infrastructure.RAStopwatch.h"
#include "Reliability/Failover/ra/Diagnostics.PerformanceCounters.h"
#include "Reliability/Failover/ra/Diagnostics.ReconfigurationPerformanceData.h"
#include "Reliability/Failover/ra/Diagnostics.FMMessageRetryPerformanceData.h"
#include "Reliability/Failover/ra/Diagnostics.ScheduleEntityPerformanceData.h"
#include "Reliability/Failover/ra/Diagnostics.ExecuteEntityJobItemListPerformanceData.h"
#include "Reliability/Failover/ra/Diagnostics.CommitEntityPerformanceData.h"
#include "Reliability/Failover/ra/Diagnostics.FilterEntityMapPerformanceData.h"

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
