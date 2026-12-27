#pragma once

#include "ConnectionTypes.h"
#include "Common/FabricVersion.h"
#include "ServiceModel/HealthReportSendOptions.h"
#include "ServiceModel/management/FileStoreService/FileState.h"
#include "ServiceModel/management/RepairManager/RepairTaskState.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/ForwardDeclarations.h"
#include "api/definitions/QueryClientTypes.h"

namespace AccessControl
{
    class FabricAcl;
    class ResourceIdentifier;
}
namespace Management::CentralSecretService
{
    class GetSecretsDescription;
    class SecretReferencesDescription;
    class SecretsDescription;
}
namespace Management::ClusterManager
{
    class ApplicationUpgradeUpdateDescription;
    class ClusterManifestQueryDescription;
    class FabricUpgradeUpdateDescription;
    class InfrastructureTaskDescription;
    class ProvisionApplicationTypeDescription;
    class TaskInstance;
    class UnprovisionApplicationTypeDescription;
    class VolumeDescription;
    using VolumeDescriptionSPtr = std::shared_ptr<VolumeDescription>;
}
namespace Management::FaultAnalysisService
{
    class CancelTestCommandDescription;
    class GetChaosEventsDescription;
    class GetChaosReportDescription;
    class InvokeDataLossDescription;
    class InvokeQuorumLossDescription;
    class MovePrimaryDescriptionUsingNodeName;
    class MoveSecondaryDescriptionUsingNodeName;
    class RestartDeployedCodePackageDescriptionUsingNodeName;
    class RestartPartitionDescription;
    class SetChaosScheduleDescription;
    class StartChaosDescription;
    class StartNodeDescriptionUsingNodeName;
    class StartNodeTransitionDescription;
    class StopNodeDescriptionUsingNodeName;
}
namespace Management::FileStoreService
{
    class StoreFileInfo;
    class StoreFileVersion;
    class StoreFolderInfo;
    class UploadChunkContentDescription;
    class UploadSession;
}
namespace Management::ImageStore
{
    class IImageStore;
    using ImageStoreUPtr = std::unique_ptr<IImageStore>;
}
namespace Management::ResourceManager
{
    class Claim;
    class ResourceMetadata;
}
namespace Management::UpgradeOrchestrationService
{
    class StartUpgradeDescription;
}
namespace ServiceModel
{
    class ApplicationDescriptionWrapper;
    class ApplicationHealth;
    class ApplicationHealthQueryDescription;
    class ApplicationNetworkQueryDescription;
    class ApplicationNetworkQueryResult;
    class ApplicationUpdateDescriptionWrapper;
    class ApplicationUpgradeDescriptionWrapper;
    class Claim;
    class ClusterHealth;
    class ClusterHealthChunk;
    class ClusterHealthChunkQueryDescription;
    class ClusterHealthQueryDescription;
    class ComposeDeploymentStatusQueryDescription;
    class ComposeDeploymentStatusQueryResult;
    class ComposeDeploymentUpgradeDescription;
    class ComposeDeploymentUpgradeProgress;
    class ContainerInfoArgMap;
    class DeleteApplicationDescription;
    class DeleteNetworkDescription;
    class DeleteServiceDescription;
    class DeleteSingleInstanceDeploymentDescription;
    class DeployedApplicationHealth;
    class DeployedApplicationHealthQueryDescription;
    class DeployedNetworkCodePackageQueryDescription;
    class DeployedNetworkCodePackageQueryResult;
    class DeployedNetworkQueryDescription;
    class DeployedNetworkQueryResult;
    class DeployedServicePackageHealth;
    class DeployedServicePackageHealthQueryDescription;
    class FabricClientSettings;
    class FabricUpgradeDescriptionWrapper;
    class HealthReport;
    class NetworkApplicationQueryDescription;
    class NetworkApplicationQueryResult;
    class NetworkNodeQueryDescription;
    class NetworkNodeQueryResult;
    class NetworkQueryDescription;
    class NodeHealth;
    class NodeHealthQueryDescription;
    class PartitionHealth;
    class PartitionHealthQueryDescription;
    class PartitionedServiceDescWrapper;
    class ReplicaHealth;
    class ReplicaHealthQueryDescription;
    class ReplicaResourceQueryResult;
    class ReplicasResourceQueryDescription;
    class ServiceFromTemplateDescription;
    class ServiceGroupFromTemplateDescription;
    class ServiceHealth;
    class ServiceHealthQueryDescription;
    class ServicePackageVersion;
    class TestCommandListQueryResult;
    class TokenValidationServiceMetadata;
}
namespace ServiceModel::ModelV2
{
    class ApplicationDescription;
    class ApplicationDescriptionQueryResult;
    class ContainerServiceQueryResult;
    class GatewayResourceQueryDescription;
    class NetworkResourceDescription;
    class NetworkResourceDescriptionQueryResult;
    class VolumeQueryDescription;
    class VolumeQueryResult;
}
namespace SystemServices
{
    class SystemServiceLocation;
}

#include "api/definitions/IClientSettings.h"
#include "api/definitions/IServiceManagementClient.h"
#include "api/definitions/IApplicationManagementClient.h"
#include "api/definitions/IClusterManagementClient.h"
#include "api/definitions/IRepairManagementClient.h"
#include "api/definitions/IHealthClient.h"
#include "api/definitions/IPropertyManagementClient.h"
#include "api/definitions/IServiceGroupManagementClient.h"
#include "api/definitions/IInternalInfrastructureServiceClient.h"
#include "api/definitions/IImageStoreClient.h"
#include "api/definitions/IInfrastructureServiceClient.h"
#include "api/definitions/IFileStoreServiceClient.h"
#include "api/definitions/IInternalFileStoreServiceClient.h"
#include "api/definitions/ITestClient.h"
#include "api/definitions/IInternalTokenValidationServiceClient.h"
#include "api/definitions/IAccessControlClient.h"
#include "api/definitions/ITestManagementClient.h"
#include "api/definitions/ITestManagementClientInternal.h"
#include "api/definitions/IFaultManagementClient.h"
#include "api/definitions/IComposeManagementClient.h"
#include "api/definitions/ISecretStoreClient.h"
#include "api/definitions/IResourceManagerClient.h"
#include "api/definitions/IResourceManagementClient.h"
#include "api/definitions/INetworkManagementClient.h"
#include "api/definitions/IGatewayResourceManagerClient.h"
