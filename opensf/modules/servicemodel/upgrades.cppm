module;

#include "Serialization.h"

#include "Common/Path.h"
#include "../common/AsyncCallback.h"
#include "ServiceModel/UpgradeTypes.h"
#include "ServiceModel/ComposeDeploymentUpgradeState.h"
#include "ServiceModel/MonitoredUpgradeFailureAction.h"
#include "ServiceModel/RollingUpgradeMode.h"
#include "ServiceModel/UpgradeType.h"
#include "ServiceModel/management/clustermanager/ApplicationDefinitionKind.h"
#include "ServiceModel/management/clustermanager/ApplicationPackageCleanupPolicy.h"
#include "ServiceModel/management/clustermanager/ApplicationTypeDefinitionKind.h"
#include "ServiceModel/management/clustermanager/ApplicationUpgradeState.h"
#include "ServiceModel/management/clustermanager/FabricUpgradeState.h"
#include "ServiceModel/management/clustermanager/InfrastructureTaskState.h"
#include "ServiceModel/management/clustermanager/NodeTask.h"
#include "ServiceModel/management/clustermanager/UpgradeFailureReason.h"
#include "ServiceModel/management/clustermanager/VolumeProvider.h"

export module opensf.servicemodel.upgrades;
import std;

template Serialization::Status FabricSerializationHelper::Write(
    std::unique_ptr<ServiceModel::ComposeDeploymentUpgradeProgress> &);
template Serialization::Status FabricSerializationHelper::Read(
    std::unique_ptr<ServiceModel::ComposeDeploymentUpgradeProgress> &, Serialization::FabricActivatorFunction);

// Parse the delayed templates used by version parsing and environment round trips.
template void Common::StringUtility::Split(
    std::wstring const &, std::vector<std::wstring> &, std::wstring const &, bool);
template std::wstring & Common::EnvironmentMap::operator[](std::wstring const &);
template Common::EnvironmentMap::const_iterator Common::EnvironmentMap::find(std::wstring const &) const;
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, ServiceModel::ApplicationUpgradeSpecification const &) const;

export namespace ServiceModel::ServicePackageActivationMode
{
    using ::ServiceModel::ServicePackageActivationMode::EnumFromString;
    using ::ServiceModel::ServicePackageActivationMode::EnumToString;
}

export namespace Common
{
    using ::Common::ByteBuffer;
    using ::Common::DateTime;
    using ::Common::EnvironmentMap;
    using ::Common::FabricCodeVersion;
    using ::Common::FabricConfigVersion;
    using ::Common::FabricVersion;
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::Path;
    using ::Common::TimeSpan;
    using ::Common::Uri;
}

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace Reliability
{
    using ::Reliability::ApplicationCapacityDescription;
    using ::Reliability::ApplicationMetricDescription;
    using ::Reliability::NodeUpgradeProgress;
    using ::Reliability::UpgradeDomainProgress;
}

export namespace ServiceModel
{
    using ::ServiceModel::ServicePackageVersion;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::ApplicationDescriptionWrapper;
    using ::ServiceModel::ApplicationHealthPolicy;
    using ::ServiceModel::ApplicationHealthPolicyMap;
    using ::ServiceModel::ApplicationHealthPolicyMapSPtr;
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::ApplicationUpdateDescriptionWrapper;
    using ::ServiceModel::ApplicationUpgradeDescriptionWrapper;
    using ::ServiceModel::ApplicationUpgradeSpecification;
    using ::ServiceModel::ApplicationVersion;
    using ::ServiceModel::ClusterHealthPolicy;
    using ::ServiceModel::ClusterUpgradeHealthPolicy;
    using ::ServiceModel::ClusterUpgradeHealthPolicySPtr;
    using ::ServiceModel::CodePackageContainersImagesMap;
    using ::ServiceModel::ComposeDeploymentUpgradeDescription;
    using ::ServiceModel::ComposeDeploymentUpgradeProgress;
    using ::ServiceModel::Constants;
    using ::ServiceModel::ContainerGroupDeploymentUtility;
    using ::ServiceModel::FabricUpgradeDescriptionWrapper;
    using ::ServiceModel::FabricUpgradeSpecification;
    using ::ServiceModel::HealthEvaluation;
    using ::ServiceModel::RollingUpgradeMonitoringPolicy;
    using ::ServiceModel::RollingUpgradeUpdateDescription;
    using ::ServiceModel::RollingUpgradeUpdateDescriptionSPtr;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::ServiceFromTemplateDescription;
    using ::ServiceModel::ServiceGroupFromTemplateDescription;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::ServicePackageResourceGovernanceMap;
    using ::ServiceModel::ServicePackageUpgradeSpecification;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceTypeRemovalSpecification;
    using ::ServiceModel::SingleInstanceDeploymentUpgradeDescription;
    using ::ServiceModel::UpgradeHelper;
}

