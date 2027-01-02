module;

#include "Common/AssertWF.h"
#include "Common/TraceEventContext.h"
#include "Common/FabricSerializer.h"
#include "Common/ConfigSettings.h"
#include "Common/Path.h"
#include "Common/FileChangeMonitor.h"
#include "Common/FabricVersion.h"
import opensf.fabrictypes.internal;
#include "ServiceModel/transport/ProtectionLevel.h"
#include "Transport/IpcTypes.h"
#include "Management/ImageModel/RunLayoutSpecification.h"
#include "Management/ImageModel/StoreLayoutSpecification.h"
#include "ServiceModel/hosting2/HostingTypes.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/UpgradeType.h"
#include "ServiceModel/EntryPointStatus.h"
#include "ServiceModel/CodePackageEntryPointStatistics.h"
#include "ServiceModel/CodePackageEntryPoint.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/management/ImageStore/CopyFlag.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/Parser.h"
#include "Management/ImageModel/WinFabRunLayoutSpecification.h"
#include "Management/ImageModel/WinFabLayoutSpecification.h"
#include "ServiceModel/DeploymentStatus.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/QueryResultMacroDefinitions.h"
#include "ServiceModel/ServicePackageUpgradeSpecification.h"
#include "ServiceModel/ServiceTypeRemovalSpecification.h"
#include "ServiceModel/ApplicationUpgradeSpecification.h"
#include "ServiceModel/DeployedApplicationQueryResult.h"
#include "ServiceModel/DeployedCodePackageQueryResult.h"
#include "ServiceModel/DeployedServiceManifestQueryResult.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMeasurement.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "ServiceModel/HealthReportSendOptions.h"
#include "Transport/UnreliableTransportTypes.h"
#include "Transport/UnreliableTransportConfig.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMeasurementRequest.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMeasurementResponse.h"
#include "ServiceModel/FabricUpgradeSpecification.h"
#include "Transport/FabricActivityHeader.h"
#include "ServiceModel/QueryArgumentMap.h"
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/Query/QueryType.h"
#include "ServiceModel/Query/QueryRequestMessageBody.h"
#include "ServiceModel/PublicApiHelper.h"
#include "ServiceModel/management/ResourceMonitor/ApplicationHostEvent.h"
#include "ServiceModel/management/ResourceMonitor/HostUpdateRM.h"
#include "ServiceModel/DeployedServiceTypeQueryResult.h"
#include "ServiceModel/HealthAttributeNames.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMonitorServiceRegistration.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMonitorServiceRegistrationResponse.h"
#include "ServiceModel/HostingQueryResults.h"
#include "ServiceModel/Query/QueryResourceProperties.h"
#include "Management/ImageModel/ImageModelUtility.h"
#include "ServiceModel/management/ImageStore/Constants.h"
#include "ServiceModel/ServicePackageSharingType.h"
#include "ServiceModel/PackageSharingPolicyQueryObject.h"
#include "ServiceModel/PackageSharingPolicyList.h"
#include "Management/ImageModel/FabricDeploymentSpecification.h"
#include "ServiceModel/QueryResultWrapperString.h"
#include "ServiceModel/QueryPagingDescription.h"
#include "ServiceModel/DeployedApplicationQueryDescription.h"
#include "ServiceModel/ContainerInfoType.h"
#include "ServiceModel/ContainerInfoData.h"
#include "ServiceModel/reliability/failover/ServiceDescriptionTypes.h"

export module opensf.servicemodel.deployment;

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace Reliability
{
    using ::Reliability::ServiceDescription;
}

export namespace Hosting2
{
    using ::Hosting2::ApplicationDownloadSpecification;
    using ::Hosting2::ApplicationHostClosedEventArgs;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::CodePackageEventProperties;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::ContainerActivationArgs;
    using ::Hosting2::ContainerApiExecutionArgs;
    using ::Hosting2::ContainerApiExecutionResponse;
    using ::Hosting2::ContainerDeactivationArgs;
    using ::Hosting2::ContainerDescription;
    using ::Hosting2::ContainerImageDescription;
    using ::Hosting2::ContainerNetworkConfigDescription;
    using ::Hosting2::ContainerPodDescription;
    using ::Hosting2::PodPortMapping;
    using ::Hosting2::ProcessDebugParameters;
    using ::Hosting2::ProcessDebugParametersJson;
    using ::Hosting2::ProcessDescription;
    using ::Hosting2::RuntimeClosedEventArgs;
    using ::Hosting2::SendAvailableContainerImagesEventArgs;
    using ::Hosting2::ServicePackageInstanceIdentifier;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::ServiceTypeRegistration;
    using ::Hosting2::ServiceTypeRegistrationEventArgs;
    using ::Hosting2::ServiceTypeRegistrationSPtr;
    using ::Hosting2::ServiceTypeStatusEventArgs;
}

