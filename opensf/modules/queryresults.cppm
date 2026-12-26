module;

#include "Common/EnumJsonSerializer.h"
#include "Common/FabricSerializer.h"
#include "Common/TraceEventContext.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/NamingUri.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"
#include "ServiceModel/Constants.h"
#include "Common/CommonConfig.h"
#include "Common/FormatHandler.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "Common/XmlWriter.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/QueryResultMacroDefinitions.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/federation/NodeId.h"
#include "ServiceModel/ServicePackageActivationContext.h"
#include "ServiceModel/ApplicationStatus.h"
#include "ServiceModel/ApplicationTypeStatus.h"
#include "ServiceModel/ComposeDeploymentStatus.h"
#include "ServiceModel/SingleInstanceDeploymentStatus.h"
#include "ServiceModel/DeploymentStatus.h"
#include "ServiceModel/EntryPointStatus.h"
#include "ServiceModel/HostType.h"
#include "ServiceModel/HostIsolationMode.h"
#include "ServiceModel/reliability/failover/SafetyCheckKind.h"
#include "ServiceModel/reliability/failover/SafetyCheck.h"
#include "ServiceModel/reliability/failover/Epoch.h"
#include "ServiceModel/management/clustermanager/ApplicationDefinitionKind.h"
#include "ServiceModel/management/clustermanager/ApplicationTypeDefinitionKind.h"
#include "ServiceModel/management/clustermanager/NodeTask.h"
#include "ServiceModel/management/clustermanager/NodeTaskDescription.h"
#include "ServiceModel/management/clustermanager/TaskInstance.h"
#include "ServiceModel/management/clustermanager/InfrastructureTaskDescription.h"
#include "ServiceModel/management/clustermanager/InfrastructureTaskState.h"
#include "ServiceModel/PartitionSchemeDescription.h"
#include "ServiceModel/PartitionDescription.h"
#include "ServiceModel/naming/partitionkey.h"
#include "ServiceModel/naming/PartitionInfo.h"
#include "ServiceModel/WeightType.h"
#include "ServiceModel/ServiceLoadMetricDescription.h"
#include "ServiceModel/ServicePlacementPolicyDescription.h"
#include "ServiceModel/DescriptionExtension.h"
#include "ServiceModel/ServiceTypeDescription.h"
#include "ServiceModel/ServiceGroupMemberDescription.h"
#include "ServiceModel/ServiceGroup.Serialization.h"
#include "ServiceModel/ServiceGroupTypeDescription.h"
#include "ServiceModel/ApplicationQueryResult.h"
#include "ServiceModel/ApplicationTypeQueryResult.h"
#include "ServiceModel/ApplicationTypeQueryContinuationToken.h"
#include "ServiceModel/ComposeDeploymentStatusQueryResult.h"
#include "ServiceModel/NodeDeactivationQueryResult.h"
#include "ServiceModel/NodeQueryResult.h"
#include "ServiceModel/ServiceQueryResult.h"
#include "ServiceModel/ServicePartitionInformation.h"
#include "ServiceModel/DeployedServiceManifestQueryResult.h"
#include "ServiceModel/TestCommandListQueryResult.h"
#include "ServiceModel/ServiceReplicaQueryResult.h"
#include "ServiceModel/ReplicasByServiceQueryResult.h"
#include "ServiceModel/ServicePartitionQueryResult.h"
#include "ServiceModel/QueryMetadataQueryResult.h"
#include "ServiceModel/ServiceTypeQueryResult.h"
#include "ServiceModel/ServiceGroupMemberTypeQueryResult.h"
#include "ServiceModel/DeployedApplicationQueryResult.h"
#include "ServiceModel/DeployedServiceTypeQueryResult.h"
#include "ServiceModel/ReconfigurationInformation.h"
#include "ServiceModel/DeployedServiceReplicaQueryResult.h"
#include "ServiceModel/CodePackageEntryPointStatistics.h"
#include "ServiceModel/CodePackageEntryPoint.h"
#include "ServiceModel/DeployedCodePackageQueryResult.h"
#include "ServiceModel/LoadMetricReport.h"
#include "ServiceModel/ReplicatorStatusQueryResult.h"
#include "ServiceModel/ReplicaStatusQueryResult.h"
#include "ServiceModel/DeployedServiceReplicaDetailQueryResult.h"
#include "ServiceModel/ProvisionedFabricCodeVersionQueryResultItem.h"
#include "ServiceModel/ProvisionedFabricConfigVersionQueryResultItem.h"
#include "ServiceModel/ServiceGroupMemberQueryResult.h"
#include "ServiceModel/ServiceNameQueryResult.h"
#include "ServiceModel/ApplicationNameQueryResult.h"
#include "ServiceModel/InternalDeletedApplicationsQueryObject.h"
#include "ServiceModel/InternalProvisionedApplicationTypeQueryResult.h"
#include "ServiceModel/ServicePackageSharingType.h"
#include "ServiceModel/PackageSharingPolicyQueryObject.h"
#include "ServiceModel/PackageSharingPolicyList.h"
#include "ServiceModel/DeployServicePackageToNodeMessage.h"
#include "ServiceModel/InfrastructureTaskQueryResult.h"
#include "ServiceModel/SingleInstanceDeploymentQueryResult.h"
#include "ServiceModel/PagingStatus.h"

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
