module;

#include "Serialization.h"

#include "../common/AsyncCallback.h"
#include "Common/ConfigSettings.h"
#include "Common/Config.h"
#include "Common/X509Default.h"
#include "Common/FileWriter.h"
#include "Common/FormatHandler.h"
#include "Common/StringCollection.h"
#include "Common/TraceEvent.h"
#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/DeploymentTypes.h"
#include "ServiceModel/ApplicationTypeQueryContinuationToken.h"
#include "ServiceModel/SchemaNames.h"
#include "ServiceModel/StringList.h"
#include "ServiceModel/Parser.h"
#include "ServiceModel/Serializer.h"
#include "ServiceModel/ApplicationIsolationPolicyType.h"
#include "ServiceModel/AssemblyType.h"
#include "ServiceModel/ContainerIsolationMode.h"
#include "ServiceModel/DllHostIsolationPolicyType.h"
#include "ServiceModel/EndpointType.h"
#include "ServiceModel/EntryPointType.h"
#include "ServiceModel/GrantAccessType.h"
#include "ServiceModel/NetworkType.h"
#include "ServiceModel/PackageSharingPolicyTypeScope.h"
#include "ServiceModel/PartitionSchemeDescription.h"
#include "ServiceModel/ProtocolType.h"
#include "ServiceModel/RunAsPolicyTypeEntryPointType.h"
#include "ServiceModel/SecurityAccessPolicyTypeResourceType.h"
#include "ServiceModel/SecurityPrincipalAccountType.h"
#include "ServiceModel/ServiceCorrelationScheme.h"
#include "ServiceModel/ServicePackageSharingType.h"
#include "ServiceModel/WeightType.h"

export module opensf.servicemodel.manifest;
import std;

template void Common::TraceEvent::AddEventField<std::wstring>(std::string &, std::string const &, size_t &);

// Parse the shared template bodies here while their dependencies are visible to Clang.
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
    using ::Common::Config;
    using ::Common::ConfigOverrideDescription;
    using ::Common::ConfigSettings;
    using ::Common::File;
    using ::Common::FileWriter;
    using ::Common::NamingUri;
    using ::Common::StringCollection;
    using ::Common::TimeSpan;
    using ::Common::Uri;
    using ::Common::X509Default;
}

export namespace Common::FileMode
{
    using ::Common::FileMode::Open;
}

export namespace Common::FileAccess
{
    using ::Common::FileAccess::Read;
}

export namespace Common::FileShare
{
    using ::Common::FileShare::Read;
}

export namespace Common::FileAttributes
{
    using ::Common::FileAttributes::SequentialScan;
}

export namespace Common::X509FindType
{
    using ::Common::X509FindType::FindByThumbprint;
    using ::Common::X509FindType::Parse;
    using ::Common::X509FindType::EnumToString;
    using ::Common::X509FindType::WriteToTextWriter;
}

export namespace Common::X509StoreLocation
{
    using ::Common::X509StoreLocation::Parse;
    using ::Common::X509StoreLocation::WriteToTextWriter;
}

export namespace Reliability
{
    using ::Reliability::ServiceScalingPolicyDescription;
}

export namespace ServiceModel::ContainerIsolationMode
{
    using ::ServiceModel::ContainerIsolationMode::Enum;
    using enum ::ServiceModel::ContainerIsolationMode::Enum;
    using ::ServiceModel::ContainerIsolationMode::WriteToTextWriter;
    using ::ServiceModel::ContainerIsolationMode::FromString;
    using ::ServiceModel::ContainerIsolationMode::EnumToString;
    using ::ServiceModel::ContainerIsolationMode::ToPublicApi;
}

