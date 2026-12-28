module;

#include "../common/AsyncCallback.h"
#include "Hosting2/InProcessHostTypes.h"
#include "Hosting2/ApplicationHostManagerTypes.h"
#include "Hosting2/ActivationContextTypes.h"
#include <FabricRuntime_.h>
#include "Common/AsyncOperationWaiter.h"
#include "Hosting2/CodePackageActivationId.h"
#include "Hosting2/ApplicationHostCodePackageOperationRequest.h"
#include "Hosting2/ApplicationHostCodePackageOperationReply.h"
#include "Hosting2/ActivateCodePackageRequest.h"
#include "Hosting2/ActivateCodePackageReply.h"
#include "Hosting2/DeactivateCodePackageRequest.h"
#include "Hosting2/DeactivateCodePackageReply.h"
#include "Hosting2/CodePackageTerminationNotificationRequest.h"
#include "Hosting2/ComCodePackageActivationContext.h"
#include "Hosting2/ComApplicationHostCodePackageActivator.h"
#include "Hosting2/ApplicationHostContainer.h"
#include "Hosting2/GuestServiceTypeHostManager.h"
#include "Hosting2/ComProxyCodePackageHost.h"
#include "Hosting2/ComProxyStatefulServiceFactory.h"
#include "Hosting2/ComProxyStatelessServiceFactory.h"
#include "Hosting2/MultiCodePackageApplicationHost.h"
#include "Hosting2/SingleCodePackageApplicationHost.h"
#include "Hosting2/NonActivatedApplicationHost.h"
#include "Hosting2/RegisterServiceTypeRequest.h"
#include "Hosting2/RegisterServiceTypeReply.h"
#include "Hosting2/ServiceFactoryRegistration.h"
#include "Hosting2/ServiceFactoryRegistrationTable.h"
#include "Hosting2/ServiceFactoryManager.h"
#include "Hosting2/ComFabricRuntime.h"
#include "Common/Threadpool.h"
#include "Common/TraceSession.h"
#include "Common/Environment.h"
#include "Common/ContainerEnvironment.h"
#include "Common/CryptoUtility.h"
#include "Common/FabricNodeConfig.h"
#include "Common/IpUtility.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/Parser.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "client/HealthReportingTransport.h"
#include "client/IpcHealthReportingClient.h"

export module opensf.hosting.hosts;

// Keep the host owners and the trace writers visible during delayed template parsing.
template std::weak_ptr<Common::ComponentRoot> & std::weak_ptr<Common::ComponentRoot>::operator=(
    std::shared_ptr<Common::ComponentRoot> const &) noexcept;
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;
template Hosting2::ApplicationHostSPtr & Hosting2::ApplicationHostSPtr::operator=(
    std::shared_ptr<Hosting2::NonActivatedApplicationHost> &&);
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(Hosting2::HostingSubsystemHolder const &);
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(
    Hosting2::HostingSubsystem &, Common::ComponentRootSPtr const &);
using GuestHostMap = std::map<std::wstring, Hosting2::GuestServiceTypeHostSPtr,
    Common::IsLessCaseInsensitiveComparer<std::wstring>>;
template GuestHostMap::iterator GuestHostMap::erase(GuestHostMap::iterator);
template Common::Global<Hosting2::ApplicationHostContainer> Common::make_global<Hosting2::ApplicationHostContainer>();
template Common::ComPointer<IFabricAsyncOperationContext>::ComPointer(IUnknown *, REFIID) noexcept;
using RuntimePointer = Common::ComPointer<Hosting2::ComFabricRuntime>;
template RuntimePointer const & RuntimePointer::operator=(RuntimePointer const &) noexcept;
template class Hosting2::PackageChangeHandler<IFabricCodePackageChangeHandler>;
template class Hosting2::PackageChangeHandler<IFabricConfigurationPackageChangeHandler>;
template class Hosting2::PackageChangeHandler<IFabricDataPackageChangeHandler>;
using PackageSettings = Hosting2::CodePackageActivationContext::ConfigSettingsMap;
template void PackageSettings::swap(PackageSettings &);
template PackageSettings::const_iterator PackageSettings::find(std::wstring const &) const;
template Common::RootedObjectHolder<Hosting2::MultiCodePackageApplicationHost>::RootedObjectHolder(
    Hosting2::MultiCodePackageApplicationHost &, Common::ComponentRootSPtr const &);
template Common::ComPointer<IFabricRuntime>::ComPointer(
    Common::ComPointer<Hosting2::ComFabricRuntime> const &, REFIID) noexcept;
using GuestActivationManager = Common::ComPointer<Hosting2::ComGuestServiceCodePackageActivationManager>;
template GuestActivationManager const & GuestActivationManager::operator=(GuestActivationManager &&) noexcept;
template Common::ComPointer<IFabricProcessExitHandler>::ComPointer(
    Common::ComPointer<IFabricProcessExitHandler> const &) noexcept;
