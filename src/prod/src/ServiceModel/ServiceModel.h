// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
//
// External Header Files required by public ServiceModel header files
//
#include <string>

#include "Common/Common.h"

#define SECURITY_WIN32
#include <security.h>
#include <wincrypt.h>
#include <schannel.h>
#include <regex>

#include "FabricCommon.h"
#include "FabricRuntime.h"
#include "FabricRuntime_.h"
#include "FabricTypes_.h"
#include "FabricContainerActivatorService_.h"

#if defined(PLATFORM_UNIX)
// These namespaces use the RPC byte type, not C++17's std::byte.
namespace Naming { using ::byte; }
namespace Reliability { using ::byte; }
namespace ServiceModel { using ::byte; }
namespace Transport { using ::byte; }
#endif

#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/Constants.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/SystemServiceMessageBody.h"
#include "ServiceModel/SystemServiceReplyMessageBody.h"
#include "ServiceModel/VolumeTypeMacros.h"

//
// Federation Types.
//
#include "ServiceModel/federation/NodeId.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "ServiceModel/federation/NodeIdGenerator.h"

//
// Failover Types.
//
#include "ServiceModel/reliability/failover/NodeDeactivationIntent.h"
#include "ServiceModel/reliability/failover/NodeDeactivationStatus.h"
#include "ServiceModel/reliability/failover/SafetyCheckKind.h"
#include "ServiceModel/reliability/failover/SafetyCheck.h"
#include "ServiceModel/reliability/failover/NodeProgress.h"
#include "ServiceModel/reliability/failover/ApplicationMetricDescription.h"
#include "ServiceModel/reliability/failover/ApplicationCapacityDescription.h"
#include "ServiceModel/reliability/failover/ReconfigurationType.h"
#include "ServiceModel/reliability/failover/ReconfigurationResult.h"
#include "ServiceModel/reliability/failover/ServiceTypeUpdateKind.h"

//
// Store Types.
//
#include "ServiceModel/store/MigrationPhase.h"
#include "ServiceModel/store/MigrationState.h"
#include "ServiceModel/store/MigrationQueryResult.h"
#include "ServiceModel/store/ProviderKind.h"

//
// ServiceModel public header files
//

