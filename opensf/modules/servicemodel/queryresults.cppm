module;

#include "../common/AsyncCallback.h"
#include "ServiceModel/QueryResultTypes.h"
#include "ServiceModel/ApplicationStatus.h"
#include "ServiceModel/ApplicationTypeStatus.h"
#include "ServiceModel/ComposeDeploymentStatus.h"
#include "ServiceModel/DeploymentStatus.h"
#include "ServiceModel/EntryPointStatus.h"
#include "ServiceModel/HostIsolationMode.h"
#include "ServiceModel/HostType.h"
#include "ServiceModel/SingleInstanceDeploymentStatus.h"

export module opensf.servicemodel.queryresults;
import std;

using NodeResultMap = std::map<Federation::NodeId, ServiceModel::NodeQueryResult>;
template std::pair<NodeResultMap::iterator, bool> NodeResultMap::insert(
    std::pair<Federation::NodeId &&, ServiceModel::NodeQueryResult &&> &&);
template NodeResultMap::const_iterator NodeResultMap::find(Federation::NodeId const &) const;
template Serialization::Status FabricSerializationHelper::Write(std::unique_ptr<ServiceModel::NodeQueryResult> &);
template Serialization::Status FabricSerializationHelper::Read(
    std::unique_ptr<ServiceModel::NodeQueryResult> &, Serialization::FabricActivatorFunction);

// Parse the delayed formatting overloads before importers instantiate them.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, ServiceModel::ServiceQueryResult const &) const;

export namespace Common
{
    using ::Common::DateTime;
    using ::Common::Guid;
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
    using ::ServiceModel::CServiceGroupMemberDescription;
    using ::ServiceModel::ApplicationNameQueryResult;
    using ::ServiceModel::ApplicationQueryResult;
    using ::ServiceModel::ApplicationTypeQueryResult;
    using ::ServiceModel::ApplicationTypeQueryContinuationToken;
    using ::ServiceModel::CodePackageEntryPoint;
    using ::ServiceModel::CodePackageEntryPointStatistics;
    using ::ServiceModel::ComposeDeploymentStatusQueryResult;
    using ::ServiceModel::Constants;
    using ::ServiceModel::DeployServicePackageToNodeMessage;
    using ::ServiceModel::DeployedApplicationQueryResult;
    using ::ServiceModel::DeployedCodePackageQueryResult;
    using ::ServiceModel::DeployedServiceManifestQueryResult;
    using ::ServiceModel::DeployedServiceReplicaDetailQueryResult;
    using ::ServiceModel::DeployedServiceReplicaQueryResult;
    using ::ServiceModel::DeployedServiceReplicaQueryResultSPtr;
    using ::ServiceModel::DeployedServiceTypeQueryResult;
    using ::ServiceModel::InfrastructureTaskQueryResult;
    using ::ServiceModel::InternalDeletedApplicationsQueryObject;
    using ::ServiceModel::InternalProvisionedApplicationTypeQueryResult;
    using ::ServiceModel::LoadMetricReport;
    using ::ServiceModel::NodeDeactivationQueryResult;
    using ::ServiceModel::NodeDeactivationTask;
    using ::ServiceModel::NodeDeactivationTaskId;
    using ::ServiceModel::NodeQueryResult;
    using ::ServiceModel::PackageSharingPolicyList;
    using ::ServiceModel::PackageSharingPolicyQueryObject;
    using ::ServiceModel::PagingStatus;
    using ::ServiceModel::PagingStatusUPtr;
    using ::ServiceModel::ProvisionedFabricCodeVersionQueryResultItem;
    using ::ServiceModel::ProvisionedFabricConfigVersionQueryResultItem;
    using ::ServiceModel::QueryMetadataQueryResult;
    using ::ServiceModel::ReconfigurationInformation;
    using ::ServiceModel::ReplicaInfoResult;
    using ::ServiceModel::ReplicaStatusQueryResultSPtr;
    using ::ServiceModel::ReplicasByServiceQueryResult;
    using ::ServiceModel::ReplicatorStatusQueryResultSPtr;
    using ::ServiceModel::ServiceGroupMemberQueryResult;
    using ::ServiceModel::ServiceGroupMemberTypeQueryResult;
    using ::ServiceModel::ServiceGroupTypeMemberDescription;
    using ::ServiceModel::ServiceNameQueryResult;
    using ::ServiceModel::ServicePartitionInformation;
    using ::ServiceModel::ServicePartitionQueryResult;
    using ::ServiceModel::ServiceQueryResult;
    using ::ServiceModel::ServiceReplicaQueryResult;
    using ::ServiceModel::ServiceTypeDescription;
    using ::ServiceModel::ServiceTypeQueryResult;
    using ::ServiceModel::SingleInstanceDeploymentQueryResult;
    using ::ServiceModel::TestCommandListQueryResult;
}

export namespace ServiceModel::WeightType
{
    using ::ServiceModel::WeightType::EnumFromString;
    using ::ServiceModel::WeightType::EnumToString;
}

export namespace Reliability
{
    using ::Reliability::Epoch;
    using ::Reliability::SafetyCheck;
    using ::Reliability::SafetyCheckWrapper;
}

