module;

#include "Management/ClusterManager/RolloutTypes.h"

export module opensf.clustermanager.rollout;
import std;

// Parse delayed template bodies here before Clang serializes them.
using namespace Common;
template void Common::StringUtility::TrimLeading(std::wstring &, std::wstring const &);
template Common::ErrorCode Store::StoreTransaction::ReadPrefix(
    std::wstring const &, std::wstring const &,
    std::vector<Management::ClusterManager::StoreDataServicePackage> &) const;
template std::function<void()>::function(Common::ThreadpoolCallback const &);
template void std::function<void()>::operator()() const;

export namespace Common
{
    using ::Common::AcquireExclusiveLock;
    using ::Common::ByteBuffer;
    using ::Common::ComponentRoot;
    using ::Common::DateTime;
    using ::Common::ErrorCode;
    using ::Common::FabricVersion;
    using ::Common::NamingUri;
    using ::Common::StringLiteral;
    using ::Common::TimeSpan;
}

export namespace Store
{
    using ::Store::ReplicaActivityId;
    using ::Store::StoreTransaction;
}

export namespace Naming
{
    using ::Naming::PartitionedServiceDescriptor;
}

export namespace Reliability
{
    using ::Reliability::ApplicationCapacityDescription;
    using ::Reliability::UpgradeDomainProgress;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationHealthPolicy;
    using ::ServiceModel::ApplicationQueryResult;
    using ::ServiceModel::HealthEvaluation;
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::ServiceQueryResult;
    using ::ServiceModel::ServiceTypeDescription;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::SingleInstanceDeploymentQueryResult;
    namespace ModelV2 { using ::ServiceModel::ModelV2::ApplicationDescription; }
}

export namespace Management
{
    using ::Management::ManagementConfig;
    namespace HealthManager { using ::Management::HealthManager::ClusterUpgradeStateSnapshot; }
}

export namespace Management::ClusterManager
{
    using ::Management::ClusterManager::ApplicationContext;
    using ::Management::ClusterManager::ApplicationTypeContext;
    using ::Management::ClusterManager::ApplicationUpdateContext;
    using ::Management::ClusterManager::ApplicationUpgradeContext;
    using ::Management::ClusterManager::ApplicationUpgradeDescription;
    using ::Management::ClusterManager::ApplicationUpgradeUpdateDescription;
    using ::Management::ClusterManager::ClientRequestSPtr;
    using ::Management::ClusterManager::ComposeDeploymentUpgradeContext;
    using ::Management::ClusterManager::Constants;
    using ::Management::ClusterManager::DeletableRolloutContext;
    using ::Management::ClusterManager::FabricProvisionContext;
    using ::Management::ClusterManager::FabricUpgradeContext;
    using ::Management::ClusterManager::FabricUpgradeDescription;
    using ::Management::ClusterManager::FabricUpgradeUpdateDescription;
    using ::Management::ClusterManager::GoalStateApplicationUpgradeContext;
    using ::Management::ClusterManager::InfrastructureTaskContext;
    using ::Management::ClusterManager::InfrastructureTaskDescription;
    using ::Management::ClusterManager::RolloutContext;
    using ::Management::ClusterManager::ServiceContext;
    using ::Management::ClusterManager::ServiceModelApplicationId;
    using ::Management::ClusterManager::ServiceModelPackageName;
    using ::Management::ClusterManager::ServiceModelServiceManifestDescription;
    using ::Management::ClusterManager::ServiceModelServiceName;
    using ::Management::ClusterManager::ServiceModelServiceNameEx;
    using ::Management::ClusterManager::ServiceModelTypeName;
    using ::Management::ClusterManager::ServiceModelVersion;
    using ::Management::ClusterManager::SingleInstanceDeploymentContext;
    using ::Management::ClusterManager::SingleInstanceDeploymentUpgradeContext;
    using ::Management::ClusterManager::StoreDataApplicationIdMap;
    using ::Management::ClusterManager::StoreDataApplicationManifest;
    using ::Management::ClusterManager::StoreDataClusterUpgradeStateSnapshot;
    using ::Management::ClusterManager::StoreDataComposeDeploymentInstance;
    using ::Management::ClusterManager::StoreDataGlobalInstanceCounter;
    using ::Management::ClusterManager::StoreDataServiceManifest;
    using ::Management::ClusterManager::StoreDataServicePackage;
    using ::Management::ClusterManager::StoreDataServiceTemplate;
    using ::Management::ClusterManager::StoreDataSingleInstanceApplicationInstance;
    using ::Management::ClusterManager::StoreDataSingleInstanceDeploymentCounter;
    using ::Management::ClusterManager::StoreDataVerifiedFabricUpgradeDomains;
    using ::Management::ClusterManager::StoreDataVerifiedUpgradeDomains;
    using ::Management::ClusterManager::StoreDataVolume;
    using ::Management::ClusterManager::TargetServicePackage;
    using ::Management::ClusterManager::TaskInstance;
    using ::Management::ClusterManager::VolumeDescriptionSPtr;
}