#include "ServiceModel/Priority.h"
#include "ServiceModel/ProgressUnitType.h"
#include "ServiceModel/ProgressUnit.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/ServiceModelMacros.h"
#include "ServiceModel/HMResource.h"
#include "ServiceModel/PublicApiHelper.h"
#include "ServiceModel/StringList.h"
#include "ServiceModel/AttributeList.h"
#include "ServiceModel/RolloutVersion.h"
#include "ServiceModel/ApplicationIdentifier.h"
#include "ServiceModel/ApplicationVersion.h"
#include "ServiceModel/VersionedApplicationIdentifier.h"
#include "ServiceModel/ServicePackageActivationContext.h"
#include "ServiceModel/ServicePackageIdentifier.h"
#include "ServiceModel/ServicePackageVersion.h"
#include "ServiceModel/ServicePackageVersionInstance.h"
#include "ServiceModel/VersionedServicePackageIdentifier.h"
#include "ServiceModel/ServiceTypeIdentifier.h"
#include "ServiceModel/VersionedServiceTypeIdentifier.h"
#include "ServiceModel/CodePackageIdentifier.h"
#include "ServiceModel/ApplicationIsolationPolicyType.h"
#include "ServiceModel/EntryPointType.h"
#include "ServiceModel/UpgradeType.h"
#include "ServiceModel/FabricUpgradeSpecification.h"
#include "ServiceModel/RollingUpgradeMode.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/ServicePackageUpgradeSpecification.h"
#include "ServiceModel/ServiceTypeRemovalSpecification.h"
#include "ServiceModel/ApplicationUpgradeSpecification.h"
#include "ServiceModel/PackageConfigStore.h"
#include "ServiceModel/ApplicationStatus.h"
#include "ServiceModel/ApplicationTypeStatus.h"
#include "ServiceModel/ComposeDeploymentStatus.h"
#include "ServiceModel/SingleInstanceDeploymentStatus.h"
#include "ServiceModel/QueryResultMacroDefinitions.h"
#include "ServiceModel/ApplicationQueryResult.h"
#include "ServiceModel/ApplicationQueryResultWrapper.h"
#include "ServiceModel/ApplicationTypeQueryResult.h"
#include "ServiceModel/ComposeDeploymentStatusQueryResult.h"
#include "ServiceModel/NodeDeactivationQueryResult.h"
#include "ServiceModel/NodeQueryResult.h"
#include "ServiceModel/ServiceQueryResult.h"
#include "ServiceModel/ServiceQueryResultWrapper.h"
#include "ServiceModel/naming/partitionkey.h"
#include "ServiceModel/naming/PartitionInfo.h"
#include "ServiceModel/ServicePartitionInformation.h"
#include "ServiceModel/LoadMetricInformation.h"
#include "ServiceModel/ClusterLoadInformationQueryResult.h"
#include "ServiceModel/NodeLoadMetricInformation.h"
#include "ServiceModel/NodeLoadInformationQueryResult.h"
#include "ServiceModel/DeploymentStatus.h"
#include "ServiceModel/DeployedServiceManifestQueryResult.h"
#include "ServiceModel/ApplicationLoadMetricInformation.h"
#include "ServiceModel/ApplicationLoadInformationQueryResult.h"
#include "ServiceModel/UnplacedReplicaInformationQueryResult.h"
#include "ServiceModel/HealthReportSendOptions.h"
#include "ServiceModel/HealthInformation.h"
#include "ServiceModel/EntityHealthInformation.h"
#include "ServiceModel/ClusterEntityHealthInformation.h"
#include "ServiceModel/NodeEntityHealthInformation.h"
#include "ServiceModel/PartitionEntityHealthInformation.h"
#include "ServiceModel/StatelessInstanceEntityHealthInformation.h"
#include "ServiceModel/StatefulReplicaEntityHealthInformation.h"
#include "ServiceModel/ServiceEntityHealthInformation.h"
#include "ServiceModel/ApplicationEntityHealthInformation.h"
#include "ServiceModel/DeployedApplicationEntityHealthInformation.h"
#include "ServiceModel/DeployedServicePackageEntityHealthInformation.h"
#include "ServiceModel/HealthReport.h"
#include "ServiceModel/HealthEvent.h"
#include "ServiceModel/HealthStateTypes.h"
#include "ServiceModel/management/HealthManager/EntityKind.h"
#include "ServiceModel/management/HealthManager/HealthStateCount.h"
#include "ServiceModel/management/HealthManager/EntityKindHealthStateCount.h"
#include "ServiceModel/management/HealthManager/HealthStatistics.h"
#include "ServiceModel/TestCommandListQueryResult.h"
#include "ServiceModel/HealthEvaluationTypes.h"
#include "ServiceModel/EntityHealthBase.h"
#include "ServiceModel/ClusterHealth.h"
#include "ServiceModel/NodeHealth.h"
#include "ServiceModel/ReplicaHealth.h"
#include "ServiceModel/PartitionHealth.h"
#include "ServiceModel/ServiceHealth.h"
#include "ServiceModel/ApplicationHealth.h"
#include "ServiceModel/ApplicationUnhealthyEvaluation.h"
#include "ServiceModel/DeployedServicePackageHealth.h"
#include "ServiceModel/DeployedApplicationHealth.h"
#include "ServiceModel/ServiceReplicaQueryResult.h"
#include "ServiceModel/ReplicasByServiceQueryResult.h"
#include "ServiceModel/reliability/failover/Epoch.h"
#include "ServiceModel/ServicePartitionQueryResult.h"
#include "ServiceModel/HealthAttributeNames.h"
#include "ServiceModel/HealthFilterTypes.h"
#include "ServiceModel/QueryMetadataQueryResult.h"
#include "ServiceModel/FileXmlSettingsStore.h"
#include "ServiceModel/NetworkDescription.h"
#include "ServiceModel/ApplicationDescriptionWrapper.h"
#include "ServiceModel/ApplicationUpdateDescriptionWrapper.h"
#include "ServiceModel/MonitoredUpgradeFailureAction.h"
#include "ServiceModel/UpgradeHelper.h"
#include "ServiceModel/RollingUpgradeUpdateDescription.h"
#include "ServiceModel/RollingUpgradeMonitoringPolicy.h"
#include "ServiceModel/ServiceTypeQueryResult.h"
#include "ServiceModel/ServiceGroupMemberTypeQueryResult.h"
#include "ServiceModel/EntryPointStatus.h"
#include "ServiceModel/DeployedApplicationQueryResult.h"
#include "ServiceModel/DeployedServiceTypeQueryResult.h"
#include "ServiceModel/ReconfigurationInformation.h"
#include "ServiceModel/DeployedServiceReplicaQueryResult.h"
#include "ServiceModel/CodePackageEntryPointStatistics.h"
#include "ServiceModel/CodePackageEntryPoint.h"
#include "ServiceModel/DeployedCodePackageQueryResult.h"
#include "ServiceModel/ApplicationUpgradeDescriptionWrapper.h"
#include "ServiceModel/FabricUpgradeDescriptionWrapper.h"
#include "ServiceModel/SingleInstanceDeploymentUpgradeState.h"
#include "ServiceModel/SingleInstanceDeploymentUpgradeDescription.h"
#include "ServiceModel/ComposeDeploymentUpgradeDescription.h"
#include "ServiceModel/ComposeDeploymentUpgradeState.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/ServiceGroup.Serialization.h"
#include "ServiceModel/DeploymentTypes.h"
#include "ServiceModel/ApplicationTypeQueryContinuationToken.h"
#include "ServiceModel/Parser.h"
#include "ServiceModel/Serializer.h"
#include "ServiceModel/Claim.h"
#include "ServiceModel/ClaimsCollection.h"
#include "ServiceModel/TokenValidationServiceMetadata.h"
#include "ServiceModel/LoadMetricReport.h"
#include "ServiceModel/ReplicatorStatusQueryResult.h"
#include "ServiceModel/ReplicaStatusQueryResult.h"
#include "ServiceModel/KeyValueStoreQueryResult.h"
#include "ServiceModel/RemoteReplicatorAcknowledgementDetail.h"
#include "ServiceModel/RemoteReplicatorAcknowledgementStatus.h"
#include "ServiceModel/RemoteReplicatorStatus.h"
#include "ServiceModel/ReplicatorQueueStatus.h"
#include "ServiceModel/PrimaryReplicatorStatusQueryResult.h"
#include "ServiceModel/SecondaryReplicatorStatusQueryResult.h"
#include "ServiceModel/DeployedServiceReplicaDetailQueryResult.h"
#include "ServiceModel/ClientServerTransportType.h"
#include "ServiceModel/PartitionLoadInformationQueryResult.h"
#include "ServiceModel/ReplicaLoadInformationQueryResult.h"
#include "ServiceModel/ProvisionedFabricCodeVersionQueryResultItem.h"
#include "ServiceModel/ProvisionedFabricConfigVersionQueryResultItem.h"
#include "ServiceModel/ServiceGroupMemberQueryResult.h"
#include "ServiceModel/ServiceNameQueryResult.h"
#include "ServiceModel/ApplicationNameQueryResult.h"
#include "ServiceModel/ServiceNameQueryResultWrapper.h"
#include "ServiceModel/ApplicationNameQueryResultWrapper.h"
#include "ServiceModel/ServiceGroupFromTemplateDescription.h"
#include "ServiceModel/ServiceFromTemplateDescription.h"
#include "ServiceModel/HealthState.h"
#include "ServiceModel/NetworkApplicationQueryResult.h"
#include "ServiceModel/NetworkNodeQueryResult.h"
#include "ServiceModel/ApplicationNetworkQueryResult.h"
#include "ServiceModel/NetworkInformation.h"
#include "ServiceModel/DeleteNetworkDescription.h"
#include "ServiceModel/DeployedNetworkQueryResult.h"
#include "ServiceModel/DeployedNetworkCodePackageQueryResult.h"

