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
#include "ServiceModel/DeployedServiceManifestQueryResult.h"
#include "Hosting2/VersionedApplication.h"
#include "Hosting2/ApplicationManager.h"
#include "Hosting2/ApplicationServiceTypes.h"
#include "Hosting2/ApplicationServiceMap.h"
#include "Hosting2/HostingHelper.h"
#include "Common/FileWriter.h"

export module opensf.hosting.subsystem;

// The importer instantiates the timer owner and application table with delayed parsing.
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(Hosting2::HostingSubsystemHolder const &);
template Hosting2::Application2Holder::RootedObjectHolder(
    Hosting2::Application2 &, Common::ComponentRootSPtr const &);
template Hosting2::ServicePackage2Holder::RootedObjectHolder(
    Hosting2::ServicePackage2 &, Common::ComponentRootSPtr const &);
template class Common::ResourceHolder<Common::HHandler>;
using Applications = std::map<ServiceModel::ApplicationIdentifier, Hosting2::Application2SPtr>;
template Applications::iterator Applications::erase(Applications::const_iterator);
template Applications::size_type Applications::erase(Applications::key_type const &);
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
    using ::Common::ActivityId;
    using ::Common::AsyncFabricComponent;
    using ::Common::ComponentRoot;
    using ::Common::ConfigSettings;
    using ::Common::EventArgs;
    using ::Common::File;
    using ::Common::FileWriter;
    using ::Common::HHandler;
    using ::Common::RootedObject;
    using ::Common::StateMachine;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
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
    using ::ServiceModel::DeployedApplicationQueryResult;
    using ::ServiceModel::DeployedServiceManifestQueryResult;
    using ::ServiceModel::DigestedConfigPackageDescription;
    using ::ServiceModel::Parser;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::ServicePackageActivationContext;
    using ::ServiceModel::ServicePackageDescription;
    using ::ServiceModel::ServicePackageIdentifier;
    using ::ServiceModel::ServicePackageVersion;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceManifestDescription;
    using ::ServiceModel::VersionedServiceTypeIdentifier;
    namespace DeploymentStatus
    {
        using ::ServiceModel::DeploymentStatus::Enum;
        using enum ::ServiceModel::DeploymentStatus::Enum;
    }
    namespace EntryPointType { using ::ServiceModel::EntryPointType::Exe; }
    namespace UpgradeType
    {
        using ::ServiceModel::UpgradeType::Enum;
        using enum ::ServiceModel::UpgradeType::Enum;
    }
}

export namespace Hosting2
{
    using ::Hosting2::Activator;
    using ::Hosting2::Application2;
    using ::Hosting2::Application2Holder;
    using ::Hosting2::Application2SPtr;
    using ::Hosting2::ApplicationDownloadSpecification;
    using ::Hosting2::ApplicationEnvironmentContextSPtr;
    using ::Hosting2::ApplicationHostTerminatedEventArgs;
    using ::Hosting2::ApplicationManager;
    using ::Hosting2::ApplicationMap;
    using ::Hosting2::ApplicationServiceMap;
    using ::Hosting2::ApplicationServiceSPtr;
    using ::Hosting2::ContainerConfigHelper;
    using ::Hosting2::Deactivator;
    using ::Hosting2::EnvironmentManager;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::HostingHelper;
    using ::Hosting2::HostingSubsystem;
    using ::Hosting2::HostingSubsystemHolder;
    using ::Hosting2::IFabricActivatorClientSPtr;
    using ::Hosting2::LocalSecretServiceManager;
    using ::Hosting2::OperationStatus;
    using ::Hosting2::OperationStatusMapSPtr;
    using ::Hosting2::ServicePackage2;
    using ::Hosting2::ServicePackage2Holder;
    using ::Hosting2::ServicePackage2SPtr;
    using ::Hosting2::ServicePackageInstanceContext;
    using ::Hosting2::ServicePackageInstanceIdentifier;
    using ::Hosting2::ServicePackageInstanceEnvironmentContextSPtr;
    using ::Hosting2::ServicePackageInstanceOperation;
    using ::Hosting2::ServicePackageOperation;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::VersionedApplication;
    using ::Hosting2::VersionedApplicationSPtr;
    using ::Hosting2::VersionedServicePackage;
    using ::Hosting2::VersionedServicePackageSPtr;
}
