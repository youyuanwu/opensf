module;

#include "../common/AsyncCallback.h"
#include "Common/CommonConfig.h"
#include "Common/FabricSerializer.h"
#include "Common/FormatHandler.h"
#include "Common/XmlWriter.h"
#include "ServiceModel/HealthStateTypes.h"
#include "ServiceModel/HealthEvaluationTypes.h"
#include "ServiceModel/HealthFilterTypes.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/EntityHealthTypes.h"
#include "ServiceModel/HealthAttributeNames.h"
#include "ServiceModel/management/HealthManager/SequenceStreamInformation.h"
#include "ServiceModel/management/HealthManager/SequenceStreamId.h"
#include "ServiceModel/management/HealthManager/HealthReportResult.h"
#include "ServiceModel/management/HealthManager/SequenceStreamResult.h"
#include "ServiceModel/management/HealthManager/ClusterUpgradeStateSnapshot.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/ServiceTypeHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicy.h"
#include "ServiceModel/ClusterHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicyMap.h"
#include "ServiceModel/ApplicationHealthQueryDescription.h"
#include "ServiceModel/ClusterHealthQueryDescription.h"
#include "ServiceModel/ClusterHealthChunkQueryDescription.h"
#include "ServiceModel/DeployedApplicationHealthQueryDescription.h"
#include "ServiceModel/DeployedServicePackageHealthQueryDescription.h"
#include "ServiceModel/NodeHealthQueryDescription.h"
#include "ServiceModel/PartitionHealthQueryDescription.h"
#include "ServiceModel/ReplicaHealthQueryDescription.h"
#include "ServiceModel/ServiceHealthQueryDescription.h"
#include "ServiceModel/PagingStatus.h"

export module opensf.servicemodel.health;

// Parse both narrow and wide resource formatting paths before exporting the health types.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, std::wstring const &) const;

