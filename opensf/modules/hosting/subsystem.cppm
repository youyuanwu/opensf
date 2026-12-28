module;

#include "../common/AsyncCallback.h"
#include "Common/ConfigSettings.h"
#include "Hosting2/HostingSubsystemTypes.h"
#include "Hosting2/HostContextTypes.h"
#include "Hosting2/FabricActivatorClientTypes.h"
#include "Hosting2/ApplicationTypes.h"
#include "Hosting2/CodePackageInstanceTypes.h"
#include "Hosting2/RuntimeManagerTypes.h"
#include "Hosting2/ServicePackageTypes.h"
#include "Hosting2/VersionedServicePackage.h"
#include "Common/TimeoutHelper.h"
#include "Hosting2/ServicePackageEnvironmentContext.h"
#include "Hosting2/EnvironmentManager.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/management/ImageStore/CopyFlag.h"
#include "Management/ImageStore/IImageStore.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/management/CentralSecretService/SecretReference.h"
#include "ServiceModel/management/CentralSecretService/SecretReferencesDescription.h"
#include "ServiceModel/management/CentralSecretService/GetSecretsDescription.h"
#include "ServiceModel/management/CentralSecretService/Secret.h"
#include "ServiceModel/management/CentralSecretService/SecretsDescription.h"
#include "api/definitions/ISecretStoreClient.h"
#include "Hosting2/LocalSecretServiceManager.h"
#include "ServiceModel/Parser.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "Management/CentralSecretService/CentralSecretServiceConfig.h"
#include "Hosting2/ContainerConfigHelper.h"
#include "Hosting2/ApplicationMap.h"
#include "Hosting2/OperationStatus.h"
#include "Hosting2/OperationStatusMap.h"
#include "Hosting2/PendingOperationMap.h"
#include "Hosting2/Activator.h"
#include "Hosting2/Deactivator.h"
#include "Hosting2/DownloadManager.h"
#include "Hosting2/ApplicationHostTerminatedEventArgs.h"
#include "ServiceModel/DeploymentStatus.h"
#include "ServiceModel/IPageContinuationToken.h"
#include "ServiceModel/QueryResultMacroDefinitions.h"
#include "ServiceModel/ServicePackageUpgradeSpecification.h"
#include "ServiceModel/ServiceTypeRemovalSpecification.h"
#include "ServiceModel/ApplicationUpgradeSpecification.h"
#include "ServiceModel/DeployedApplicationQueryResult.h"
#include "ServiceModel/HostType.h"
#include "ServiceModel/HostIsolationMode.h"
#include "ServiceModel/DeployedCodePackageQueryResult.h"
#include "ServiceModel/DeployedServiceManifestQueryResult.h"
#include "Hosting2/VersionedApplication.h"
#include "Hosting2/ApplicationManager.h"
#include "Hosting2/ApplicationServiceTypes.h"
#include "Hosting2/ApplicationServiceMap.h"
#include "Hosting2/HostingHelper.h"
#include "Hosting2/HostingHealthManager.h"
#include "Hosting2/ServicePackageMap.h"
#include "Hosting2/ApplicationPrincipalTypes.h"
#include "Hosting2/EndpointProviderTypes.h"
#include "Hosting2/PrincipalsProviderContext.h"
#include "Hosting2/ApplicationEnvironmentContext.h"
#include "Hosting2/CertificateAccessDescription.h"
#include "Hosting2/LocalResourceManager.h"
#include "Hosting2/ApplicationHostCodePackageOperationRequest.h"
#include "Hosting2/ContainerHealthCheckStatusChangeNotification.h"
#include "Hosting2/DnsServiceEnvironmentManager.h"
#include "Common/AccountHelper.h"
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/FileWriter.h"
#include "Common/SecurityUtility.h"
#include "Common/AccessToken.h"
#include "ServiceModel/ServiceModelPointers.h"
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#include "Management/FileStoreService/Utility.h"
#include "Management/FileStoreService/Constants.h"
#include "Management/FileStoreService/FileStoreServiceConfig.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "OneboxHostingConfig.h"

