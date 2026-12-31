module;

#include "../../common/AsyncCallback.h"
#include "Reliability/Failover/ra/ProxyApiTypes.h"
#include "Reliability/Failover/ra/LocalFailoverUnitProxyMap.h"
export module opensf.failover.ra.proxy;
import std;

template std::weak_ptr<Common::AsyncOperation> &
    std::weak_ptr<Common::AsyncOperation>::operator=(Common::AsyncOperationSPtr const &) noexcept;

export namespace Reliability
{
    using ::Reliability::Epoch;
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::FailoverUnitDescription;
    using ::Reliability::FailoverUnitId;
    using ::Reliability::ReplicaDescription;
    using ::Reliability::ServiceDescription;
    namespace ReconfigurationAgentComponent
    {
        using ::Reliability::ReconfigurationAgentComponent::ComProxyReplicatorUPtr;
        using ::Reliability::ReconfigurationAgentComponent::ComProxyStatefulService;
        using ::Reliability::ReconfigurationAgentComponent::ComProxyStatelessService;
        using ::Reliability::ReconfigurationAgentComponent::ComServicePartitionBase;
        using ::Reliability::ReconfigurationAgentComponent::ComServicePartitionInfo;
        using ::Reliability::ReconfigurationAgentComponent::ComStatefulServicePartition;
        using ::Reliability::ReconfigurationAgentComponent::ComStatelessServicePartition;
        using ::Reliability::ReconfigurationAgentComponent::CompatibleOperationTable;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitProxy;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitProxyOperationManagerBase;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitProxySPtr;
        using ::Reliability::ReconfigurationAgentComponent::FailoverUnitProxyWPtr;
        using ::Reliability::ReconfigurationAgentComponent::ExecutingOperation;
        using ::Reliability::ReconfigurationAgentComponent::LockedFailoverUnitProxyPtr;
        using ::Reliability::ReconfigurationAgentComponent::LocalFailoverUnitProxyMap;
        using ::Reliability::ReconfigurationAgentComponent::IReconfigurationAgentProxy;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgentProxy;
        using ::Reliability::ReconfigurationAgentComponent::ReconfigurationAgentProxyId;
        using ::Reliability::ReconfigurationAgentComponent::ProxyErrorCode;
        using ::Reliability::ReconfigurationAgentComponent::ProxyOutgoingMessageUPtr;
        using ::Reliability::ReconfigurationAgentComponent::ReplicaProxy;
        using ::Reliability::ReconfigurationAgentComponent::ReplicatorOperationManager;
        using ::Reliability::ReconfigurationAgentComponent::ServiceOperationManager;
    }
}

export namespace ServiceModel { using ::ServiceModel::SystemServiceApplicationNameHelper; }
export namespace Federation { using ::Federation::NodeId; }
