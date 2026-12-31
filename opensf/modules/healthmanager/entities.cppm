module;

#include <cstdint>
#include "../common/AsyncCallback.h"
#include "Common/TextTraceWriter.h"
#include "Management/healthmanager/HealthCacheTypes.h"

export module opensf.healthmanager.entities;
import std;

// Parse the delayed cache and store templates while the definitions are visible.
using namespace Common;
using namespace Management::HealthManager;
using std::move;
template void Common::TextTraceWriter::operator()(Common::StringLiteral, Common::StringLiteral, std::int64_t const &) const;
template class Store::ReplicaActivityTraceComponent<Common::TraceTaskCodes::HealthManager>;
template std::shared_ptr<HealthEntity>::shared_ptr(std::shared_ptr<NodeEntity> const &) noexcept;
template NodeEntity * HealthEntityCacheHelper::GetCastedEntityPtr<NodeEntity>(HealthEntitySPtr const &);
template ErrorCode HealthEntityCacheHelper::LoadEntities<NodeHealthId, NodeAttributesStoreData>(
    HealthManagerReplica &, ActivityId const &, std::vector<AttributesStoreDataSPtr> &,
    std::vector<SequenceStreamStoreDataUPtr> &);

export namespace Common
{
    using ::Common::ActivityId;
    using ::Common::AsyncOperationSPtr;
    using ::Common::ComponentRoot;
    using ::Common::DateTime;
    using ::Common::ErrorCode;
    using ::Common::LargeInteger;
    using ::Common::Stopwatch;
    using ::Common::StringLiteral;
    using ::Common::TimedAsyncOperation;
    using ::Common::TimeSpan;
}

export namespace Store
{
    using ::Store::ReplicaActivityId;
    using ::Store::StoreData;
}

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace Query::QueryResourceProperties
{
    using ::Query::QueryResourceProperties::Partition;
    using ::Query::QueryResourceProperties::Replica;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationEntityHealthInformation;
    using ::ServiceModel::ApplicationHealthPolicy;
    using ::ServiceModel::ApplicationHealthPolicyMap;
    using ::ServiceModel::ApplicationHealthPolicyMapSPtr;
    using ::ServiceModel::ApplicationHealthPolicySPtr;
    using ::ServiceModel::AttributeList;
    using ::ServiceModel::ClusterEntityHealthInformation;
    using ::ServiceModel::ClusterHealthPolicy;
    using ::ServiceModel::ClusterHealthPolicySPtr;
    using ::ServiceModel::ClusterUpgradeHealthPolicy;
    using ::ServiceModel::ClusterUpgradeHealthPolicySPtr;
    using ::ServiceModel::Constants;
    using ::ServiceModel::DeployedApplicationEntityHealthInformation;
    using ::ServiceModel::DeployedServicePackageEntityHealthInformation;
    using ::ServiceModel::HealthAttributeNames;
    using ::ServiceModel::HealthEvaluation;
    using ::ServiceModel::HealthEvent;
    using ::ServiceModel::HealthInformation;
    using ::ServiceModel::HealthReport;
    using ::ServiceModel::NodeEntityHealthInformation;
    using ::ServiceModel::PartitionEntityHealthInformation;
    using ::ServiceModel::ServiceEntityHealthInformation;
    using ::ServiceModel::StatefulReplicaEntityHealthInformation;
    using ::ServiceModel::StatelessInstanceEntityHealthInformation;
}

export namespace Management
{
    using ::Management::ManagementConfig;
}