export module opensf.hosting.subsystem;

// The importer instantiates the timer owner and application table with delayed parsing.
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(Hosting2::HostingSubsystemHolder const &);
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(
    Hosting2::HostingSubsystem &, Common::ComponentRootSPtr const &);
template Hosting2::Application2Holder::RootedObjectHolder(
    Hosting2::Application2 &, Common::ComponentRootSPtr const &);
template Hosting2::ServicePackage2Holder::RootedObjectHolder(
    Hosting2::ServicePackage2 &, Common::ComponentRootSPtr const &);
template Hosting2::VersionedServicePackageHolder::RootedObjectHolder(
    Hosting2::VersionedServicePackage &, Common::ComponentRootSPtr const &);
template Hosting2::CodePackageHolder::RootedObjectHolder(
    Hosting2::CodePackage &, Common::ComponentRootSPtr const &);
template class Common::ResourceHolder<Common::HHandler>;
using Applications = std::map<ServiceModel::ApplicationIdentifier, Hosting2::Application2SPtr>;
template Applications::iterator Applications::erase(Applications::const_iterator);
template Applications::size_type Applications::erase(Applications::key_type const &);
template Hosting2::CodePackageMap::iterator Hosting2::CodePackageMap::erase(Hosting2::CodePackageMap::iterator);
template Hosting2::CodePackageMap::map(Hosting2::CodePackageMap const &);
template Hosting2::CodePackageMap::const_iterator Hosting2::CodePackageMap::find(std::wstring const &) const;
template void Common::TraceError(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    Common::StringLiteral const &, std::wstring const &, Common::ErrorCode const &);
template void Common::TraceNoise(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    Common::StringLiteral const &, std::wstring const &, std::wstring const &);
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, std::wstring const &, Common::StringLiteral const &,
    Common::ErrorCode const &, ServiceModel::ApplicationIdentifier const &, ServiceModel::ApplicationVersion const &) const;
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, std::wstring const &) const;

export namespace Common
{
    using ::Common::AccountHelper;
    using ::Common::ActivityId;
    using ::Common::AsyncAutoResetEvent;
    using ::Common::AsyncFabricComponent;
    using ::Common::BufferedSid;
    using ::Common::CommonConfig;
    using ::Common::ComponentRoot;
    using ::Common::ConfigSettings;
    using ::Common::Directory;
    using ::Common::Environment;
    using ::Common::EventArgs;
    using ::Common::FabricComponent;
    using ::Common::FabricComponentState;
    using ::Common::File;
    using ::Common::FileChangeMonitor2;
    using ::Common::FileChangeMonitor2SPtr;
    using ::Common::FileWriter;
    using ::Common::HHandler;
    using ::Common::Path;
    using ::Common::RootedObject;
    using ::Common::SidSPtr;
    using ::Common::StateMachine;
    using ::Common::Threadpool;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
    namespace SystemHealthReportCode
    {
        using ::Common::SystemHealthReportCode::Enum;
        using ::Common::SystemHealthReportCode::Hosting_ActivationFailed;
        using ::Common::SystemHealthReportCode::Hosting_ApplicationActivated;
        using ::Common::SystemHealthReportCode::Hosting_CodePackageActivated;
        using ::Common::SystemHealthReportCode::Hosting_CodePackageActivationError;
        using ::Common::SystemHealthReportCode::Hosting_CodePackageActivationWarning;
        using ::Common::SystemHealthReportCode::Hosting_DockerHealthCheckStatusHealthy;
        using ::Common::SystemHealthReportCode::Hosting_DockerHealthCheckStatusUnhealthy;
        using ::Common::SystemHealthReportCode::Hosting_ServicePackageActivated;
    }
}

export namespace Management::FileStoreService
{
    using ::Management::FileStoreService::Constants;
    using ::Management::FileStoreService::FileStoreServiceConfig;
    using ::Management::FileStoreService::Utility;
}