export namespace Hosting2::CodePackageEventType
{
    using ::Hosting2::CodePackageEventType::Enum;
    using enum ::Hosting2::CodePackageEventType::Enum;
    using ::Hosting2::CodePackageEventType::Trace;
}

export namespace Management::ImageModel
{
    using ::Management::ImageModel::FabricDeploymentSpecification;
    using ::Management::ImageModel::ImageModelUtility;
    using ::Management::ImageModel::RunLayoutSpecification;
    using ::Management::ImageModel::StoreLayoutSpecification;
    using ::Management::ImageModel::WinFabRunLayoutSpecification;
    using ::Management::ImageModel::WinFabStoreLayoutSpecification;
}

export namespace Management::ResourceMonitor
{
    using ::Management::ResourceMonitor::ApplicationHostEvent;
    using ::Management::ResourceMonitor::HostUpdateRM;
    using ::Management::ResourceMonitor::ResourceMeasurement;
    using ::Management::ResourceMonitor::ResourceMeasurementRequest;
    using ::Management::ResourceMonitor::ResourceMeasurementResponse;
    using ::Management::ResourceMonitor::ResourceMonitorServiceRegistration;
    using ::Management::ResourceMonitor::ResourceMonitorServiceRegistrationResponse;
}

export namespace Query::QueryNames
{
    using ::Query::QueryNames::Enum;
    using enum ::Query::QueryNames::Enum;
    using ::Query::QueryNames::GetApplicationListDeployedOnNode;
    using ::Query::QueryNames::GetApplicationPagedListDeployedOnNode;
    using ::Query::QueryNames::GetCodePackageListDeployedOnNode;
    using ::Query::QueryNames::GetContainerInfoDeployedOnNode;
    using ::Query::QueryNames::GetDeletedApplicationsList;
    using ::Query::QueryNames::GetDeployedNetworkCodePackageList;
    using ::Query::QueryNames::GetDeployedNetworkList;
    using ::Query::QueryNames::GetProvisionedApplicationTypePackages;
    using ::Query::QueryNames::GetServiceManifestListDeployedOnNode;
    using ::Query::QueryNames::GetServiceTypeListDeployedOnNode;
    using ::Query::QueryNames::ToString;
    using ::Query::QueryNames::Trace;
}

