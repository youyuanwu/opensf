module;

#include "Common/TextTraceWriter.h"
#include "Common/Environment.h"
#include "ServiceModel/hosting2/HostingTypes.h"
#include "ServiceModel/CodePackageIdentifier.h"
#include "ServiceModel/VersionedApplicationIdentifier.h"
#include "ServiceModel/VersionedServicePackageIdentifier.h"

export module opensf.servicemodel.hosting;
import std;

// Parse the delayed variadic writer while its argument conversions are visible.
template void Common::TextTraceWriter::operator()(Common::StringLiteral, Common::StringLiteral, std::wstring const &) const;
template void Common::TextWriter::Write<std::wstring const &>(Common::StringLiteral, std::wstring const &);
template void Common::TraceEvent::AddEventField<std::wstring>(std::string &, std::string const &, size_t &);
template void Common::TraceNoise(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    Common::StringLiteral const &, std::wstring const &);
template std::wstring & Common::EnvironmentMap::operator[](std::wstring const &);
template Common::EnvironmentMap::const_iterator Common::EnvironmentMap::find(std::wstring const &) const;
template void Common::StringUtility::Split(
    std::wstring const &, std::vector<std::wstring> &, std::wstring const &, bool);

export namespace Common
{
    using ::Common::ActivityDescription;
    using ::Common::DateTime;
    using ::Common::Environment;
    using ::Common::EnvironmentMap;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::ApplicationVersion;
    using ::ServiceModel::CodePackageIdentifier;
    using ::ServiceModel::ContainerHealthConfigDescription;
    using ::ServiceModel::ContainerLabelDescription;
    using ::ServiceModel::ContainerLogDriverConfigDescription;
    using ::ServiceModel::ContainerVolumeDescription;
    using ::ServiceModel::LogConfigDescription;
    using ::ServiceModel::RepositoryCredentialsDescription;
    using ::ServiceModel::ResourceGovernancePolicyDescription;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::ServicePackageActivationContext;
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::ServicePackageResourceGovernanceDescription;
    using ::ServiceModel::ServicePackageVersion;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::StringList;
    using ::ServiceModel::VersionedApplicationIdentifier;
    using ::ServiceModel::VersionedServicePackageIdentifier;
    using ::ServiceModel::VersionedServiceTypeIdentifier;
}

export namespace ServiceModel::ServicePackageActivationMode
{
    using ::ServiceModel::ServicePackageActivationMode::Enum;
    using enum ::ServiceModel::ServicePackageActivationMode::Enum;
    using ::ServiceModel::ServicePackageActivationMode::Trace;
    using ::ServiceModel::ServicePackageActivationMode::WriteToTextWriter;
    using ::ServiceModel::ServicePackageActivationMode::FromPublicApi;
    using ::ServiceModel::ServicePackageActivationMode::ToPublicApi;
}

export namespace Hosting2
{
    using ::Hosting2::ApplicationDownloadSpecification;
    using ::Hosting2::ApplicationHostClosedEventArgs;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::CodePackageEventProperties;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::ServicePackageInstanceIdentifier;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::ContainerActivationArgs;
    using ::Hosting2::ContainerApiExecutionArgs;
    using ::Hosting2::ContainerApiExecutionResponse;
    using ::Hosting2::ContainerDeactivationArgs;
    using ::Hosting2::ContainerDescription;
    using ::Hosting2::ContainerEventDescription;
    using ::Hosting2::ContainerEventNotification;
    using ::Hosting2::ContainerImageDescription;
    using ::Hosting2::ContainerNetworkConfigDescription;
    using ::Hosting2::ContainerPodDescription;
    using ::Hosting2::ContainerUpdateRoutesRequest;
    using ::Hosting2::PodPortMapping;
    using ::Hosting2::ProcessDebugParameters;
    using ::Hosting2::ProcessDebugParametersJson;
    using ::Hosting2::ProcessDescription;
    using ::Hosting2::RuntimeClosedEventArgs;
    using ::Hosting2::SendAvailableContainerImagesEventArgs;
    using ::Hosting2::ServicePackageDownloadSpecification;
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

export namespace Hosting2::ContainerEventType
{
    using ::Hosting2::ContainerEventType::Enum;
    using enum ::Hosting2::ContainerEventType::Enum;
    using ::Hosting2::ContainerEventType::Trace;
}