export namespace Management::CentralSecretService
{
    using ::Management::CentralSecretService::CentralSecretServiceConfig;
    using ::Management::CentralSecretService::GetSecretsDescription;
    using ::Management::CentralSecretService::Secret;
    using ::Management::CentralSecretService::SecretReference;
    using ::Management::CentralSecretService::SecretsDescription;
}

export namespace Management::ImageModel
{
    using ::Management::ImageModel::RunLayoutSpecification;
}

export namespace Management::ImageStore
{
    using ::Management::ImageStore::ImageStoreUPtr;
    namespace CopyFlag { using ::Management::ImageStore::CopyFlag::Enum; }
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::ApplicationPackageDescription;
    using ::ServiceModel::ApplicationUpgradeSpecification;
    using ::ServiceModel::ApplicationVersion;
    using ::ServiceModel::CodePackageEntryPoint;
    using ::ServiceModel::CodePackageEntryPointStatistics;
    using ::ServiceModel::ContainerHealthConfigDescription;
    using ::ServiceModel::ContainerPoliciesDescription;
    using ::ServiceModel::DeployedApplicationQueryResult;
    using ::ServiceModel::DeployedCodePackageQueryResult;
    using ::ServiceModel::DeployedServiceManifestQueryResult;
    using ::ServiceModel::DigestedCodePackageDescription;
    using ::ServiceModel::DigestedConfigPackageDescription;
    using ::ServiceModel::EntryPointDescription;
    using ::ServiceModel::Parser;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::RunAsPolicyDescription;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::ServicePackageActivationContext;
    using ::ServiceModel::ServicePackageDescription;
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::ServicePackageVersion;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceManifestDescription;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
    using ::ServiceModel::VersionedServiceTypeIdentifier;
    namespace DeploymentStatus
    {
        using ::ServiceModel::DeploymentStatus::Enum;
        using enum ::ServiceModel::DeploymentStatus::Enum;
    }
    namespace EntryPointStatus
    {
        using ::ServiceModel::EntryPointStatus::Enum;
        using enum ::ServiceModel::EntryPointStatus::Enum;
    }
    namespace EntryPointType
    {
        using ::ServiceModel::EntryPointType::Enum;
        using enum ::ServiceModel::EntryPointType::Enum;
    }
    namespace ExeHostWorkingFolder { using ::ServiceModel::ExeHostWorkingFolder::Work; }
    namespace GrantAccessType { using ::ServiceModel::GrantAccessType::Enum; }
    namespace HostType
    {
        using ::ServiceModel::HostType::Enum;
        using ::ServiceModel::HostType::ContainerHost;
        using ::ServiceModel::HostType::FromEntryPointType;
    }
    namespace HostIsolationMode
    {
        using ::ServiceModel::HostIsolationMode::Enum;
        using ::ServiceModel::HostIsolationMode::None;
        using ::ServiceModel::HostIsolationMode::FromContainerIsolationMode;
    }
    namespace ProtocolType
    {
        using ::ServiceModel::ProtocolType::Udp;
        using ::ServiceModel::ProtocolType::Tcp;
        using ::ServiceModel::ProtocolType::EnumToString;
    }
    namespace UpgradeType
    {
        using ::ServiceModel::UpgradeType::Enum;
        using enum ::ServiceModel::UpgradeType::Enum;
    }
}

export namespace Hosting2::CodePackageEventType
{
    using ::Hosting2::CodePackageEventType::Started;
    using ::Hosting2::CodePackageEventType::StartFailed;
    using ::Hosting2::CodePackageEventType::Stopped;
    using ::Hosting2::CodePackageEventType::Terminated;
}

export namespace Hosting2::OperationState
{
    using ::Hosting2::OperationState::Completed;
    using ::Hosting2::OperationState::InProgress;
}