export namespace Query::QueryResourceProperties
{
    using ::Query::QueryResourceProperties::Application;
    using ::Query::QueryResourceProperties::ApplicationType;
    using ::Query::QueryResourceProperties::CodePackage;
    using ::Query::QueryResourceProperties::ContainerInfo;
    using ::Query::QueryResourceProperties::Network;
    using ::Query::QueryResourceProperties::ServiceManifest;
    using ::Query::QueryResourceProperties::ServiceType;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::ApplicationManifestDescription;
    using ::ServiceModel::ApplicationPackageDescription;
    using ::ServiceModel::ApplicationUpgradeSpecification;
    using ::ServiceModel::ApplicationVersion;
    using ::ServiceModel::AttributeList;
    using ::ServiceModel::CodePackageDescription;
    using ::ServiceModel::CodePackageEntryPoint;
    using ::ServiceModel::CodePackageEntryPointStatistics;
    using ::ServiceModel::ConfigPackageDescription;
    using ::ServiceModel::Constants;
    using ::ServiceModel::ContainerCertificateDescription;
    using ::ServiceModel::ContainerHealthConfigDescription;
    using ::ServiceModel::ContainerLabelDescription;
    using ::ServiceModel::ContainerLogDriverConfigDescription;
    using ::ServiceModel::ContainerPoliciesDescription;
    using ::ServiceModel::ContainerVolumeDescription;
    using ::ServiceModel::DataPackageDescription;
    using ::ServiceModel::DeployedApplicationQueryDescription;
    using ::ServiceModel::DeployedApplicationQueryResult;
    using ::ServiceModel::DeployedCodePackageQueryResult;
    using ::ServiceModel::DeployedNetworkCodePackageQueryResult;
    using ::ServiceModel::DeployedNetworkQueryResult;
    using ::ServiceModel::DeployedServiceManifestQueryResult;
    using ::ServiceModel::DeployedServiceTypeQueryResult;
    using ::ServiceModel::DigestedCodePackageDescription;
    using ::ServiceModel::DigestedConfigPackageDescription;
    using ::ServiceModel::DigestedDataPackageDescription;
    using ::ServiceModel::DriverOptionDescription;
    using ::ServiceModel::EndpointBindingPolicyDescription;
    using ::ServiceModel::EndpointCertificateDescription;
    using ::ServiceModel::EndpointDescription;
    using ::ServiceModel::EntityHealthInformation;
    using ::ServiceModel::EntryPointDescription;
    using ::ServiceModel::EnvironmentVariablesDescription;
    using ::ServiceModel::FabricUpgradeSpecification;
    using ::ServiceModel::HealthAttributeNames;
    using ::ServiceModel::HealthInformation;
    using ::ServiceModel::HealthReport;
    using ::ServiceModel::HealthReportSendOptions;
    using ::ServiceModel::HealthReportSendOptionsUPtr;
    using ::ServiceModel::ImageOverridesDescription;
    using ::ServiceModel::InternalDeletedApplicationsQueryObject;
    using ::ServiceModel::InternalProvisionedApplicationTypeQueryResult;
    using ::ServiceModel::ListPager;
    using ::ServiceModel::LogCollectionPolicyDescription;
    using ::ServiceModel::LogConfigDescription;
    using ::ServiceModel::NTLMAuthenticationPolicyDescription;
    using ::ServiceModel::PackageSharingPolicyList;
    using ::ServiceModel::Parser;
    using ::ServiceModel::PrincipalsDescription;
    using ::ServiceModel::PrincipalsDescriptionUPtr;
    using ::ServiceModel::PublicApiHelper;
    using ::ServiceModel::QueryArgumentMap;
    using ::ServiceModel::QueryPagingDescriptionUPtr;
    using ::ServiceModel::QueryResult;
    using ::ServiceModel::RepositoryCredentialsDescription;
    using ::ServiceModel::ResourceGovernancePolicyDescription;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::RunAsPolicyDescription;
    using ::ServiceModel::SecretsCertificateDescription;
    using ::ServiceModel::SecurityGroupDescription;
    using ::ServiceModel::SecurityUserDescription;
    using ::ServiceModel::ServiceGroupTypeDescription;
    using ::ServiceModel::ServiceManifestDescription;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::ServicePackageActivationContext;
    using ::ServiceModel::ServicePackageDescription;
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::ServicePackageResourceGovernanceDescription;
    using ::ServiceModel::ServicePackageVersion;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceTypeDescription;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::StringConstants;
    using ::ServiceModel::StringList;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
    using ::ServiceModel::VersionedServiceTypeIdentifier;
}

export namespace ServiceModel::WeightType
{
    using ::ServiceModel::WeightType::EnumFromString;
    using ::ServiceModel::WeightType::EnumToString;
}

export namespace ServiceModel::CodePackageIsolationPolicyType
{
    using ::ServiceModel::CodePackageIsolationPolicyType::Enum;
    using enum ::ServiceModel::CodePackageIsolationPolicyType::Enum;
    using ::ServiceModel::CodePackageIsolationPolicyType::FromPublicApi;
}

export namespace ServiceModel::ContainerInfoType
{
    using ::ServiceModel::ContainerInfoType::Enum;
    using enum ::ServiceModel::ContainerInfoType::Enum;
    using ::ServiceModel::ContainerInfoType::FromWString;
    using ::ServiceModel::ContainerInfoType::Trace;
}

export namespace ServiceModel::ContainerIsolationMode
{
    using ::ServiceModel::ContainerIsolationMode::Enum;
    using enum ::ServiceModel::ContainerIsolationMode::Enum;
    using ::ServiceModel::ContainerIsolationMode::EnumToString;
    using ::ServiceModel::ContainerIsolationMode::FromString;
}

export namespace ServiceModel::DeploymentStatus
{
    using ::ServiceModel::DeploymentStatus::Enum;
    using enum ::ServiceModel::DeploymentStatus::Enum;
}