template Common::ComPointer<IFabricProcessExitHandler>::ComPointer(
    Common::ComPointer<IFabricProcessExitHandler> &&) noexcept;
template void Common::ComPointer<Hosting2::IGuestServiceInstance>::SetAndAddRef(
    Hosting2::IGuestServiceInstance *) noexcept;
template void Common::TraceNoise(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    std::wstring const &, Common::StringLiteral const &, std::wstring const &);
template void Common::TextTraceWriter::operator()(
    Common::StringLiteral, Common::StringLiteral, std::wstring const &) const;
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, Common::StringLiteral const &,
    std::wstring const &, Common::ErrorCode const &) const;

// Instantiate IPC serialization where the message bodies and headers are complete.
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActorHeader const &);
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActionHeader const &);
template Transport::Message::Message(Hosting2::ApplicationHostCodePackageOperationRequest const &, bool);
template Transport::Message::Message(Hosting2::RegisterServiceTypeRequest const &, bool);
template Transport::Message::Message(Hosting2::ActivateCodePackageReply const &, bool);
template Transport::Message::Message(Hosting2::DeactivateCodePackageReply const &, bool);
template Transport::Message::Message(Hosting2::CodePackageTerminationNotificationRequest const &, bool);
template bool Transport::Message::GetBody(Hosting2::ApplicationHostCodePackageOperationReply &);
template bool Transport::Message::GetBody(Hosting2::RegisterServiceTypeReply &);
template bool Transport::Message::GetBody(Hosting2::ActivateCodePackageRequest &);
template bool Transport::Message::GetBody(Hosting2::DeactivateCodePackageRequest &);

export using ::KtlSystem;
export using ::IFabricCodePackageActivationContext;
export using ::IFabricCodePackageActivator;
export using ::IFabricCodePackageEventHandler;
export using ::IFabricCodePackageHost;
export using ::IFabricProcessExitHandler;
export using ::IFabricRuntime;
export using ::IFabricStatefulServiceFactory;
export using ::IFabricStatelessServiceFactory;
export using ::IID_IFabricCodePackageActivationContext;
export using ::IID_IFabricRuntime;

export namespace Common
{
    using ::Common::ActivityDescription;
    using ::Common::ActivityId;
    namespace ActivityType { using ::Common::ActivityType::Enum; }
    using ::Common::AsyncOperationWaiter;
    using ::Common::CertContextUPtr;
    using ::Common::ComPointer;
    using ::Common::ConfigSettings;
    using ::Common::CryptoUtility;
    using ::Common::Environment;
    using ::Common::FabricComponentState;
    using ::Common::FabricNodeConfig;
    using ::Common::FabricNodeConfigSPtr;
    using ::Common::IPPrefix;
    using ::Common::LargeInteger;
    namespace IpUtility
    {
        using ::Common::IpUtility::GetFirstNonLoopbackAddress;
        using ::Common::IpUtility::GetIpAddressesPerAdapter;
    }
    using ::Common::Path;
    using ::Common::PCCertContext;
    using ::Common::RootedObjectHolder;
    using ::Common::StringCollection;
    using ::Common::Threadpool;
    using ::Common::TraceSession;
}

export namespace Client
{
    using ::Client::IpcHealthReportingClientSPtr;
}

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::IpcReceiverContextUPtr;
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
    namespace Actor
    {
        using ::Transport::Actor::ApplicationHostManager;
        using ::Transport::Actor::FabricRuntimeManager;
    }
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::ApplicationPackageDescription;
    using ::ServiceModel::CodePackageDescription;
    using ::ServiceModel::ConfigPackageDescription;
    using ::ServiceModel::DataPackageDescription;
    using ::ServiceModel::DigestedCodePackageDescription;
    using ::ServiceModel::DigestedConfigPackageDescription;
    using ::ServiceModel::DigestedDataPackageDescription;
    using ::ServiceModel::EndpointDescription;
    using ::ServiceModel::HealthInformation;
    using ::ServiceModel::HealthReport;
    using ::ServiceModel::HealthReportSendOptions;
    using ::ServiceModel::HealthReportSendOptionsUPtr;
    using ::ServiceModel::Parser;
    using ::ServiceModel::PrincipalsDescription;
    using ::ServiceModel::RolloutVersion;
    using ::ServiceModel::ServiceGroupTypeDescription;
    using ::ServiceModel::ServiceManifestDescription;
    using ::ServiceModel::ServicePackageDescription;
    using ::ServiceModel::ServiceTypeDescription;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::StringList;
    using ::ServiceModel::SystemServiceApplicationNameHelper;
}