//
// Internal Query objects
//
#include "ServiceModel/InternalDeletedApplicationsQueryObject.h"
#include "ServiceModel/InternalProvisionedApplicationTypeQueryResult.h"
#include "ServiceModel/ServicePackageSharingType.h"
#include "ServiceModel/PackageSharingPolicyQueryObject.h"
#include "ServiceModel/PackageSharingPolicyList.h"
#include "ServiceModel/DeployServicePackageToNodeMessage.h"

//
// Repair Manager
//

#include "ServiceModel/management/RepairManager/RepairImpactKind.h"
#include "ServiceModel/management/RepairManager/RepairResourceIdentifierKind.h"
#include "ServiceModel/management/RepairManager/RepairTargetKind.h"
#include "ServiceModel/management/RepairManager/RepairTaskResult.h"
#include "ServiceModel/management/RepairManager/RepairTaskState.h"
#include "ServiceModel/management/RepairManager/RepairTaskFlags.h"
#include "ServiceModel/management/RepairManager/RepairTaskHealthCheckState.h"

//
// Transport Types.
//
#include "ServiceModel/transport/ServicePrincipalName.h"
#include "ServiceModel/transport/SecurityProvider.h"
#include "ServiceModel/transport/ProtectionLevel.h"
#include "ServiceModel/transport/RoleMask.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "ServiceModel/transport/ClaimsRetrievalMetadata.h"
#include "ServiceModel/transport/ComSecurityCredentialsResult.h"