export namespace ServiceModel::DllHostHostedDllKind
{
    using ::ServiceModel::DllHostHostedDllKind::Enum;
    using enum ::ServiceModel::DllHostHostedDllKind::Enum;
}

export namespace ServiceModel::EndpointType
{
    using ::ServiceModel::EndpointType::Enum;
    using enum ::ServiceModel::EndpointType::Enum;
}

export namespace ServiceModel::EntryPointStatus
{
    using ::ServiceModel::EntryPointStatus::Enum;
    using enum ::ServiceModel::EntryPointStatus::Enum;
}

export namespace ServiceModel::EntryPointType
{
    using ::ServiceModel::EntryPointType::Enum;
    using enum ::ServiceModel::EntryPointType::Enum;
    using ::ServiceModel::EntryPointType::Trace;
}

export namespace ServiceModel::ExeHostWorkingFolder
{
    using ::ServiceModel::ExeHostWorkingFolder::Enum;
    using enum ::ServiceModel::ExeHostWorkingFolder::Enum;
}

export namespace ServiceModel::GrantAccessType
{
    using ::ServiceModel::GrantAccessType::Enum;
    using enum ::ServiceModel::GrantAccessType::Enum;
    using ::ServiceModel::GrantAccessType::WriteToTextWriter;
}

export namespace ServiceModel::HostIsolationMode
{
    using ::ServiceModel::HostIsolationMode::Enum;
    using enum ::ServiceModel::HostIsolationMode::Enum;
    using ::ServiceModel::HostIsolationMode::FromContainerIsolationMode;
    using ::ServiceModel::HostIsolationMode::Trace;
}

export namespace ServiceModel::HostType
{
    using ::ServiceModel::HostType::Enum;
    using enum ::ServiceModel::HostType::Enum;
    using ::ServiceModel::HostType::FromEntryPointType;
    using ::ServiceModel::HostType::Trace;
    using ::ServiceModel::HostType::WriteToTextWriter;
}

export namespace ServiceModel::NetworkType
{
    using ::ServiceModel::NetworkType::Enum;
    using enum ::ServiceModel::NetworkType::Enum;
    using ::ServiceModel::NetworkType::FromString;
    using ::ServiceModel::NetworkType::Isolated;
    using ::ServiceModel::NetworkType::operator|;
}

export namespace ServiceModel::ProtocolType
{
    using ::ServiceModel::ProtocolType::Enum;
    using enum ::ServiceModel::ProtocolType::Enum;
    using ::ServiceModel::ProtocolType::EnumToString;
}

export namespace ServiceModel::SecurityPrincipalAccountType
{
    using ::ServiceModel::SecurityPrincipalAccountType::Enum;
    using enum ::ServiceModel::SecurityPrincipalAccountType::Enum;
    using ::ServiceModel::SecurityPrincipalAccountType::FromString;
    using ::ServiceModel::SecurityPrincipalAccountType::Validate;
}

export namespace ServiceModel::ServicePackageSharingType
{
    using ::ServiceModel::ServicePackageSharingType::Enum;
    using enum ::ServiceModel::ServicePackageSharingType::Enum;
}

export namespace ServiceModel::UpgradeType
{
    using ::ServiceModel::UpgradeType::Enum;
    using enum ::ServiceModel::UpgradeType::Enum;
    using ::ServiceModel::UpgradeType::Trace;
}

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::Constants;
    using ::Transport::FabricActivityHeader;
    using ::Transport::FaultHeader;
    using ::Transport::IpcClient;
    using ::Transport::IpcMessageHandler;
    using ::Transport::IpcReceiverContext;
    using ::Transport::IpcReceiverContextUPtr;
    using ::Transport::IpcServer;
    using ::Transport::IpcServerUPtr;
    using ::Transport::Message;
    using ::Transport::MessageHeaders;
    using ::Transport::MessageUPtr;
    using ::Transport::SecuritySettings;
    using ::Transport::TimeoutHeader;
    using ::Transport::UnreliableTransportConfig;
}

export namespace Transport::Actor
{
    using ::Transport::Actor::Enum;
    using enum ::Transport::Actor::Enum;
    using ::Transport::Actor::Trace;
}

export namespace Transport::ProtectionLevel
{
    using ::Transport::ProtectionLevel::Enum;
    using enum ::Transport::ProtectionLevel::Enum;
}