export namespace Management::ClusterManager
{
    using ::Management::ClusterManager::DeleteServiceMessageBody;
    using ::Management::ClusterManager::ReportUpgradeHealthMessageBody;
    using ::Management::ClusterManager::ApplicationUpgradeDescription;
    using ::Management::ClusterManager::ApplicationUpgradeStatusDescription;
    using ::Management::ClusterManager::ApplicationUpgradeUpdateDescription;
    using ::Management::ClusterManager::ClusterManifestQueryDescription;
    using ::Management::ClusterManager::CommonUpgradeContextData;
    using ::Management::ClusterManager::ExternalStoreProvisionApplicationTypeDescription;
    using ::Management::ClusterManager::FabricUpgradeDescription;
    using ::Management::ClusterManager::FabricUpgradeStatusDescription;
    using ::Management::ClusterManager::FabricUpgradeUpdateDescription;
    using ::Management::ClusterManager::ImageStoreProvisionApplicationTypeDescription;
    using ::Management::ClusterManager::InfrastructureTaskDescription;
    using ::Management::ClusterManager::ModifyUpgradeHelper;
    using ::Management::ClusterManager::NodeTaskDescription;
    using ::Management::ClusterManager::ProvisionApplicationTypeDescription;
    using ::Management::ClusterManager::ProvisionApplicationTypeDescriptionBase;
    using ::Management::ClusterManager::ProvisionApplicationTypeDescriptionBaseSPtr;
    using ::Management::ClusterManager::ProvisionApplicationTypeSerializationTypeActivator;
    using ::Management::ClusterManager::TaskInstance;
    using ::Management::ClusterManager::UnprovisionApplicationTypeDescription;
    using ::Management::ClusterManager::VolumeDescription;
    using ::Management::ClusterManager::VolumeDescriptionAzureFile;
    using ::Management::ClusterManager::VolumeDescriptionSPtr;
    using ::Management::ClusterManager::VolumeDescriptionVolumeDisk;
    using ::Management::ClusterManager::VolumeDescriptionVolumeDiskBase;
}

export namespace Reliability::NodeUpgradePhase
{
    using ::Reliability::NodeUpgradePhase::EnumFromString;
    using ::Reliability::NodeUpgradePhase::EnumToString;
}

export namespace ServiceModel::ComposeDeploymentUpgradeState
{
    using ::ServiceModel::ComposeDeploymentUpgradeState::Enum;
    using ::ServiceModel::ComposeDeploymentUpgradeState::WriteToTextWriter;
}

export namespace ServiceModel::MonitoredUpgradeFailureAction
{
    using ::ServiceModel::MonitoredUpgradeFailureAction::Enum;
    using enum ::ServiceModel::MonitoredUpgradeFailureAction::Enum;
    using ::ServiceModel::MonitoredUpgradeFailureAction::EnumFromString;
    using ::ServiceModel::MonitoredUpgradeFailureAction::EnumToString;
    using ::ServiceModel::MonitoredUpgradeFailureAction::WriteToTextWriter;
    using ::ServiceModel::MonitoredUpgradeFailureAction::FromPublicApi;
    using ::ServiceModel::MonitoredUpgradeFailureAction::ToPublicApi;
    using ::ServiceModel::MonitoredUpgradeFailureAction::Trace;
}

export namespace ServiceModel::RollingUpgradeMode
{
    using ::ServiceModel::RollingUpgradeMode::Enum;
    using enum ::ServiceModel::RollingUpgradeMode::Enum;
    using ::ServiceModel::RollingUpgradeMode::EnumFromString;
    using ::ServiceModel::RollingUpgradeMode::EnumToString;
    using ::ServiceModel::RollingUpgradeMode::WriteToTextWriter;
    using ::ServiceModel::RollingUpgradeMode::FromPublicApi;
    using ::ServiceModel::RollingUpgradeMode::ToPublicApi;
    using ::ServiceModel::RollingUpgradeMode::Trace;
}

export namespace ServiceModel::UpgradeType
{
    using ::ServiceModel::UpgradeType::Enum;
    using enum ::ServiceModel::UpgradeType::Enum;
    using ::ServiceModel::UpgradeType::EnumFromString;
    using ::ServiceModel::UpgradeType::EnumToString;
    using ::ServiceModel::UpgradeType::WriteToTextWriter;
    using ::ServiceModel::UpgradeType::Trace;
}