export namespace ServiceModel
{
    using ::ServiceModel::StringList;
    using ::ServiceModel::ApplicationTypeQueryContinuationToken;
    using ::ServiceModel::ApplicationDefaultServiceDescription;
    using ::ServiceModel::ApplicationHealthPolicy;
    using ::ServiceModel::ApplicationHealthPolicyMap;
    using ::ServiceModel::ApplicationInstanceDescription;
    using ::ServiceModel::ApplicationManifestDescription;
    using ::ServiceModel::ApplicationPackageDescription;
    using ::ServiceModel::ApplicationPackageReference;
    using ::ServiceModel::ApplicationParameter;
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

export namespace ServiceModel::ApplicationIsolationPolicyType
{
    using ::ServiceModel::ApplicationIsolationPolicyType::Enum;
    using enum ::ServiceModel::ApplicationIsolationPolicyType::Enum;
    using ::ServiceModel::ApplicationIsolationPolicyType::WriteToTextWriter;
    using ::ServiceModel::ApplicationIsolationPolicyType::FromString;
}

export namespace ServiceModel::DllHostHostedDllKind
{
    using ::ServiceModel::DllHostHostedDllKind::Enum;
    using enum ::ServiceModel::DllHostHostedDllKind::Enum;
    using ::ServiceModel::DllHostHostedDllKind::WriteToTextWriter;
    using ::ServiceModel::DllHostHostedDllKind::FromPublicApi;
    using ::ServiceModel::DllHostHostedDllKind::ToPublicApi;
}

export namespace ServiceModel::CodePackageIsolationPolicyType
{
    using ::ServiceModel::CodePackageIsolationPolicyType::Enum;
    using enum ::ServiceModel::CodePackageIsolationPolicyType::Enum;
    using ::ServiceModel::CodePackageIsolationPolicyType::WriteToTextWriter;
    using ::ServiceModel::CodePackageIsolationPolicyType::ToString;
    using ::ServiceModel::CodePackageIsolationPolicyType::FromPublicApi;
    using ::ServiceModel::CodePackageIsolationPolicyType::ToPublicApi;
    using ::ServiceModel::CodePackageIsolationPolicyType::TryParseFromString;
}

export namespace ServiceModel::EndpointType
{
    using ::ServiceModel::EndpointType::Enum;
    using enum ::ServiceModel::EndpointType::Enum;
    using ::ServiceModel::EndpointType::WriteToTextWriter;
    using ::ServiceModel::EndpointType::GetEndpointType;
    using ::ServiceModel::EndpointType::EnumToString;
}

export namespace ServiceModel::EntryPointType
{
    using ::ServiceModel::EntryPointType::Enum;
    using enum ::ServiceModel::EntryPointType::Enum;
    using ::ServiceModel::EntryPointType::WriteToTextWriter;
    using ::ServiceModel::EntryPointType::FromPublicApi;
    using ::ServiceModel::EntryPointType::ToPublicApi;
    using ::ServiceModel::EntryPointType::TryParseFromString;
    using ::ServiceModel::EntryPointType::Trace;
}

export namespace ServiceModel::GrantAccessType
{
    using ::ServiceModel::GrantAccessType::Enum;
    using enum ::ServiceModel::GrantAccessType::Enum;
    using ::ServiceModel::GrantAccessType::WriteToTextWriter;
    using ::ServiceModel::GrantAccessType::GetGrantAccessType;
    using ::ServiceModel::GrantAccessType::ToString;
}

export namespace ServiceModel::NetworkType
{
    using ::ServiceModel::NetworkType::Enum;
    using enum ::ServiceModel::NetworkType::Enum;
    using ::ServiceModel::NetworkType::WriteToTextWriter;
    using ::ServiceModel::NetworkType::EnumToString;
    using ::ServiceModel::NetworkType::FromString;
    using ::ServiceModel::NetworkType::ToPublicApi;
    using ::ServiceModel::NetworkType::IsMultiNetwork;
    using ::ServiceModel::NetworkType::operator&;
    using ::ServiceModel::NetworkType::operator|;
}

export namespace ServiceModel::PackageSharingPolicyTypeScope
{
    using ::ServiceModel::PackageSharingPolicyTypeScope::Enum;
    using enum ::ServiceModel::PackageSharingPolicyTypeScope::Enum;
    using ::ServiceModel::PackageSharingPolicyTypeScope::WriteToTextWriter;
    using ::ServiceModel::PackageSharingPolicyTypeScope::FromString;
    using ::ServiceModel::PackageSharingPolicyTypeScope::EnumToString;
}

export namespace ServiceModel::PartitionSchemeDescription
{
    using ::ServiceModel::PartitionSchemeDescription::Enum;
    using enum ::ServiceModel::PartitionSchemeDescription::Enum;
    using ::ServiceModel::PartitionSchemeDescription::EnumFromString;
    using ::ServiceModel::PartitionSchemeDescription::EnumToString;
    using ::ServiceModel::PartitionSchemeDescription::WriteToTextWriter;
}

export namespace ServiceModel::ProtocolType
{
    using ::ServiceModel::ProtocolType::Enum;
    using enum ::ServiceModel::ProtocolType::Enum;
    using ::ServiceModel::ProtocolType::WriteToTextWriter;
    using ::ServiceModel::ProtocolType::GetProtocolType;
    using ::ServiceModel::ProtocolType::EnumToString;
}

export namespace ServiceModel::RunAsPolicyTypeEntryPointType
{
    using ::ServiceModel::RunAsPolicyTypeEntryPointType::Enum;
    using enum ::ServiceModel::RunAsPolicyTypeEntryPointType::Enum;
    using ::ServiceModel::RunAsPolicyTypeEntryPointType::WriteToTextWriter;
    using ::ServiceModel::RunAsPolicyTypeEntryPointType::FromString;
    using ::ServiceModel::RunAsPolicyTypeEntryPointType::EnumToString;
}

export namespace ServiceModel::SecurityAccessPolicyTypeResourceType
{
    using ::ServiceModel::SecurityAccessPolicyTypeResourceType::Enum;
    using enum ::ServiceModel::SecurityAccessPolicyTypeResourceType::Enum;
    using ::ServiceModel::SecurityAccessPolicyTypeResourceType::WriteToTextWriter;
    using ::ServiceModel::SecurityAccessPolicyTypeResourceType::FromString;
    using ::ServiceModel::SecurityAccessPolicyTypeResourceType::ToString;
}

export namespace ServiceModel::SecurityPrincipalAccountType
{
    using ::ServiceModel::SecurityPrincipalAccountType::Enum;
    using enum ::ServiceModel::SecurityPrincipalAccountType::Enum;
    using ::ServiceModel::SecurityPrincipalAccountType::WriteToTextWriter;
    using ::ServiceModel::SecurityPrincipalAccountType::FromString;
    using ::ServiceModel::SecurityPrincipalAccountType::ToString;
    using ::ServiceModel::SecurityPrincipalAccountType::Validate;
}

export namespace ServiceModel::ServiceCorrelationScheme
{
    using ::ServiceModel::ServiceCorrelationScheme::Enum;
    using enum ::ServiceModel::ServiceCorrelationScheme::Enum;
    using ::ServiceModel::ServiceCorrelationScheme::WriteToTextWriter;
    using ::ServiceModel::ServiceCorrelationScheme::GetScheme;
    using ::ServiceModel::ServiceCorrelationScheme::ToPublicApi;
    using ::ServiceModel::ServiceCorrelationScheme::FromPublicApi;
}

export namespace ServiceModel::ServicePackageSharingType
{
    using ::ServiceModel::ServicePackageSharingType::Enum;
    using enum ::ServiceModel::ServicePackageSharingType::Enum;
    using ::ServiceModel::ServicePackageSharingType::WriteToTextWriter;
    using ::ServiceModel::ServicePackageSharingType::FromString;
    using ::ServiceModel::ServicePackageSharingType::FromPublic;
    using ::ServiceModel::ServicePackageSharingType::ToPublic;
}

export namespace ServiceModel::WeightType
{
    using ::ServiceModel::WeightType::Enum;
    using enum ::ServiceModel::WeightType::Enum;
    using ::ServiceModel::WeightType::EnumFromString;
    using ::ServiceModel::WeightType::EnumToString;
    using ::ServiceModel::WeightType::WriteToTextWriter;
    using ::ServiceModel::WeightType::GetWeightType;
    using ::ServiceModel::WeightType::ToPublicApi;
    using ::ServiceModel::WeightType::FromPublicApi;
    using ::ServiceModel::WeightType::ToString;
}
