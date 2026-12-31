module;

#include "Reliability/LoadBalancing/PlacementEntryTypes.h"
#include "Reliability/LoadBalancing/ApplicationNodeCount.h"
#include "Reliability/LoadBalancing/ApplicationNodeLoads.h"
#include "Reliability/LoadBalancing/ApplicationReservedLoads.h"
#include "Reliability/LoadBalancing/ApplicationTotalLoad.h"
#include "Reliability/LoadBalancing/PartitionDomainStructure.h"

export module opensf.loadbalancing.entries;
import std;

// Parse the tree and callback operations before delayed-template consumers import them.
using PlacementNodeCounts = std::map<Reliability::LoadBalancingComponent::NodeEntry const *, size_t>;
template PlacementNodeCounts::map(PlacementNodeCounts const &);
template PlacementNodeCounts::iterator PlacementNodeCounts::erase(PlacementNodeCounts::const_iterator);
template PlacementNodeCounts::const_iterator PlacementNodeCounts::find(PlacementNodeCounts::key_type const &) const;
using ReplicaVisitor = void (*)(Reliability::LoadBalancingComponent::PlacementReplica const *);
template std::function<void(Reliability::LoadBalancingComponent::PlacementReplica const *)>::function(ReplicaVisitor);
using DomainTree = Reliability::LoadBalancingComponent::PartitionDomainTree;
template DomainTree::Node & DomainTree::GetNodeByIndex(Common::TreeNodeIndex const &);
template void DomainTree::ForEachNodeInPath(Common::TreeNodeIndex const &, std::function<void(DomainTree::Node &)>);

export namespace Common
{
    using ::Common::TreeNodeIndex;
}

export namespace Reliability::LoadBalancingComponent
{
    using ::Reliability::LoadBalancingComponent::ApplicationEntry;
    using ::Reliability::LoadBalancingComponent::ApplicationNodeCount;
    using ::Reliability::LoadBalancingComponent::ApplicationNodeLoads;
    using ::Reliability::LoadBalancingComponent::ApplicationReservedLoad;
    using ::Reliability::LoadBalancingComponent::ApplicationTotalLoad;
    using ::Reliability::LoadBalancingComponent::LoadBalancingDomainEntry;
    using ::Reliability::LoadBalancingComponent::LoadEntry;
    using ::Reliability::LoadBalancingComponent::Movement;
    using ::Reliability::LoadBalancingComponent::NodeEntry;
    using ::Reliability::LoadBalancingComponent::NodeMetrics;
    using ::Reliability::LoadBalancingComponent::PartitionDomainStructure;
    using ::Reliability::LoadBalancingComponent::PartitionDomainTree;
    using ::Reliability::LoadBalancingComponent::PartitionEntry;
    using ::Reliability::LoadBalancingComponent::PlacementReplica;
    using ::Reliability::LoadBalancingComponent::Service;
    using ::Reliability::LoadBalancingComponent::ServiceEntry;
    using ::Reliability::LoadBalancingComponent::ServicePackageEntry;
}