export namespace Management::ClusterManager
{
    using ::Management::ClusterManager::InfrastructureTaskDescription;
    using ::Management::ClusterManager::NodeTaskDescription;
    using ::Management::ClusterManager::TaskInstance;
}

export namespace Naming
{
    using ::Naming::PartitionInfo;
    using ::Naming::PartitionKey;
}

export namespace ServiceModel::ApplicationStatus
{
    using ::ServiceModel::ApplicationStatus::Enum;
    using enum ::ServiceModel::ApplicationStatus::Enum;
    using ::ServiceModel::ApplicationStatus::EnumFromString;
    using ::ServiceModel::ApplicationStatus::EnumToString;
    using ::ServiceModel::ApplicationStatus::ToString;
    using ::ServiceModel::ApplicationStatus::WriteToTextWriter;
    using ::ServiceModel::ApplicationStatus::ConvertToPublicApplicationStatus;
    using ::ServiceModel::ApplicationStatus::ConvertToServiceModelApplicationStatus;
}

export namespace ServiceModel::ApplicationTypeStatus
{
    using ::ServiceModel::ApplicationTypeStatus::Enum;
    using enum ::ServiceModel::ApplicationTypeStatus::Enum;
    using ::ServiceModel::ApplicationTypeStatus::EnumFromString;
    using ::ServiceModel::ApplicationTypeStatus::EnumToString;
    using ::ServiceModel::ApplicationTypeStatus::ToString;
    using ::ServiceModel::ApplicationTypeStatus::WriteToTextWriter;
    using ::ServiceModel::ApplicationTypeStatus::ToPublicApi;
    using ::ServiceModel::ApplicationTypeStatus::FromPublicApi;
}

export namespace ServiceModel::ComposeDeploymentStatus
{
    using ::ServiceModel::ComposeDeploymentStatus::Enum;
    using enum ::ServiceModel::ComposeDeploymentStatus::Enum;
    using ::ServiceModel::ComposeDeploymentStatus::EnumFromString;
    using ::ServiceModel::ComposeDeploymentStatus::EnumToString;
    using ::ServiceModel::ComposeDeploymentStatus::ToPublicApi;
    using ::ServiceModel::ComposeDeploymentStatus::FromPublicApi;
    using ::ServiceModel::ComposeDeploymentStatus::ToString;
    using ::ServiceModel::ComposeDeploymentStatus::WriteToTextWriter;
}

export namespace ServiceModel::DeploymentStatus
{
    using ::ServiceModel::DeploymentStatus::Enum;
    using enum ::ServiceModel::DeploymentStatus::Enum;
    using ::ServiceModel::DeploymentStatus::EnumFromString;
    using ::ServiceModel::DeploymentStatus::EnumToString;
    using ::ServiceModel::DeploymentStatus::ToString;
    using ::ServiceModel::DeploymentStatus::WriteToTextWriter;
    using ::ServiceModel::DeploymentStatus::ToPublicApi;
    using ::ServiceModel::DeploymentStatus::FromPublicApi;
}

export namespace ServiceModel::EntryPointStatus
{
    using ::ServiceModel::EntryPointStatus::Enum;
    using enum ::ServiceModel::EntryPointStatus::Enum;
    using ::ServiceModel::EntryPointStatus::EnumFromString;
    using ::ServiceModel::EntryPointStatus::EnumToString;
    using ::ServiceModel::EntryPointStatus::ToString;
    using ::ServiceModel::EntryPointStatus::WriteToTextWriter;
    using ::ServiceModel::EntryPointStatus::ToPublicApi;
    using ::ServiceModel::EntryPointStatus::FromPublicApi;
}

export namespace ServiceModel::HostIsolationMode
{
    using ::ServiceModel::HostIsolationMode::Enum;
    using enum ::ServiceModel::HostIsolationMode::Enum;
    using ::ServiceModel::HostIsolationMode::EnumFromString;
    using ::ServiceModel::HostIsolationMode::EnumToString;
    using ::ServiceModel::HostIsolationMode::WriteToTextWriter;
    using ::ServiceModel::HostIsolationMode::ToPublicApi;
    using ::ServiceModel::HostIsolationMode::FromPublicApi;
    using ::ServiceModel::HostIsolationMode::FromContainerIsolationMode;
    using ::ServiceModel::HostIsolationMode::Trace;
}

export namespace ServiceModel::HostType
{
    using ::ServiceModel::HostType::Enum;
    using enum ::ServiceModel::HostType::Enum;
    using ::ServiceModel::HostType::EnumFromString;
    using ::ServiceModel::HostType::EnumToString;
    using ::ServiceModel::HostType::WriteToTextWriter;
    using ::ServiceModel::HostType::ToPublicApi;
    using ::ServiceModel::HostType::FromPublicApi;
    using ::ServiceModel::HostType::FromEntryPointType;
    using ::ServiceModel::HostType::Trace;
}

export namespace ServiceModel::SingleInstanceDeploymentStatus
{
    using ::ServiceModel::SingleInstanceDeploymentStatus::Enum;
    using enum ::ServiceModel::SingleInstanceDeploymentStatus::Enum;
    using ::ServiceModel::SingleInstanceDeploymentStatus::EnumFromString;
    using ::ServiceModel::SingleInstanceDeploymentStatus::EnumToString;
    using ::ServiceModel::SingleInstanceDeploymentStatus::WriteToTextWriter;
}