export namespace Common
{
    using ::Common::CommonConfig;
    using ::Common::DateTime;
    using ::Common::FabricSerializer;
    using ::Common::Guid;
    using ::Common::ISizeEstimator;
    using ::Common::LargeInteger;
    using ::Common::NamingUri;
    using ::Common::StringCollection;
    using ::Common::TimeSpan;
    using ::Common::Uri;
}

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationAggregatedHealthState;
    using ::ServiceModel::ApplicationEntityHealthInformation;
    using ::ServiceModel::ApplicationHealth;
    using ::ServiceModel::ApplicationHealthEvaluation;
    using ::ServiceModel::ApplicationHealthPolicy;
    using ::ServiceModel::ApplicationHealthPolicyMap;
    using ::ServiceModel::ApplicationHealthQueryDescription;
    using ::ServiceModel::ApplicationHealthStateChunk;
    using ::ServiceModel::ApplicationHealthStateChunkList;
    using ::ServiceModel::ApplicationHealthStateFilter;
    using ::ServiceModel::ApplicationHealthStateFilterList;
    using ::ServiceModel::ApplicationHealthStatesFilter;
    using ::ServiceModel::ApplicationHealthStatisticsFilter;
    using ::ServiceModel::ApplicationTypeApplicationsHealthEvaluation;
    using ::ServiceModel::ApplicationUnhealthyEvaluation;
    using ::ServiceModel::ApplicationsHealthEvaluation;
    using ::ServiceModel::AttributeList;
    using ::ServiceModel::ClusterEntityHealthInformation;
    using ::ServiceModel::ClusterHealth;
    using ::ServiceModel::ClusterHealthChunk;
    using ::ServiceModel::ClusterHealthChunkQueryDescription;
    using ::ServiceModel::ClusterHealthPolicy;
    using ::ServiceModel::ClusterHealthQueryDescription;
    using ::ServiceModel::ClusterHealthStatisticsFilter;
    using ::ServiceModel::Constants;
    using ::ServiceModel::DeltaNodesCheckHealthEvaluation;
    using ::ServiceModel::DeployedApplicationAggregatedHealthState;
    using ::ServiceModel::DeployedApplicationEntityHealthInformation;
    using ::ServiceModel::DeployedApplicationHealth;
    using ::ServiceModel::DeployedApplicationHealthEvaluation;
    using ::ServiceModel::DeployedApplicationHealthQueryDescription;
    using ::ServiceModel::DeployedApplicationHealthStateChunk;
    using ::ServiceModel::DeployedApplicationHealthStateChunkList;
    using ::ServiceModel::DeployedApplicationHealthStateFilter;
    using ::ServiceModel::DeployedApplicationHealthStateFilterList;
    using ::ServiceModel::DeployedApplicationHealthStatesFilter;
    using ::ServiceModel::DeployedApplicationHealthStatisticsFilter;
    using ::ServiceModel::DeployedApplicationsHealthEvaluation;
    using ::ServiceModel::DeployedServicePackageAggregatedHealthState;
    using ::ServiceModel::DeployedServicePackageEntityHealthInformation;
    using ::ServiceModel::DeployedServicePackageHealth;
    using ::ServiceModel::DeployedServicePackageHealthEvaluation;
    using ::ServiceModel::DeployedServicePackageHealthQueryDescription;
    using ::ServiceModel::DeployedServicePackageHealthStateChunk;
    using ::ServiceModel::DeployedServicePackageHealthStateChunkList;
    using ::ServiceModel::DeployedServicePackageHealthStateFilter;
    using ::ServiceModel::DeployedServicePackageHealthStateFilterList;
    using ::ServiceModel::DeployedServicePackageHealthStatesFilter;
    using ::ServiceModel::DeployedServicePackagesHealthEvaluation;
    using ::ServiceModel::EntityHealthBase;
    using ::ServiceModel::EntityHealthInformation;
    using ::ServiceModel::EntityHealthInformationSPtr;
    using ::ServiceModel::EntityHealthInformationSerializationTypeActivator;
    using ::ServiceModel::EventHealthEvaluation;
    using ::ServiceModel::HealthAttributeNames;
    using ::ServiceModel::HealthEvaluation;
    using ::ServiceModel::HealthEvaluationBase;
    using ::ServiceModel::HealthEvaluationBaseSPtr;
    using ::ServiceModel::HealthEvaluationList;
    using ::ServiceModel::HealthEvaluationSerializationTypeActivator;
    using ::ServiceModel::HealthEvaluationWithChildrenBase;
    using ::ServiceModel::HealthEvent;
    using ::ServiceModel::HealthEventsFilter;
    using ::ServiceModel::HealthInformation;
    using ::ServiceModel::HealthReport;
    using ::ServiceModel::HealthReportSendOptions;
    using ::ServiceModel::HealthReportSendOptionsUPtr;
    using ::ServiceModel::HealthStateChunkList;
    using ::ServiceModel::HealthStateFilterHelper;
    using ::ServiceModel::HealthStatisticsFilter;
    using ::ServiceModel::NodeAggregatedHealthState;
    using ::ServiceModel::NodeEntityHealthInformation;
    using ::ServiceModel::NodeHealth;
    using ::ServiceModel::NodeHealthEvaluation;
    using ::ServiceModel::NodeHealthQueryDescription;
    using ::ServiceModel::NodeHealthStateChunk;
    using ::ServiceModel::NodeHealthStateChunkList;
    using ::ServiceModel::NodeHealthStateFilter;
    using ::ServiceModel::NodeHealthStateFilterList;
    using ::ServiceModel::NodeHealthStatesFilter;
    using ::ServiceModel::NodesHealthEvaluation;
    using ::ServiceModel::PagingStatus;
    using ::ServiceModel::PartitionAggregatedHealthState;
    using ::ServiceModel::PartitionEntityHealthInformation;
    using ::ServiceModel::PartitionHealth;
    using ::ServiceModel::PartitionHealthEvaluation;
    using ::ServiceModel::PartitionHealthQueryDescription;
    using ::ServiceModel::PartitionHealthStateChunk;
    using ::ServiceModel::PartitionHealthStateChunkList;
    using ::ServiceModel::PartitionHealthStateFilter;
    using ::ServiceModel::PartitionHealthStateFilterList;
    using ::ServiceModel::PartitionHealthStatesFilter;
    using ::ServiceModel::PartitionHealthStatisticsFilter;
    using ::ServiceModel::PartitionsHealthEvaluation;
    using ::ServiceModel::QueryArgumentMap;
    using ::ServiceModel::ReplicaAggregatedHealthState;
    using ::ServiceModel::ReplicaHealth;
    using ::ServiceModel::ReplicaHealthEvaluation;
    using ::ServiceModel::ReplicaHealthQueryDescription;
    using ::ServiceModel::ReplicaHealthStateChunk;
    using ::ServiceModel::ReplicaHealthStateChunkList;
    using ::ServiceModel::ReplicaHealthStateFilter;
    using ::ServiceModel::ReplicaHealthStateFilterList;
    using ::ServiceModel::ReplicaHealthStatesFilter;
    using ::ServiceModel::ReplicasHealthEvaluation;
    using ::ServiceModel::ServiceAggregatedHealthState;
    using ::ServiceModel::ServiceEntityHealthInformation;
    using ::ServiceModel::ServiceHealth;
    using ::ServiceModel::ServiceHealthEvaluation;
    using ::ServiceModel::ServiceHealthQueryDescription;
    using ::ServiceModel::ServiceHealthStateChunk;
    using ::ServiceModel::ServiceHealthStateChunkList;
    using ::ServiceModel::ServiceHealthStateFilter;
    using ::ServiceModel::ServiceHealthStateFilterList;
    using ::ServiceModel::ServiceHealthStatesFilter;
    using ::ServiceModel::ServiceHealthStatisticsFilter;
    using ::ServiceModel::ServicesHealthEvaluation;
    using ::ServiceModel::StatefulReplicaEntityHealthInformation;
    using ::ServiceModel::StatelessInstanceEntityHealthInformation;
    using ::ServiceModel::SystemApplicationHealthEvaluation;
    using ::ServiceModel::UDDeployedApplicationsHealthEvaluation;
    using ::ServiceModel::UDNodesHealthEvaluation;
    using ::ServiceModel::UpgradeDomainDeltaNodesCheckHealthEvaluation;
}

export namespace Management::HealthManager
{
    using ::Management::HealthManager::ClusterUpgradeStateSnapshot;
    using ::Management::HealthManager::EntityKindHealthStateCount;
    using ::Management::HealthManager::HealthReportResult;
    using ::Management::HealthManager::HealthStateCount;
    using ::Management::HealthManager::HealthStateCountMap;
    using ::Management::HealthManager::HealthStatistics;
    using ::Management::HealthManager::HealthStatisticsUPtr;
    using ::Management::HealthManager::SequenceStreamId;
    using ::Management::HealthManager::SequenceStreamInformation;
    using ::Management::HealthManager::SequenceStreamResult;
    using ::Management::HealthManager::UnhealthyState;
}
