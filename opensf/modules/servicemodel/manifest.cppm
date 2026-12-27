module;

#include "../common/AsyncCallback.h"
#include "Common/ConfigSettings.h"
#include "Common/FormatHandler.h"
#include "Common/StringCollection.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/DeploymentTypes.h"
#include "ServiceModel/ApplicationTypeQueryContinuationToken.h"
#include "ServiceModel/SchemaNames.h"
#include "ServiceModel/StringList.h"
#include "ServiceModel/Parser.h"
#include "ServiceModel/Serializer.h"

export module opensf.servicemodel.manifest;

// Parse the shared template bodies here while their dependencies are visible to Clang.
template bool Common::XmlReader::ReadAttributeValueAs(
    std::wstring const &, std::wstring const &);
template Common::ErrorCode Common::XmlWriter::WriteNumericAttribute(
    std::wstring const &, int &, std::wstring const &, std::wstring const &);
template void Common::StringUtility::Split(
    std::wstring const &, std::vector<std::wstring> &, std::wstring const &, bool);
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, std::wstring const &) const;
template Common::VariableArgument::VariableArgument(
    std::vector<ServiceModel::ParameterDescription> const &);
template std::weak_ptr<ServiceModel::ServicePackageDescription> &
    std::weak_ptr<ServiceModel::ServicePackageDescription>::operator=(
        std::shared_ptr<ServiceModel::ServicePackageDescription> const &) noexcept;
template std::vector<ServiceModel::ServicePlacementPolicyDescription> &
    std::map<FABRIC_PLACEMENT_POLICY_TYPE, std::vector<ServiceModel::ServicePlacementPolicyDescription>>
        ::operator[](FABRIC_PLACEMENT_POLICY_TYPE &&);

export namespace Common
{
    using ::Common::CommonConfig;
    using ::Common::ConfigOverrideDescription;
    using ::Common::ConfigSettings;
    using ::Common::NamingUri;
    using ::Common::StringCollection;
    using ::Common::TimeSpan;
    using ::Common::Uri;
}

export namespace Reliability
{
    using ::Reliability::ServiceScalingPolicyDescription;
}

export namespace ServiceModel::ContainerIsolationMode
{
    using ::ServiceModel::ContainerIsolationMode::Enum;
    using enum ::ServiceModel::ContainerIsolationMode::Enum;
    using ::ServiceModel::ContainerIsolationMode::FromString;
}