//
// Access Control
//
#include "ServiceModel/AccessControl/SecurityPrincipal.h"
#include "ServiceModel/AccessControl/ResourceType.h"
#include "ServiceModel/AccessControl/ResourceIdentifier.h"
#include "ServiceModel/AccessControl/FabricAcl.h"

#include "ServiceModel/FabricClientSettings.h"

//
// Failover Types.
//
#include "ServiceModel/reliability/failover/FaultType.h"
#include "ServiceModel/reliability/failover/ServiceReplicaSet.h"
#include "ServiceModel/reliability/failover/ServiceLoadMetricDescription.h"
#include "ServiceModel/reliability/failover/GenerationNumber.h"
#include "ServiceModel/reliability/failover/ServiceCorrelationDescription.h"
#include "ServiceModel/reliability/failover/ConsistencyUnitId.h"
#include "ServiceModel/reliability/failover/ServiceDescription.h"
#include "ServiceModel/reliability/failover/KeyRange.h"
#include "ServiceModel/reliability/failover/ConsistencyUnitDescription.h"
#include "ServiceModel/reliability/failover/ServiceTableEntry.h"
#include "ServiceModel/reliability/failover/ServiceTableEntryNotification.h"
#include "ServiceModel/reliability/failover/ServiceNotificationFilterFlags.h"
#include "ServiceModel/reliability/failover/ServiceNotificationFilter.h"
#include "ServiceModel/reliability/failover/VersionedConsistencyUnitId.h"
#include "ServiceModel/reliability/failover/FailoverUnitId.h"
#include "ServiceModel/reliability/failover/PartitionId.h"
#include "ServiceModel/reliability/failover/DeactivateNodeRequestMessageBody.h"
#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheckKind.h"
#include "ServiceModel/reliability/failover/UpgradeSafetyCheck.h"
#include "ServiceModel/reliability/failover/UpgradeProgress.h"
#include "ServiceModel/reliability/failover/ReplicaLifeCycleState.h"

//
// Replication Types.
//
#include "ServiceModel/reliability/replication/REPointers.h"
#include "ServiceModel/reliability/replication/REConfigMacros.h"
#include "ServiceModel/reliability/replication/REConfigBase.h"
#include "ServiceModel/reliability/replication/REConfigValues.h"
#include "ServiceModel/reliability/replication/ReplicatorSettings.h"
#include "ServiceModel/reliability/replication/ComReplicatorSettingsResult.h"

//
// Store Types.
//
#include "ServiceModel/store/RestoreSettings.h"

