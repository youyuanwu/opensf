module;

#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "Reliability/Failover/fm/NodeCache.PeriodicTaskCounts.h"
#include "Reliability/Failover/fm/NodeCounts.h"
#include "Reliability/Failover/fm/QueueCounts.h"
#include "Reliability/Failover/fm/ServiceCache.ContextCounts.h"
#include "Reliability/Failover/fm/ServiceCache.PeriodicTaskCounts.h"
#include "Reliability/Failover/fm/ServiceCounts.h"

export module opensf.failover.fm.diagnostics;

export namespace Reliability::FailoverManagerComponent
{
    using ::Reliability::FailoverManagerComponent::NodeCounts;
    using ::Reliability::FailoverManagerComponent::NodePeriodicTaskCounts;
    using ::Reliability::FailoverManagerComponent::QueueCounts;
    using ::Reliability::FailoverManagerComponent::ServiceContextCounts;
    using ::Reliability::FailoverManagerComponent::ServiceCounts;
    using ::Reliability::FailoverManagerComponent::ServicePeriodicTaskCounts;
}