export namespace Management::HealthManager
{
    using ::Management::HealthManager::ApplicationAttributesStoreData;
    using ::Management::HealthManager::ApplicationEntity;
    using ::Management::HealthManager::ApplicationHealthId;
    using ::Management::HealthManager::ApplicationsCache;
    using ::Management::HealthManager::AttributesStoreData;
    using ::Management::HealthManager::AttributesStoreDataSPtr;
    using ::Management::HealthManager::AutoCleanupEventsJobItem;
    using ::Management::HealthManager::CheckInMemoryEntityDataJobItem;
    using ::Management::HealthManager::CleanupEntityExpiredTransientEventsJobItem;
    using ::Management::HealthManager::CleanupEntityJobItem;
    using ::Management::HealthManager::CleanupEntityJobItemBase;
    using ::Management::HealthManager::ClusterAttributesStoreData;
    using ::Management::HealthManager::ClusterCache;
    using ::Management::HealthManager::ClusterEntity;
    using ::Management::HealthManager::ClusterHealthId;
    using ::Management::HealthManager::Constants;
    using ::Management::HealthManager::DeleteEntityJobItem;
    using ::Management::HealthManager::DeployedApplicationAttributesStoreData;
    using ::Management::HealthManager::DeployedApplicationEntity;
    using ::Management::HealthManager::DeployedApplicationHealthId;
    using ::Management::HealthManager::DeployedApplicationsCache;
    using ::Management::HealthManager::DeployedServicePackageAttributesStoreData;
    using ::Management::HealthManager::DeployedServicePackageEntity;
    using ::Management::HealthManager::DeployedServicePackageHealthId;
    using ::Management::HealthManager::DeployedServicePackagesCache;
    using ::Management::HealthManager::EntityJobItem;
    using ::Management::HealthManager::EntityStateFlags;
    using ::Management::HealthManager::HealthCount;
    using ::Management::HealthManager::HealthEntity;
    using ::Management::HealthManager::HealthEntityCache;
    using ::Management::HealthManager::HealthEntityCacheHelper;
    using ::Management::HealthManager::HealthEntitySPtr;
    using ::Management::HealthManager::HealthEventStoreData;
    using ::Management::HealthManager::HealthManagerReplica;
    using ::Management::HealthManager::HMCommonEvents;
    using ::Management::HealthManager::HMEvents;
    using ::Management::HealthManager::IHealthJobItem;
    using ::Management::HealthManager::IHealthJobItemSPtr;
    using ::Management::HealthManager::IReportRequestContextProcessor;
    using ::Management::HealthManager::ISequenceStreamRequestContextProcessor;
    using ::Management::HealthManager::NodeAttributesStoreData;
    using ::Management::HealthManager::NodeEntity;
    using ::Management::HealthManager::NodeHealthId;
    using ::Management::HealthManager::NodesCache;
    using ::Management::HealthManager::PartitionAttributesStoreData;
    using ::Management::HealthManager::PartitionEntity;
    using ::Management::HealthManager::PartitionHealthId;
    using ::Management::HealthManager::PartitionsCache;
    using ::Management::HealthManager::ProcessReportEntityJobItem;
    using ::Management::HealthManager::ReplicaAttributesStoreData;
    using ::Management::HealthManager::ReplicaEntity;
    using ::Management::HealthManager::ReplicaHealthId;
    using ::Management::HealthManager::ReplicasCache;
    using ::Management::HealthManager::ReportRequestContext;
    using ::Management::HealthManager::RequestContext;
    using ::Management::HealthManager::SequenceStreamInformation;
    using ::Management::HealthManager::SequenceStreamRequestContext;
    using ::Management::HealthManager::SequenceStreamStoreData;
    using ::Management::HealthManager::SequenceStreamStoreDataUPtr;
    using ::Management::HealthManager::ServiceAttributesStoreData;
    using ::Management::HealthManager::ServiceEntity;
    using ::Management::HealthManager::ServiceHealthId;
    using ::Management::HealthManager::ServicesCache;

    namespace HealthEntityState
    {
        using ::Management::HealthManager::HealthEntityState::Enum;
        using enum ::Management::HealthManager::HealthEntityState::Enum;
    }
    namespace HealthEntityKind
    {
        using ::Management::HealthManager::HealthEntityKind::Enum;
    }
    namespace EntityJobItemState
    {
        using enum ::Management::HealthManager::EntityJobItemState::Enum;
    }
}
