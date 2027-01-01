module;

#include <cstdint>
#include "../../common/AsyncCallback.h"
#include "Reliability/Failover/fm/CacheTypes.h"
#include "Reliability/Failover/fm/ManagerTypes.h"
#include "Reliability/Failover/fm/QueueTypes.h"
#include "Reliability/Failover/fm/FederationTypes.h"
#include "Reliability/Failover/fm/ApplicationTypes.h"
#include "Reliability/Failover/fm/StoreTypes.h"
#include "Reliability/Failover/fm/LoadTypes.h"
#include "Reliability/Failover/fm/ReplicaMessageTypes.h"
#include "ServiceModel/federation/NodeIdGenerator.h"
#include "Reliability/LoadBalancing/Constants.h"
#include "Reliability/LoadBalancing/NodeDescription.h"
#include "Reliability/LoadBalancing/ServiceTypeDescription.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"

export module opensf.failover.fm.operations;
import std;

// Parse the delayed completion and operation-context templates in their provider.
template Common::AsyncOperation * Common::AsyncOperation::End<Common::AsyncOperation>(
    Common::AsyncOperationSPtr const &);
template std::unique_ptr<Common::OperationContext<std::int64_t>> Common::AsyncOperation::PopOperationContext<std::int64_t>();
template Common::AsyncCallback Common::OperationContextCallback<std::int64_t>(Common::AsyncCallback const &, std::int64_t &&);
namespace FM = Reliability::FailoverManagerComponent;
template bool Common::JobQueue<FM::CommitJobItemUPtr, FM::FailoverManager>::Enqueue(FM::CommitJobItemUPtr &&);
template void FM::Replica::GenerateAction<FM::DeleteReplicaAction>(
    std::vector<FM::StateMachineActionUPtr> &, FM::Replica &);
template void FM::Replica::GenerateAction<FM::AddReplicaAction>(
    std::vector<FM::StateMachineActionUPtr> &, FM::FailoverUnit &, FM::Replica &);
using PackageNames = std::map<ServiceModel::ServicePackageVersionInstance, std::wstring>;
template PackageNames::map(PackageNames const &);

export namespace Common
{
    using ::Common::AcquireMutexLock;
    using ::Common::AsyncCallback;
    using ::Common::AsyncOperation;
    using ::Common::AsyncOperationSPtr;
    using ::Common::DateTime;
    using ::Common::ErrorCode;
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::operator!=;
    using ::Common::OperationContext;
    using ::Common::OperationContextCallback;
    using ::Common::Stopwatch;
    using ::Common::StopwatchTime;
    using ::Common::TimeSpan;
    using ::Common::atomic_uint64;
}

export namespace Federation
{
    using ::Federation::NodeId;
    using ::Federation::NodeInstance;
}

export namespace Store { using ::Store::IStoreBase; }

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::CodePackageContainersImagesMap;
    using ::ServiceModel::ServicePackageResourceGovernanceMap;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
}

export namespace Reliability
{
    using ::Reliability::ApplicationCapacityDescription;
    using ::Reliability::ConsistencyUnitDescription;
    using ::Reliability::ConsistencyUnitId;
    using ::Reliability::Constants;
    using ::Reliability::DeleteReplicaMessageBody;
    using ::Reliability::FailoverConfig;
    using ::Reliability::FailoverUnitId;
    using ::Reliability::NodeDescription;
    using ::Reliability::ReplicaDescription;
    using ::Reliability::ReplicaMessageBody;
    using ::Reliability::ServiceDescription;
    using ::Reliability::ServiceTypeInfo;
    namespace PersistenceState
    {
        using ::Reliability::PersistenceState::Enum;
        using enum ::Reliability::PersistenceState::Enum;
    }
    namespace LoadBalancingComponent
    {
        using ::Reliability::LoadBalancingComponent::Constants;
        using ::Reliability::LoadBalancingComponent::IPlacementAndLoadBalancing;
        using ::Reliability::LoadBalancingComponent::LoadOrMoveCostDescription;
        using ::Reliability::LoadBalancingComponent::NodeDescription;
        using ::Reliability::LoadBalancingComponent::ServiceTypeDescription;
    }
    namespace ServiceTypeUpdateKind
    {
        using ::Reliability::ServiceTypeUpdateKind::Enum;
        using enum ::Reliability::ServiceTypeUpdateKind::Enum;
    }
}

