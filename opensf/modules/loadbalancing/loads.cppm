module;

#include "Common/AssertWF.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Common/Guid.h"
#include "Common/VariableArgument.h"
#include "Common/StopwatchTime.h"
#include "Reliability/Failover/common/ReplicaFlags.h"
#include "Reliability/Failover/common/ReplicaStates.h"
#include "Reliability/LoadBalancing/LoadMetric.h"
#include "Reliability/LoadBalancing/LoadOrMoveCostDescription.h"

export module opensf.loadbalancing.loads;
import std;

// Instantiate the secondary load map destructor before delayed-parsing consumers use it.
template std::map<Federation::NodeId, std::vector<Reliability::LoadBalancingComponent::LoadMetricStats>>::~map();

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::LoadMetric;
    using ::Reliability::LoadBalancingComponent::LoadMetricStats;
    using ::Reliability::LoadBalancingComponent::LoadOrMoveCostDescription;
    using ::Reliability::LoadBalancingComponent::ReplicaDescription;
}