//
// Data Types
//

#include "ServiceModel/data/txnreplicator/TRConfigPointers.h"
#include "ServiceModel/data/txnreplicator/TRConfigMacros.h"
#include "ServiceModel/data/txnreplicator/TRConfigBase.h"
#include "ServiceModel/data/txnreplicator/TRConfigValues.h"
#include "ServiceModel/data/txnreplicator/TransactionalReplicatorSettings.h"
#include "ServiceModel/data/txnreplicator/ComTransactionalReplicatorSettingsResult.h"

#include "ServiceModel/data/txnreplicator/SLConfigPointers.h"
#include "ServiceModel/data/txnreplicator/SLConfigMacros.h"
#include "ServiceModel/data/txnreplicator/SLConfigBase.h"
#include "ServiceModel/data/txnreplicator/SLConfigValues.h"
#include "ServiceModel/data/txnreplicator/KtlLoggerSharedLogSettings.h"
#include "ServiceModel/data/txnreplicator/KvsSystemServiceConfig.h"

//
// management Types
//
#include "ServiceModel/management/clustermanager/UpgradeFailureReason.h"
#include "ServiceModel/management/clustermanager/CommonUpgradeContextData.h"
#include "ServiceModel/management/clustermanager/FabricUpgradeState.h"
#include "ServiceModel/management/clustermanager/ModifyUpgradeHelper.h"
#include "ServiceModel/management/clustermanager/ApplicationPackageCleanupPolicy.h"
#include "ServiceModel/management/clustermanager/ApplicationDefinitionKind.h"
#include "ServiceModel/management/clustermanager/ApplicationTypeDefinitionKind.h"
#include "ServiceModel/management/clustermanager/ApplicationUpgradeUpdateDescription.h"
#include "ServiceModel/management/clustermanager/ApplicationUpgradeState.h"
#include "ServiceModel/management/clustermanager/ApplicationUpgradeDescription.h"
#include "ServiceModel/management/clustermanager/ApplicationUpgradeStatusDescription.h"
#include "ServiceModel/management/clustermanager/FabricUpgradeUpdateDescription.h"
#include "ServiceModel/management/clustermanager/FabricUpgradeDescription.h"
#include "ServiceModel/management/clustermanager/FabricUpgradeStatusDescription.h"
#include "ServiceModel/management/clustermanager/NodeTask.h"
#include "ServiceModel/management/clustermanager/NodeTaskDescription.h"
#include "ServiceModel/management/clustermanager/ProvisionApplicationTypeDescriptionBase.h"
#include "ServiceModel/management/clustermanager/ImageStoreProvisionApplicationTypeDescription.h"
#include "ServiceModel/management/clustermanager/ExternalStoreProvisionApplicationTypeDescription.h"
#include "ServiceModel/management/clustermanager/ProvisionApplicationTypeDescription.h"
#include "ServiceModel/management/clustermanager/UnprovisionApplicationTypeDescription.h"
#include "ServiceModel/management/clustermanager/TaskInstance.h"
#include "ServiceModel/management/clustermanager/InfrastructureTaskDescription.h"
#include "ServiceModel/management/clustermanager/InfrastructureTaskState.h"
#include "ServiceModel/management/clustermanager/DeleteServiceMessageBody.h"
#include "ServiceModel/management/clustermanager/ReportUpgradeHealthMessageBody.h"
#include "ServiceModel/management/clustermanager/ClusterManifestQueryDescription.h"
#include "ServiceModel/management/clustermanager/VolumeProvider.h"
#include "ServiceModel/management/clustermanager/VolumeDescription.h"

#include "ServiceModel/management/ImageStore/Constants.h"
#include "ServiceModel/management/ImageStore/CopyFlag.h"
#include "ServiceModel/management/ImageStore/ImageStoreCopyDescription.h"
#include "ServiceModel/management/ImageStore/ImageStoreListDescription.h"

//
// Application model V2
//
#include "modelV2/ModelV2Types.h"

