module;

#include <cstdint>
#include "Serialization.h"

#include <set>
#include <unordered_set>
#include "../common/AsyncCallback.h"
#include "Common/TraceEvent.h"
#include "ServiceModel/HealthQueryTypes.h"
#include "ServiceModel/HealthState.h"
#include "Common/ParameterValidator.h"
#include "Common/StringResource.h"
#include "inc/resourceids.h"
#include "ServiceModel/HMResource.h"

export module opensf.servicemodel.health;
import std;

// Parse trace field registration before importing the health types with delayed templates.
template void Common::TraceEvent::AddField<std::uint64_t>(std::string const &);
template void Common::TraceEvent::AddField<bool>(std::string const &);
template void Common::TraceEvent::AddEventField<std::wstring>(std::string &, std::string const &, size_t &);
template Serialization::Status FabricSerializationHelper::Write(std::unique_ptr<ServiceModel::NodeHealth> &);
template Serialization::Status FabricSerializationHelper::Read(
    std::unique_ptr<ServiceModel::NodeHealth> &, Serialization::FabricActivatorFunction);

// Parse the duplicate-filter checks' container operations before importing libc++.
template std::unordered_set<std::wstring>::~unordered_set();
template std::unordered_set<FABRIC_REPLICA_ID>::~unordered_set();
template std::pair<std::unordered_set<std::wstring>::iterator, bool>
    std::unordered_set<std::wstring>::insert(std::wstring const &);
template std::pair<std::unordered_set<FABRIC_REPLICA_ID>::iterator, bool>
    std::unordered_set<FABRIC_REPLICA_ID>::insert(FABRIC_REPLICA_ID &&);
template std::pair<std::set<Common::Guid>::iterator, bool>
    std::set<Common::Guid>::insert(Common::Guid const &);
using NodeHealthMap = std::map<Federation::NodeId, FABRIC_HEALTH_STATE>;
template NodeHealthMap::const_iterator NodeHealthMap::find(Federation::NodeId const &) const;
template std::pair<NodeHealthMap::iterator, bool> NodeHealthMap::insert(
    std::pair<Federation::NodeId &&, FABRIC_HEALTH_STATE &&> &&);

template class ServiceModel::HealthStateFilterList<ServiceModel::NodeHealthStateFilter,
    FABRIC_NODE_HEALTH_STATE_FILTER, FABRIC_NODE_HEALTH_STATE_FILTER_LIST>;
template class ServiceModel::HealthStateFilterList<ServiceModel::ApplicationHealthStateFilter,
    FABRIC_APPLICATION_HEALTH_STATE_FILTER, FABRIC_APPLICATION_HEALTH_STATE_FILTER_LIST>;

// Parse both narrow and wide resource formatting paths before exporting the health types.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, std::wstring const &) const;

// Parse both list conversion templates while their SDK prerequisites are visible.
template Common::ErrorCode ServiceModel::PublicApiHelper::ToPublicApiList<
    ServiceModel::NodeHealthStateChunk, FABRIC_NODE_HEALTH_STATE_CHUNK>(
        Common::ScopedHeap &, std::vector<ServiceModel::NodeHealthStateChunk> const &,
        FABRIC_NODE_HEALTH_STATE_CHUNK_LIST &);
template Common::ErrorCode ServiceModel::PublicApiHelper::FromPublicApiList(
    FABRIC_NODE_HEALTH_STATE_CHUNK_LIST const *, std::vector<ServiceModel::NodeHealthStateChunk> &);

export namespace opensf
{
    inline constexpr FABRIC_SEQUENCE_NUMBER auto_sequence_number = FABRIC_AUTO_SEQUENCE_NUMBER;
    inline constexpr std::uint32_t health_report_infinite_ttl = FABRIC_HEALTH_REPORT_INFINITE_TTL;
}

export namespace Common
{
    using ::Common::CommonConfig;
    using ::Common::DateTime;
    using ::Common::FabricSerializer;
    using ::Common::Guid;
    using ::Common::ISizeEstimator;
    using ::Common::LargeInteger;
    using ::Common::NamingUri;
    using ::Common::ParameterValidator;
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
    namespace HealthState
    {
        using ::ServiceModel::HealthState::Enum;
        using enum ::ServiceModel::HealthState::Enum;
        using ::ServiceModel::HealthState::Trace;
        using ::ServiceModel::HealthState::ToString;
        using ::ServiceModel::HealthState::WriteToTextWriter;
        using ::ServiceModel::HealthState::ConvertToPublicHealthState;
        using ::ServiceModel::HealthState::ConvertToServiceModelHealthState;
    }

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
    using ::ServiceModel::ApplicationHealthStateFilterListWrapper;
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
    using ::ServiceModel::HealthStateFilterMask;
    using ::ServiceModel::HealthStatisticsFilter;
    using ::ServiceModel::HMResource;
    using ::ServiceModel::NodeAggregatedHealthState;
    using ::ServiceModel::NodeEntityHealthInformation;
    using ::ServiceModel::NodeHealth;
    using ::ServiceModel::NodeHealthEvaluation;
    using ::ServiceModel::NodeHealthQueryDescription;
    using ::ServiceModel::NodeHealthStateChunk;
    using ::ServiceModel::NodeHealthStateChunkList;
    using ::ServiceModel::NodeHealthStateFilter;
    using ::ServiceModel::NodeHealthStateFilterList;
    using ::ServiceModel::NodeHealthStateFilterListWrapper;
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
    using ::ServiceModel::PublicApiHelper;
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
    namespace EntityKind
    {
        using ::Management::HealthManager::EntityKind::Enum;
        using enum ::Management::HealthManager::EntityKind::Enum;
        using ::Management::HealthManager::EntityKind::EnumFromString;
        using ::Management::HealthManager::EntityKind::EnumToString;
        using ::Management::HealthManager::EntityKind::FromPublicApi;
        using ::Management::HealthManager::EntityKind::ToPublicApi;
        using ::Management::HealthManager::EntityKind::Trace;
        using ::Management::HealthManager::EntityKind::WriteToTextWriter;
    }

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
