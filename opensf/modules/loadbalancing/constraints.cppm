module;

#include <map>
#include <memory>
#include <set>
#include <vector>
#include "Common/EnumTrace.h"
#include "Common/IntegerTypes.h"
#include "Common/macro.h"

namespace Common
{
    class Random;
    class TreeNodeIndex;
}
namespace Federation { struct NodeId; }
namespace Reliability::LoadBalancingComponent
{
    class ApplicationEntry;
    class ServicePackageEntry;
}

#include "Reliability/LoadBalancing/AffinityConstraint.h"
#include "Reliability/LoadBalancing/ApplicationCapacityConstraint.h"
#include "Reliability/LoadBalancing/NodeBlockListConstraint.h"
#include "Reliability/LoadBalancing/NodeCapacityConstraint.h"
#include "Reliability/LoadBalancing/PreferredLocationConstraint.h"
#include "Reliability/LoadBalancing/ReplicaExclusionConstraint.h"
#include "Reliability/LoadBalancing/ScaleoutCountConstraint.h"
#include "Reliability/LoadBalancing/ThrottlingConstraint.h"

export module opensf.loadbalancing.constraints;

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::AffinityConstraint;
    using ::Reliability::LoadBalancingComponent::AffinitySubspace;
    using ::Reliability::LoadBalancingComponent::ApplicationCapacityConstraint;
    using ::Reliability::LoadBalancingComponent::ApplicationCapacitySubspace;
    using ::Reliability::LoadBalancingComponent::NodeBlockListConstraint;
    using ::Reliability::LoadBalancingComponent::NodeCapacityConstraint;
    using ::Reliability::LoadBalancingComponent::NodeCapacitySubspace;
    using ::Reliability::LoadBalancingComponent::PreferredLocationConstraint;
    using ::Reliability::LoadBalancingComponent::PreferredLocationSubspace;
    using ::Reliability::LoadBalancingComponent::ReplicaExclusionDynamicConstraint;
    using ::Reliability::LoadBalancingComponent::ReplicaExclusionDynamicSubspace;
    using ::Reliability::LoadBalancingComponent::ReplicaExclusionStaticConstraint;
    using ::Reliability::LoadBalancingComponent::ScaleoutCountConstraint;
    using ::Reliability::LoadBalancingComponent::ScaleoutCountSubspace;
    using ::Reliability::LoadBalancingComponent::ThrottlingConstraint;
    using ::Reliability::LoadBalancingComponent::ThrottlingSubspace;
}