#include "ServiceModel/ComposeDeploymentUpgradeProgress.h"
#include "ServiceModel/ContainerGroupDeploymentUtility.h"
#include "ServiceModel/SingleInstanceApplicationUpgradeDescription.h"

//
// Query
//

#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/QueryPagingDescription.h"
#include "ServiceModel/InfrastructureTaskQueryResult.h"
#include "ServiceModel/SingleInstanceDeploymentQueryResult.h"
#include "ServiceModel/modelV2/ApplicationDescriptionQueryResult.h"
#include "ServiceModel/modelV2/ContainerServiceQueryResult.h"
#include "ServiceModel/modelV2/NetworkResourceDescriptionQueryResult.h"
#include "ServiceModel/modelV2/VolumeQueryDescription.h"
#include "ServiceModel/modelV2/VolumeQueryResult.h"
#include "ServiceModel/modelV2/GatewayResourceQueryDescription.h"
#include "ServiceModel/ReplicaResourceQueryResult.h"
#include "ServiceModel/ContainerInfoData.h"
#include "ServiceModel/ContainerInfoArgs.h"
#include "ServiceModel/ContainerInfoType.h"
#include "ServiceModel/ContainerInfoArgMap.h"
#include "ServiceModel/PagingStatus.h"
#include "ServiceModel/ListPager.h"
#include "ServiceModel/QueryResultHelpersEnum.h"
#include "ServiceModel/QueryResultListWrapperBase.h"
#include "ServiceModel/QueryResultListWrapper.h"
#include "ServiceModel/QueryResultHelpers.h"
#include "ServiceModel/QueryResultWrapperString.h"
#include "ServiceModel/QueryResult.h"
#include "ServiceModel/Query/QueryType.h"
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/Query/QueryRequestMessageBody.h"
#include "ServiceModel/Query/QueryResourceProperties.h"
#include "ServiceModel/Query/NamesArgument.h"
#include "ServiceModel/ClusterHealthQueryDescription.h"
#include "ServiceModel/NodeHealthQueryDescription.h"
#include "ServiceModel/ApplicationHealthQueryDescription.h"
#include "ServiceModel/ApplicationTypeQueryDescription.h"
#include "ServiceModel/ComposeDeploymentStatusQueryDescription.h"
#include "ServiceModel/SingleInstanceDeploymentQueryDescription.h"
#include "ServiceModel/ServiceHealthQueryDescription.h"
#include "ServiceModel/PartitionHealthQueryDescription.h"
#include "ServiceModel/ReplicaHealthQueryDescription.h"
#include "ServiceModel/ReplicasResourceQueryDescription.h"
#include "ServiceModel/DeployedApplicationHealthQueryDescription.h"
#include "ServiceModel/DeployedServicePackageHealthQueryDescription.h"
#include "ServiceModel/ClusterHealthChunkQueryDescription.h"
#include "ServiceModel/DeployedApplicationQueryDescription.h"
#include "ServiceModel/ApplicationQueryDescription.h"
#include "ServiceModel/NodeQueryDescription.h"
#include "ServiceModel/ServiceQueryDescription.h"
#include "ServiceModel/NetworkQueryDescription.h"
#include "ServiceModel/NetworkApplicationQueryDescription.h"
#include "ServiceModel/NetworkNodeQueryDescription.h"
#include "ServiceModel/ApplicationNetworkQueryDescription.h"
#include "ServiceModel/DeployedNetworkQueryDescription.h"
#include "ServiceModel/DeployedNetworkCodePackageQueryDescription.h"

//
// FileStoreService Types.
//
#include "ServiceModel/management/FileStoreService/FileState.h"
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#include "ServiceModel/management/FileStoreService/StoreFileInfo.h"
#include "ServiceModel/management/FileStoreService/StoreFolderInfo.h"
#include "ServiceModel/management/FileStoreService/storecontentinfo.h"
#include "ServiceModel/management/FileStoreService/uploadsessioninfo.h"
#include "ServiceModel/management/FileStoreService/uploadsession.h"
#include "ServiceModel/management/FileStoreService/StorePagedContentInfo.h"
#include "ServiceModel/management/FileStoreService/UploadChunkContentDescription.h"

