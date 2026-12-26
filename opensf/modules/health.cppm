module;

#include "Common/CommonConfig.h"
#include "Common/FormatHandler.h"
#include "ServiceModel/HealthStateTypes.h"
#include "ServiceModel/HealthEvaluationTypes.h"
#include "ServiceModel/HealthFilterTypes.h"
#include "ServiceModel/ApplicationUnhealthyEvaluation.h"
#include "ServiceModel/PagingStatus.h"

export module opensf.servicemodel.health;

// Parse both narrow and wide resource formatting paths before exporting the health types.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, std::wstring const &) const;

export namespace Common
{
    using ::Common::CommonConfig;
    using ::Common::Guid;
    using ::Common::ISizeEstimator;
    using ::Common::NamingUri;
    using ::Common::Uri;
}

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationAggregatedHealthState;
    using ::ServiceModel::ApplicationHealthEvaluation;
    using ::ServiceModel::ApplicationHealthStateChunk;
    using ::ServiceModel::ApplicationHealthStateChunkList;
    using ::ServiceModel::ApplicationHealthStateFilter;
    using ::ServiceModel::ApplicationHealthStateFilterList;
    using ::ServiceModel::ApplicationHealthStatesFilter;
    using ::ServiceModel::ApplicationHealthStatisticsFilter;
    using ::ServiceModel::ApplicationTypeApplicationsHealthEvaluation;
    using ::ServiceModel::ApplicationUnhealthyEvaluation;
    using ::ServiceModel::ApplicationsHealthEvaluation;
    using ::ServiceModel::ClusterHealthChunk;
    using ::ServiceModel::ClusterHealthStatisticsFilter;
    using ::ServiceModel::DeltaNodesCheckHealthEvaluation;
    using ::ServiceModel::DeployedApplicationAggregatedHealthState;
    using ::ServiceModel::DeployedApplicationHealthEvaluation;
    using ::ServiceModel::DeployedApplicationHealthStateChunk;
    using ::ServiceModel::DeployedApplicationHealthStateChunkList;
    using ::ServiceModel::DeployedApplicationHealthStateFilter;
    using ::ServiceModel::DeployedApplicationHealthStateFilterList;
    using ::ServiceModel::DeployedApplicationHealthStatesFilter;
    using ::ServiceModel::DeployedApplicationHealthStatisticsFilter;
    using ::ServiceModel::DeployedApplicationsHealthEvaluation;
    using ::ServiceModel::DeployedServicePackageAggregatedHealthState;
    using ::ServiceModel::DeployedServicePackageHealthEvaluation;
    using ::ServiceModel::DeployedServicePackageHealthStateChunk;
    using ::ServiceModel::DeployedServicePackageHealthStateChunkList;
    using ::ServiceModel::DeployedServicePackageHealthStateFilter;
    using ::ServiceModel::DeployedServicePackageHealthStateFilterList;
    using ::ServiceModel::DeployedServicePackageHealthStatesFilter;
    using ::ServiceModel::DeployedServicePackagesHealthEvaluation;
    using ::ServiceModel::EventHealthEvaluation;
    using ::ServiceModel::HealthEvaluation;
    using ::ServiceModel::HealthEvaluationBase;
    using ::ServiceModel::HealthEvaluationBaseSPtr;
    using ::ServiceModel::HealthEvaluationList;
    using ::ServiceModel::HealthEvaluationSerializationTypeActivator;
    using ::ServiceModel::HealthEvaluationWithChildrenBase;
    using ::ServiceModel::HealthEvent;
    using ::ServiceModel::HealthEventsFilter;
    using ::ServiceModel::HealthStateChunkList;
    using ::ServiceModel::HealthStateFilterHelper;
    using ::ServiceModel::HealthStatisticsFilter;
    using ::ServiceModel::NodeAggregatedHealthState;
    using ::ServiceModel::NodeHealthEvaluation;
    using ::ServiceModel::NodeHealthStateChunk;
    using ::ServiceModel::NodeHealthStateChunkList;
    using ::ServiceModel::NodeHealthStateFilter;
    using ::ServiceModel::NodeHealthStateFilterList;
    using ::ServiceModel::NodeHealthStatesFilter;
    using ::ServiceModel::NodesHealthEvaluation;
    using ::ServiceModel::PagingStatus;
    using ::ServiceModel::PartitionAggregatedHealthState;
    using ::ServiceModel::PartitionHealthEvaluation;
    using ::ServiceModel::PartitionHealthStateChunk;
    using ::ServiceModel::PartitionHealthStateChunkList;
    using ::ServiceModel::PartitionHealthStateFilter;
    using ::ServiceModel::PartitionHealthStateFilterList;
    using ::ServiceModel::PartitionHealthStatesFilter;
    using ::ServiceModel::PartitionHealthStatisticsFilter;
    using ::ServiceModel::PartitionsHealthEvaluation;
    using ::ServiceModel::ReplicaAggregatedHealthState;
    using ::ServiceModel::ReplicaHealthEvaluation;
    using ::ServiceModel::ReplicaHealthStateChunk;
    using ::ServiceModel::ReplicaHealthStateChunkList;
    using ::ServiceModel::ReplicaHealthStateFilter;
    using ::ServiceModel::ReplicaHealthStateFilterList;
    using ::ServiceModel::ReplicaHealthStatesFilter;
    using ::ServiceModel::ReplicasHealthEvaluation;
    using ::ServiceModel::ServiceAggregatedHealthState;
    using ::ServiceModel::ServiceHealthEvaluation;
    using ::ServiceModel::ServiceHealthStateChunk;
    using ::ServiceModel::ServiceHealthStateChunkList;
    using ::ServiceModel::ServiceHealthStateFilter;
    using ::ServiceModel::ServiceHealthStateFilterList;
    using ::ServiceModel::ServiceHealthStatesFilter;
    using ::ServiceModel::ServiceHealthStatisticsFilter;
    using ::ServiceModel::ServicesHealthEvaluation;
    using ::ServiceModel::SystemApplicationHealthEvaluation;
    using ::ServiceModel::UDDeployedApplicationsHealthEvaluation;
    using ::ServiceModel::UDNodesHealthEvaluation;
    using ::ServiceModel::UpgradeDomainDeltaNodesCheckHealthEvaluation;
}
