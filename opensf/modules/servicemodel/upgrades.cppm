module;

#include "../common/AsyncCallback.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/NamingUri.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"
#include "ServiceModel/Constants.h"
#include "Common/ByteBuffer.h"
#include "Common/CommonConfig.h"
#include "Common/FabricVersion.h"
#include "Common/FormatHandler.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "Common/XmlWriter.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/VolumeTypeMacros.h"
#include "ServiceModel/HealthEvaluationTypes.h"
#include "ServiceModel/ServicePackageActivationContext.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/ServiceTypeIdentifier.h"
#include "ServiceModel/federation/NodeId.h"
#include "ServiceModel/reliability/failover/ApplicationMetricDescription.h"
#include "ServiceModel/reliability/failover/ApplicationCapacityDescription.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheckKind.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheck.h"
#include "ServiceModel/reliability/failover/UpgradeProgress.h"
#include "ServiceModel/UpgradeType.h"
#include "ServiceModel/FabricUpgradeSpecification.h"
#include "ServiceModel/RollingUpgradeMode.h"
#include "ServiceModel/ServicePackageResourceGovernanceDescription.h"
#include "ServiceModel/CodePackageContainersImagesDescription.h"
#include "ServiceModel/ServiceTypeHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicy.h"
#include "ServiceModel/ClusterHealthPolicy.h"
#include "ServiceModel/ApplicationHealthPolicyMap.h"
#include "ServiceModel/ClusterUpgradeHealthPolicy.h"
#include "ServiceModel/ServicePackageUpgradeSpecification.h"
#include "ServiceModel/ServiceTypeRemovalSpecification.h"
#include "ServiceModel/ApplicationUpgradeSpecification.h"
#include "ServiceModel/ApplicationDescriptionWrapper.h"
#include "ServiceModel/ApplicationUpdateDescriptionWrapper.h"
#include "ServiceModel/MonitoredUpgradeFailureAction.h"
#include "ServiceModel/UpgradeHelper.h"
#include "ServiceModel/RollingUpgradeUpdateDescription.h"
#include "ServiceModel/RollingUpgradeMonitoringPolicy.h"
#include "ServiceModel/ApplicationUpgradeDescriptionWrapper.h"
#include "ServiceModel/FabricUpgradeDescriptionWrapper.h"
#include "ServiceModel/SingleInstanceDeploymentUpgradeState.h"
#include "ServiceModel/SingleInstanceDeploymentUpgradeDescription.h"
#include "ServiceModel/ComposeDeploymentUpgradeDescription.h"
#include "ServiceModel/ComposeDeploymentUpgradeState.h"
#include "ServiceModel/ServiceGroupFromTemplateDescription.h"
#include "ServiceModel/ServiceFromTemplateDescription.h"
#include "ServiceModel/DeleteServiceDescription.h"
#include "ServiceModel/management/clustermanager/ClusterManagerTypes.h"
#include "ServiceModel/ComposeDeploymentUpgradeProgress.h"
#include "ServiceModel/ContainerGroupDeploymentUtility.h"

export module opensf.servicemodel.upgrades;

// Parse the delayed formatting overloads before importers instantiate them.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, ServiceModel::ApplicationUpgradeSpecification const &) const;

export namespace Common
{
    using ::Common::ByteBuffer;
    using ::Common::DateTime;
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
