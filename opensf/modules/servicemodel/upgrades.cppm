module;

#include "../common/AsyncCallback.h"
#include "ServiceModel/UpgradeTypes.h"

export module opensf.servicemodel.upgrades;

// Parse the delayed templates used by version parsing and environment round trips.
template void Common::StringUtility::Split(
    std::wstring const &, std::vector<std::wstring> &, std::wstring const &, bool);
template std::wstring & Common::EnvironmentMap::operator[](std::wstring const &);
template Common::EnvironmentMap::const_iterator Common::EnvironmentMap::find(std::wstring const &) const;
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, ServiceModel::ApplicationUpgradeSpecification const &) const;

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
    using ::byte;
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