export namespace Reliability::FailoverManagerComponent
{
    using ::Reliability::FailoverManagerComponent::AddInstanceAction;
    using ::Reliability::FailoverManagerComponent::AddPrimaryAction;
    using ::Reliability::FailoverManagerComponent::AddReplicaAction;
    using ::Reliability::FailoverManagerComponent::ApplicationEntrySPtr;
    using ::Reliability::FailoverManagerComponent::ApplicationInfo;
    using ::Reliability::FailoverManagerComponent::ApplicationInfoSPtr;
    using ::Reliability::FailoverManagerComponent::ApplicationUpgrade;
    using ::Reliability::FailoverManagerComponent::ApplicationUpgradeUPtr;
    using ::Reliability::FailoverManagerComponent::CommitJobItem;
    using ::Reliability::FailoverManagerComponent::CommitJobQueue;
    using ::Reliability::FailoverManagerComponent::CreateServiceCommitJobItem;
    using ::Reliability::FailoverManagerComponent::CreateServiceCommitJobItemUPtr;
    using ::Reliability::FailoverManagerComponent::DeleteReplicaAction;
    using ::Reliability::FailoverManagerComponent::DoReconfigurationAction;
    using ::Reliability::FailoverManagerComponent::DynamicStateMachineTaskUPtr;
    using ::Reliability::FailoverManagerComponent::FailoverManager;
    using ::Reliability::FailoverManagerComponent::FailoverManagerStore;
    using ::Reliability::FailoverManagerComponent::FailoverUnit;
    using ::Reliability::FailoverManagerComponent::FailoverUnitCacheEntry;
    using ::Reliability::FailoverManagerComponent::FailoverUnitCommitJobItem;
    using ::Reliability::FailoverManagerComponent::FailoverUnitJob;
    using ::Reliability::FailoverManagerComponent::FailoverUnitUPtr;
    using ::Reliability::FailoverManagerComponent::INodeCache;
    using ::Reliability::FailoverManagerComponent::LoadCache;
    using ::Reliability::FailoverManagerComponent::LoadInfo;
    using ::Reliability::FailoverManagerComponent::LoadInfoSPtr;
    using ::Reliability::FailoverManagerComponent::LockedApplicationInfo;
    using ::Reliability::FailoverManagerComponent::LockedFailoverUnitPtr;
    using ::Reliability::FailoverManagerComponent::LockedNodeInfo;
    using ::Reliability::FailoverManagerComponent::LockedServiceInfo;
    using ::Reliability::FailoverManagerComponent::LockedServiceType;
    using ::Reliability::FailoverManagerComponent::MarkServiceAsDeletedCommitJobItem;
    using ::Reliability::FailoverManagerComponent::MarkServiceAsDeletedCommitJobItemUPtr;
    using ::Reliability::FailoverManagerComponent::NodeInfo;
    using ::Reliability::FailoverManagerComponent::NodeInfoSPtr;
    using ::Reliability::FailoverManagerComponent::RemoveApplicationCommitJobItem;
    using ::Reliability::FailoverManagerComponent::RemoveInstanceAction;
    using ::Reliability::FailoverManagerComponent::RemoveNodeCommitJobItem;
    using ::Reliability::FailoverManagerComponent::RemoveReplicaAction;
    using ::Reliability::FailoverManagerComponent::RemoveServiceCommitJobItem;
    using ::Reliability::FailoverManagerComponent::RemoveServiceTypeCommitJobItem;
    using ::Reliability::FailoverManagerComponent::RepartitionInfo;
    using ::Reliability::FailoverManagerComponent::RepartitionInfoUPtr;
    using ::Reliability::FailoverManagerComponent::Replica;
    using ::Reliability::FailoverManagerComponent::ReplicaIterator;
    using ::Reliability::FailoverManagerComponent::ServiceCache;
    using ::Reliability::FailoverManagerComponent::ServiceInfo;
    using ::Reliability::FailoverManagerComponent::ServiceInfoSPtr;
    using ::Reliability::FailoverManagerComponent::ServiceType;
    using ::Reliability::FailoverManagerComponent::ServiceTypeSPtr;
    using ::Reliability::FailoverManagerComponent::StateMachineAction;
    using ::Reliability::FailoverManagerComponent::StateMachineActionUPtr;
    using ::Reliability::FailoverManagerComponent::StateMachineTask;
    namespace RepartitionType
    {
        using ::Reliability::FailoverManagerComponent::RepartitionType::Enum;
        using enum ::Reliability::FailoverManagerComponent::RepartitionType::Enum;
        using ::Reliability::FailoverManagerComponent::RepartitionType::WriteToTextWriter;
    }
}