export namespace Hosting2
{
    inline constexpr uint32 GenericAllAccess = GENERIC_ALL;
    inline constexpr uint32 ShareReadExecuteAccess = GENERIC_READ | GENERIC_EXECUTE;
    inline constexpr uint32 FileReadAccess = FILE_GENERIC_READ;
    inline constexpr uint32 FileAllAccess = FILE_ALL_ACCESS;
    inline constexpr auto AnonymousSidType = WELL_KNOWN_SID_TYPE::WinAnonymousSid;
    inline constexpr auto EveryoneSidType = WELL_KNOWN_SID_TYPE::WinWorldSid;

    using ::Hosting2::Activator;
    using ::Hosting2::Application2;
    using ::Hosting2::Application2Holder;
    using ::Hosting2::Application2SPtr;
    using ::Hosting2::ApplicationDownloadSpecification;
    using ::Hosting2::ApplicationEnvironmentContextSPtr;
    using ::Hosting2::ApplicationHostCodePackageOperationRequest;
    using ::Hosting2::ApplicationHostContext;
    using ::Hosting2::ApplicationHostTerminatedEventArgs;
    using ::Hosting2::ApplicationManager;
    using ::Hosting2::ApplicationMap;
    using ::Hosting2::ApplicationPrincipals;
    using ::Hosting2::ApplicationServiceMap;
    using ::Hosting2::ApplicationServiceSPtr;
    using ::Hosting2::CaseInsensitiveStringSet;
    using ::Hosting2::CertificateAccessDescription;
    using ::Hosting2::CodePackage;
    using ::Hosting2::CodePackageActivationId;
    using ::Hosting2::CodePackageActivationIdUPtr;
    using ::Hosting2::CodePackageContext;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::CodePackageEventProperties;
    using ::Hosting2::CodePackageHolder;
    using ::Hosting2::CodePackageInstance;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::CodePackageInstanceSPtr;
    using ::Hosting2::CodePackageMap;
    using ::Hosting2::CodePackageRuntimeInformationSPtr;
    using ::Hosting2::CodePackageSPtr;
    using ::Hosting2::ContainerConfigHelper;
    using ::Hosting2::ContainerHealthStatusInfo;
    using ::Hosting2::Deactivator;
    using ::Hosting2::EnvironmentManager;
    using ::Hosting2::EnvironmentManagerUPtr;
    using ::Hosting2::FabricRuntimeManagerUPtr;
    using ::Hosting2::GuestServiceTypeInfo;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::HostingHealthManagerUPtr;
    using ::Hosting2::HostingHelper;
    using ::Hosting2::HostingSubsystem;
    using ::Hosting2::HostingSubsystemHolder;
    using ::Hosting2::IFabricActivatorClientSPtr;
    using ::Hosting2::LocalResourceManagerUPtr;
    using ::Hosting2::LocalSecretServiceManager;
    using ::Hosting2::OneboxHostingConfig;
    using ::Hosting2::OperationStatus;
    using ::Hosting2::OperationStatusMap;
    using ::Hosting2::OperationStatusMapSPtr;
    using ::Hosting2::PendingOperationMap;
    using ::Hosting2::ProcessDebugParameters;
    using ::Hosting2::SecurityPrincipalInformationSPtr;
    using ::Hosting2::ServicePackage2;
    using ::Hosting2::ServicePackage2Holder;
    using ::Hosting2::ServicePackage2Map;
    using ::Hosting2::ServicePackage2SPtr;
    using ::Hosting2::ServicePackageInstanceContext;
    using ::Hosting2::ServicePackageInstanceIdentifier;
    using ::Hosting2::ServicePackageInstanceEnvironmentContextSPtr;
    using ::Hosting2::ServicePackageInstanceOperation;
    using ::Hosting2::ServicePackageOperation;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::ServiceTypeStateManagerUPtr;
    using ::Hosting2::StartCallback;
    using ::Hosting2::TerminationCallback;
    using ::Hosting2::VersionedApplication;
    using ::Hosting2::VersionedApplicationSPtr;
    using ::Hosting2::VersionedServicePackage;
    using ::Hosting2::VersionedServicePackageHolder;
    using ::Hosting2::VersionedServicePackageSPtr;
}
