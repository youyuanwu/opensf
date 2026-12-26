module;

#include "../common/AsyncCallback.h"
#include "ServiceModel/QueryResultTypes.h"

export module opensf.servicemodel.queryresults;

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
