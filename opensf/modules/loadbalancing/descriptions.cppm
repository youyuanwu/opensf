module;

#include "Common/EnumTrace.h"
#include "Common/TextWriter.h"
#include "Reliability/LoadBalancing/PLBTrace.h"
#include "Reliability/LoadBalancing/PLBSchedulerAction.h"
#include "Reliability/LoadBalancing/ApplicationCapacitiesDescription.h"
#include "Reliability/LoadBalancing/ServicePackageNode.h"

export module opensf.loadbalancing.descriptions;

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::ApplicationCapacitiesDescription;
    using ::Reliability::LoadBalancingComponent::FormatUpgradeDomains;
    using ::Reliability::LoadBalancingComponent::PLBSchedulerAction;
    using ::Reliability::LoadBalancingComponent::ServicePackageNode;
    using ::Reliability::LoadBalancingComponent::WritePLBDump;
}