export namespace ServiceModel
{
    using ::byte;
    using ::ServiceModel::StringList;
    using ::ServiceModel::ApplicationTypeQueryContinuationToken;
    using ::ServiceModel::ApplicationDefaultServiceDescription;
    using ::ServiceModel::ApplicationHealthPolicy;
    using ::ServiceModel::ApplicationHealthPolicyMap;
    using ::ServiceModel::ApplicationInstanceDescription;
    using ::ServiceModel::ApplicationManifestDescription;
    using ::ServiceModel::ApplicationPackageDescription;
    using ::ServiceModel::ApplicationPackageReference;
    using ::ServiceModel::ApplicationPoliciesDescription;
    using ::ServiceModel::ApplicationServiceDescription;
    using ::ServiceModel::ApplicationServiceTemplateDescription;
    using ::ServiceModel::ApplicationTypeHealthPolicyMap;
    using ::ServiceModel::AzureBlobDescription;
    using ::ServiceModel::AzureBlobETWDescription;
    using ::ServiceModel::AzureStoreBaseDescription;
    using ::ServiceModel::ClusterHealthPolicies;
    using ::ServiceModel::ClusterHealthPolicy;
    using ::ServiceModel::ClusterUpgradeHealthPolicy;
    using ::ServiceModel::CodePackageContainersImagesDescription;
    using ::ServiceModel::CodePackageDescription;
    using ::ServiceModel::ConfigPackageDescription;
    using ::ServiceModel::ConfigPackagePoliciesDescription;
    using ::ServiceModel::ConfigPackageSettingDescription;
    using ::ServiceModel::Constants;
    using ::ServiceModel::ContainerCertificateDescription;
    using ::ServiceModel::ContainerEntryPointDescription;
    using ::ServiceModel::ContainerHealthConfigDescription;
    using ::ServiceModel::ContainerLabelDescription;
    using ::ServiceModel::ContainerNetworkPolicyDescription;
    using ::ServiceModel::ContainerNetworkPolicyEndpointBindingDescription;
    using ::ServiceModel::ContainerPoliciesDescription;
    using ::ServiceModel::ContainerVolumeDescription;
    using ::ServiceModel::CrashDumpSourceDescription;
    using ::ServiceModel::CrashDumpSourceDestinationsDescription;
    using ::ServiceModel::DataPackageDescription;
    using ::ServiceModel::DebugParametersDescription;
    using ::ServiceModel::DefaultRunAsPolicyDescription;
    using ::ServiceModel::DefaultServiceDescription;
    using ::ServiceModel::DeleteApplicationDescription;
    using ::ServiceModel::DeleteServiceDescription;
    using ::ServiceModel::DeleteSingleInstanceDeploymentDescription;
    using ::ServiceModel::DescriptionExtension;
    using ::ServiceModel::DiagnosticsDescription;
    using ::ServiceModel::DigestedCertificatesDescription;
    using ::ServiceModel::DigestedCodePackageDescription;
    using ::ServiceModel::DigestedConfigPackageDescription;
    using ::ServiceModel::DigestedDataPackageDescription;
    using ::ServiceModel::DigestedEndpointDescription;
    using ::ServiceModel::DigestedEnvironmentDescription;
    using ::ServiceModel::DigestedResourcesDescription;
    using ::ServiceModel::DigestedServiceTypesDescription;
    using ::ServiceModel::DllHostEntryPointDescription;
    using ::ServiceModel::DllHostHostedDllDescription;
    using ::ServiceModel::DllHostHostedManagedDllDescription;
    using ::ServiceModel::DllHostHostedUnmanagedDllDescription;
    using ::ServiceModel::DriverOptionDescription;
    using ::ServiceModel::ETWDescription;
    using ::ServiceModel::ETWSourceDescription;
    using ::ServiceModel::ETWSourceDestinationsDescription;
    using ::ServiceModel::EndpointBindingPolicyDescription;
    using ::ServiceModel::EndpointCertificateDescription;
    using ::ServiceModel::EndpointDescription;
    using ::ServiceModel::EndpointOverrideDescription;
    using ::ServiceModel::EntryPointDescription;
    using ::ServiceModel::EnvironmentOverridesDescription;
    using ::ServiceModel::EnvironmentVariableDescription;
    using ::ServiceModel::EnvironmentVariableOverrideDescription;
    using ::ServiceModel::EnvironmentVariablesDescription;
    using ::ServiceModel::ExeEntryPointDescription;
    using ::ServiceModel::FileStoreDescription;
    using ::ServiceModel::FileStoreETWDescription;
    using ::ServiceModel::FolderSourceDescription;
    using ::ServiceModel::FolderSourceDestinationsDescription;
    using ::ServiceModel::ImageOverridesDescription;
    using ::ServiceModel::ImageTypeDescription;
    using ::ServiceModel::InfrastructureDescription;
    using ::ServiceModel::InfrastructureNodeDescription;
    using ::ServiceModel::LocalStoreDescription;
    using ::ServiceModel::LocalStoreETWDescription;
    using ::ServiceModel::LogCollectionPolicyDescription;
    using ::ServiceModel::LogConfigDescription;
    using ::ServiceModel::NTLMAuthenticationPolicyDescription;
    using ::ServiceModel::NetworkConfigDescription;
    using ::ServiceModel::NetworkPoliciesDescription;
    using ::ServiceModel::PackageSharingPolicyDescription;
    using ::ServiceModel::ParameterDescription;
    using ::ServiceModel::ParametersDescription;
    using ::ServiceModel::Parser;
    using ::ServiceModel::PartitionDescription;
    using ::ServiceModel::PortBindingDescription;
    using ::ServiceModel::PrincipalsDescription;
    using ::ServiceModel::RepositoryCredentialsDescription;
    using ::ServiceModel::ResourceGovernancePolicyDescription;
    using ::ServiceModel::ResourceOverridesDescription;
    using ::ServiceModel::ResourcesDescription;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::RunAsPolicyDescription;
    using ::ServiceModel::SchemaNames;
    using ::ServiceModel::SecretsCertificateDescription;
    using ::ServiceModel::SecurityAccessPolicyDescription;
    using ::ServiceModel::SecurityGroupDescription;
    using ::ServiceModel::SecurityOptionsDescription;
    using ::ServiceModel::SecurityUserDescription;
    using ::ServiceModel::Serializer;
    using ::ServiceModel::ServiceCorrelationDescription;
    using ::ServiceModel::ServiceDiagnosticsDescription;
    using ::ServiceModel::ServiceFabricRuntimeAccessDescription;
    using ::ServiceModel::ServiceGroupMemberDescription;
    using ::ServiceModel::ServiceGroupTypeDescription;
    using ::ServiceModel::ServiceGroupTypeMemberDescription;
    using ::ServiceModel::ServiceLoadMetricDescription;
    using ::ServiceModel::ServiceManifestDescription;
    using ::ServiceModel::ServiceManifestImportDescription;
    using ::ServiceModel::ServiceManifestReference;
    using ::ServiceModel::ServicePackageContainerPolicyDescription;
    using ::ServiceModel::ServicePackageDescription;
    using ::ServiceModel::ServicePackagePoliciesDescription;
    using ::ServiceModel::ServicePackageReference;
    using ::ServiceModel::ServicePackageResourceGovernanceDescription;
    using ::ServiceModel::ServicePartitionDescription;
    using ::ServiceModel::ServicePlacementPolicyDescription;
    using ::ServiceModel::ServiceTypeDescription;
    using ::ServiceModel::ServiceTypeHealthPolicy;
    using ::ServiceModel::ServiceTypeHealthPolicyMap;
    using ::ServiceModel::TargetInformationFileDescription;
    using ::ServiceModel::WindowsFabricDeploymentDescription;
}