//
// Naming Types.
//
#include "ServiceModel/naming/NamingTypes.h"

//
// ServiceGroup Types.
//
//
#include "ServiceModel/ServiceGroup/ServiceGroupConstants.h"
#include "ServiceModel/ServiceGroup/Utility.h"

// TokenValidationService Types.
//
#include "ServiceModel/management/TokenValidationService/ValidateTokenMessageBody.h"
#include "ServiceModel/management/TokenValidationService/TokenValidationMessage.h"

//
// InfrastructureService Types.
//
#include "ServiceModel/management/InfrastructureService/ReportTaskMessageBody.h"
#include "ServiceModel/management/InfrastructureService/RunCommandMessageBody.h"
#include "ServiceModel/management/InfrastructureService/RunCommandReplyMessageBody.h"

//
// FaultAnalysisService Types.
//
#include "ServiceModel/management/FaultAnalysisService/FaultAnalysisTypes.h"

// UpgradeOrchestrationService Types

#include "ServiceModel/management/UpgradeOrchestrationService/StartUpgradeDescription.h"
#include "ServiceModel/management/UpgradeOrchestrationService/StartUpgradeMessageBody.h"
#include "ServiceModel/management/UpgradeOrchestrationService/OrchestrationUpgradeState.h"
#include "ServiceModel/management/UpgradeOrchestrationService/OrchestrationUpgradeProgress.h"
#include "ServiceModel/management/UpgradeOrchestrationService/GetUpgradeStatusReplyMessageBody.h"
#include "ServiceModel/management/UpgradeOrchestrationService/GetClusterConfigurationReplyMessageBody.h"
#include "ServiceModel/management/UpgradeOrchestrationService/UpgradeOrchestrationServiceState.h"
#include "ServiceModel/management/UpgradeOrchestrationService/GetClusterConfigurationMessageBody.h"

//
// Resource Manager Types
//
#include "ServiceModel/management/ResourceManager/ResourceIdentifier.h"
#include "ServiceModel/management/ResourceManager/Claim.h"
#include "ServiceModel/management/ResourceManager/ResourceMetadata.h"
#include "ServiceModel/management/ResourceManager/ResourceTypes.h"

// CentralSecretService Types

#include "ServiceModel/management/CentralSecretService/ServiceModelConstants.h"
#include "ServiceModel/management/CentralSecretService/Secret.h"
#include "ServiceModel/management/CentralSecretService/SecretReference.h"
#include "ServiceModel/management/CentralSecretService/SecretsDescription.h"
#include "ServiceModel/management/CentralSecretService/SecretReferencesDescription.h"
#include "ServiceModel/management/CentralSecretService/GetSecretsDescription.h"
#include "ServiceModel/management/CentralSecretService/SecretResourceMetadata.h"

//
// GatewayResourceManager Types.
//
#include "ServiceModel/management/GatewayResourceManager/CreateGatewayResourceMessageBody.h"
#include "ServiceModel/management/GatewayResourceManager/DeleteGatewayResourceMessageBody.h"

//
//  Chaos types
//
#include "ServiceModel/management/FaultAnalysisService/Chaos/ChaosTypes.h"

//
// HealthManager Types.
//
#include "ServiceModel/management/HealthManager/SequenceStreamInformation.h"
#include "ServiceModel/management/HealthManager/ReportHealthMessageBody.h"
#include "ServiceModel/management/HealthManager/SequenceStreamId.h"
#include "ServiceModel/management/HealthManager/GetSequenceStreamProgressMessageBody.h"
#include "ServiceModel/management/HealthManager/HealthReportResult.h"
#include "ServiceModel/management/HealthManager/SequenceStreamResult.h"
#include "ServiceModel/management/HealthManager/ReportHealthReplyMessageBody.h"
#include "ServiceModel/management/HealthManager/GetSequenceStreamProgressReplyMessageBody.h"
#include "ServiceModel/management/HealthManager/ClusterUpgradeStateSnapshot.h"

//
// Hosting Types.
//
#include "ServiceModel/hosting2/HostingTypes.h"