export namespace Management::ClusterManager::ApplicationDefinitionKind
{
    using ::Management::ClusterManager::ApplicationDefinitionKind::Enum;
    using ::Management::ClusterManager::ApplicationDefinitionKind::WriteToTextWriter;
    using ::Management::ClusterManager::ApplicationDefinitionKind::IsMatch;
    using ::Management::ClusterManager::ApplicationDefinitionKind::ToPublicApi;
    using ::Management::ClusterManager::ApplicationDefinitionKind::FromPublicApi;
    using ::Management::ClusterManager::ApplicationDefinitionKind::Trace;
}

export namespace Management::ClusterManager::ApplicationPackageCleanupPolicy
{
    using ::Management::ClusterManager::ApplicationPackageCleanupPolicy::Enum;
    using enum ::Management::ClusterManager::ApplicationPackageCleanupPolicy::Enum;
    using ::Management::ClusterManager::ApplicationPackageCleanupPolicy::EnumFromString;
    using ::Management::ClusterManager::ApplicationPackageCleanupPolicy::EnumToString;
    using ::Management::ClusterManager::ApplicationPackageCleanupPolicy::ToPublicApi;
    using ::Management::ClusterManager::ApplicationPackageCleanupPolicy::FromPublicApi;
    using ::Management::ClusterManager::ApplicationPackageCleanupPolicy::WriteToTextWriter;
    using ::Management::ClusterManager::ApplicationPackageCleanupPolicy::Trace;
}

export namespace Management::ClusterManager::ApplicationTypeDefinitionKind
{
    using ::Management::ClusterManager::ApplicationTypeDefinitionKind::Enum;
    using ::Management::ClusterManager::ApplicationTypeDefinitionKind::WriteToTextWriter;
    using ::Management::ClusterManager::ApplicationTypeDefinitionKind::IsMatch;
    using ::Management::ClusterManager::ApplicationTypeDefinitionKind::ToPublicApi;
    using ::Management::ClusterManager::ApplicationTypeDefinitionKind::FromPublicApi;
}

export namespace Management::ClusterManager::ApplicationUpgradeState
{
    using ::Management::ClusterManager::ApplicationUpgradeState::Enum;
    using enum ::Management::ClusterManager::ApplicationUpgradeState::Enum;
    using ::Management::ClusterManager::ApplicationUpgradeState::WriteToTextWriter;
    using ::Management::ClusterManager::ApplicationUpgradeState::Trace;
}

export namespace Management::ClusterManager::FabricUpgradeState
{
    using ::Management::ClusterManager::FabricUpgradeState::Enum;
    using enum ::Management::ClusterManager::FabricUpgradeState::Enum;
    using ::Management::ClusterManager::FabricUpgradeState::WriteToTextWriter;
    using ::Management::ClusterManager::FabricUpgradeState::Trace;
}

export namespace Management::ClusterManager::InfrastructureTaskState
{
    using ::Management::ClusterManager::InfrastructureTaskState::Enum;
    using enum ::Management::ClusterManager::InfrastructureTaskState::Enum;
    using ::Management::ClusterManager::InfrastructureTaskState::WriteToTextWriter;
    using ::Management::ClusterManager::InfrastructureTaskState::FromPublicApi;
    using ::Management::ClusterManager::InfrastructureTaskState::ToPublicApi;
    using ::Management::ClusterManager::InfrastructureTaskState::Trace;
}

export namespace Management::ClusterManager::NodeTask
{
    using ::Management::ClusterManager::NodeTask::Enum;
    using enum ::Management::ClusterManager::NodeTask::Enum;
    using ::Management::ClusterManager::NodeTask::WriteToTextWriter;
    using ::Management::ClusterManager::NodeTask::FromPublicApi;
    using ::Management::ClusterManager::NodeTask::ToPublicApi;
    using ::Management::ClusterManager::NodeTask::Trace;
}

export namespace Management::ClusterManager::UpgradeFailureReason
{
    using ::Management::ClusterManager::UpgradeFailureReason::Enum;
    using enum ::Management::ClusterManager::UpgradeFailureReason::Enum;
    using ::Management::ClusterManager::UpgradeFailureReason::WriteToTextWriter;
    using ::Management::ClusterManager::UpgradeFailureReason::FromPublicApi;
    using ::Management::ClusterManager::UpgradeFailureReason::ToPublicApi;
    using ::Management::ClusterManager::UpgradeFailureReason::Trace;
}

export namespace Management::ClusterManager::VolumeProvider
{
    using ::Management::ClusterManager::VolumeProvider::Enum;
    using enum ::Management::ClusterManager::VolumeProvider::Enum;
    using ::Management::ClusterManager::VolumeProvider::EnumFromString;
    using ::Management::ClusterManager::VolumeProvider::EnumToString;
    using ::Management::ClusterManager::VolumeProvider::WriteToTextWriter;
}