export namespace Hosting2::ApplicationHostType
{
    using ::Hosting2::ApplicationHostType::Activated_MultiCodePackage;
    using ::Hosting2::ApplicationHostType::Activated_SingleCodePackage;
    using ::Hosting2::ApplicationHostType::NonActivated;
}

export namespace Hosting2::CodePackageEventType
{
    using ::Hosting2::CodePackageEventType::Started;
    using ::Hosting2::CodePackageEventType::Stopped;
    using ::Hosting2::CodePackageEventType::Terminated;
}

export namespace Hosting2::ApplicationHostCodePackageOperationType
{
    using ::Hosting2::ApplicationHostCodePackageOperationType::Enum;
    using enum ::Hosting2::ApplicationHostCodePackageOperationType::Enum;
}

export namespace Hosting2
{
    using ::Hosting2::ActivateCodePackageReply;
    using ::Hosting2::ActivateCodePackageRequest;
    using ::Hosting2::ApplicationHost;
    using ::Hosting2::ApplicationHostCodePackageActivator;
    using ::Hosting2::ApplicationHostCodePackageActivatorSPtr;
    using ::Hosting2::ApplicationHostCodePackageOperationReply;
    using ::Hosting2::ApplicationHostCodePackageOperationRequest;
    using ::Hosting2::ApplicationHostContainer;
    using ::Hosting2::ApplicationHostContext;
    using ::Hosting2::ApplicationHostManagerUPtr;
    using ::Hosting2::ApplicationHostSPtr;
    using ::Hosting2::CodePackageActivationContext;
    using ::Hosting2::CodePackageActivationContextSPtr;
    using ::Hosting2::CodePackageActivationId;
    using ::Hosting2::CodePackageContext;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::CodePackageEventProperties;
    using ::Hosting2::CodePackageEventTracker;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::CodePackageTerminationNotificationRequest;
    using ::Hosting2::ComApplicationHostCodePackageActivator;
    using ::Hosting2::ComCodePackageActivationContext;
    using ::Hosting2::ComFabricRuntime;
    using ::Hosting2::ComGuestServiceCodePackageActivationManager;
    using ::Hosting2::ComProxyStatefulServiceFactory;
    using ::Hosting2::ComProxyStatefulServiceFactorySPtr;
    using ::Hosting2::ComProxyStatelessServiceFactory;
    using ::Hosting2::ComProxyStatelessServiceFactorySPtr;
    using ::Hosting2::DeactivateCodePackageReply;
    using ::Hosting2::DeactivateCodePackageRequest;
    using ::Hosting2::FabricNodeContextSPtr;
    using ::Hosting2::FabricRuntimeContext;
    using ::Hosting2::FabricRuntimeContextUPtr;
    using ::Hosting2::FabricRuntimeImpl;
    using ::Hosting2::FabricRuntimeImplSPtr;
    using ::Hosting2::GuestServiceTypeHost;
    using ::Hosting2::GuestServiceTypeHostManager;
    using ::Hosting2::GuestServiceTypeHostSPtr;
    using ::Hosting2::GuestServiceTypeInfo;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::HostingSubsystem;
    using ::Hosting2::HostingSubsystemHolder;
    using ::Hosting2::InProcessApplicationHost;
    using ::Hosting2::InProcessApplicationHostSPtr;
    using ::Hosting2::ITentativeApplicationHostCodePackageActivator;
    using ::Hosting2::ITentativeCodePackageActivationContext;
    using ::Hosting2::MultiCodePackageApplicationHost;
    using ::Hosting2::NodeHostProcessClosedEventArgs;
    using ::Hosting2::NonActivatedApplicationHost;
    using ::Hosting2::PackageChangeHandler;
    using ::Hosting2::RegisterServiceTypeReply;
    using ::Hosting2::RegisterServiceTypeRequest;
    using ::Hosting2::ServiceFactoryManager;
    using ::Hosting2::ServiceFactoryRegistration;
    using ::Hosting2::ServiceFactoryRegistrationSPtr;
    using ::Hosting2::ServiceFactoryRegistrationTable;
    using ::Hosting2::ServicePackageInstanceIdentifier;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::SingleCodePackageApplicationHost;

    inline bool TryGetContainerNetworkingMode(std::wstring & mode)
    {
        return Common::Environment::GetEnvironmentVariable(
            Common::ContainerEnvironment::ContainerNetworkingModeEnvironmentVariable, mode, Common::NOTHROW());
    }

    inline Common::ComPointer<ComGuestServiceCodePackageActivationManager> CreateGuestActivationManager(
        GuestServiceTypeHost & host)
    {
        return Common::make_com<ComGuestServiceCodePackageActivationManager>(host);
    }
}
