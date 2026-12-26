module;

#include "ServiceModel/hosting2/HostingTypes.h"

export module opensf.servicemodel.hosting;

// Parse the delayed variadic writer while its argument conversions are visible.
template void Common::TextWriter::Write<std::wstring const &>(Common::StringLiteral, std::wstring const &);

export namespace Common
{
    using ::Common::ActivityDescription;
    using ::Common::DateTime;
    using ::Common::EnvironmentMap;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::ApplicationVersion;
    using ::ServiceModel::ContainerHealthConfigDescription;
    using ::ServiceModel::ContainerLabelDescription;
    using ::ServiceModel::ContainerLogDriverConfigDescription;
    using ::ServiceModel::ContainerVolumeDescription;
    using ::ServiceModel::LogConfigDescription;
    using ::ServiceModel::RepositoryCredentialsDescription;
    using ::ServiceModel::ResourceGovernancePolicyDescription;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::ServicePackageActivationContext;
    using ::ServiceModel::ServicePackageResourceGovernanceDescription;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::StringList;
    using ::ServiceModel::VersionedServiceTypeIdentifier;
}

export namespace Hosting2
{
    using ::Hosting2::ApplicationDownloadSpecification;
    using ::Hosting2::ApplicationHostClosedEventArgs;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::CodePackageEventProperties;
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
