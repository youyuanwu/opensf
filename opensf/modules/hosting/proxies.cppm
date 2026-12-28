module;

#include "../common/AsyncCallback.h"
#include "Common/ConfigSettings.h"
#include "Hosting2/ApplicationHostProxyTypes.h"
#include "Hosting2/FabricActivatorClientTypes.h"
#include "Hosting2/SingleCodePackageApplicationHostProxy.h"
#include "Hosting2/ApplicationHostCodePackageOperationRequest.h"
#include "Hosting2/CodePackageEventNotificationRequest.h"
#include "Hosting2/CodePackageEventNotificationReply.h"
#include "Hosting2/ContainerHealthCheckStatusChangeNotification.h"
#include "Hosting2/ContainerHelper.h"
#include "Hosting2/ContainerLogDriverConfig.h"
#include "Hosting2/HostingHelper.h"
#include "Hosting2/LocalResourceManager.h"
#include "Hosting2/EndpointProviderTypes.h"
#include "Hosting2/GuestServiceTypeHostManager.h"
#include "Hosting2/ProcessActivator.Linux.h"
#include "Hosting2/VersionedServicePackage.h"
#include "Hosting2/UpdateCodePackageContextRequest.h"
#include "Hosting2/UpdateCodePackageContextReply.h"
#include "Hosting2/ActivateCodePackageRequest.h"
#include "Hosting2/ActivateCodePackageReply.h"
#include "Hosting2/DeactivateCodePackageRequest.h"
#include "Hosting2/DeactivateCodePackageReply.h"
#include "Common/AsyncWaitHandle.h"
#include "Common/ProcessUtility.h"
#include "Common/ComProxyConfigStore.h"
#include "Common/CryptoUtility.Linux.h"
#include "Common/Environment.h"
#include "Common/Directory.h"
#include "Common/FabricEnvironment.h"
#include "Common/File.h"
#include "Common/FileWriter.h"
#include "Common/IpUtility.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "Management/DnsService/config/DnsServiceConfig.h"
#include "Management/ResourceMonitor/config/ResourceMonitorServiceConfig.h"
#include "ServiceModel/management/ResourceMonitor/ApplicationHostEvent.h"
#include "ServiceModel/management/ResourceMonitor/HostUpdateRM.h"
#include "Hosting2/ApplicationHostActivationTable.h"
#include "Hosting2/RuntimeManagerTypes.h"
#include "Hosting2/ApplicationManager.h"
#include "Hosting2/ApplicationHostRegistrationStatus.h"
#include "Hosting2/ApplicationHostRegistration.h"
#include "Hosting2/ApplicationHostRegistrationTable.h"
#include "Hosting2/ApplicationHostTerminatedEventArgs.h"
#include "Hosting2/ContainerHealthCheckStatusChangedEventArgs.h"
#include "Hosting2/HostRegistrationMessages.h"
#include "Hosting2/RuntimeRegistrationTable.h"
#include "Hosting2/RuntimeRegistration.h"
#include "Hosting2/ServiceTypeRegistrationHelper.h"
#include "Hosting2/HostingHealthManager.h"
#include "Hosting2/EventDispatcher.h"
#include "ServiceModel/DeployedServiceTypeQueryResult.h"
#include "ServiceModel/reliability/failover/ServiceDescriptionTypes.h"
#include "ServiceModel/ClientServerMessageBody.h"
#include "ServiceModel/HealthReportTypes.h"
#include "ServiceModel/HealthAttributeNames.h"
#include "ServiceModel/HealthReportSendOptions.h"
#include "ServiceModel/management/HealthManager/SequenceStreamId.h"
#include "ServiceModel/management/HealthManager/SequenceStreamInformation.h"
#include "ServiceModel/management/HealthManager/GetSequenceStreamProgressMessageBody.h"
#include "ServiceModel/management/HealthManager/ReportHealthMessageBody.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMonitorServiceRegistration.h"
#include "ServiceModel/management/ResourceMonitor/ResourceMonitorServiceRegistrationResponse.h"
#include "client/ClientServerTransport/ClientServerRequestMessage.h"
#include "client/ClientServerTransport/HealthManagerTcpMessage.h"
#include "client/ClientConfig.h"
#include "client/HealthReportingTransport.h"
#include "client/INotificationClientSettings.h"
#include "client/FabricClientInternalSettingsHolder.h"
#include "client/HealthReportingComponent.h"
#include "Hosting2/ApplicationHostCodePackageOperationReply.h"
#include "Hosting2/CodePackageTerminationNotificationRequest.h"

export module opensf.hosting.proxies;

template std::weak_ptr<Common::ComponentRoot> & std::weak_ptr<Common::ComponentRoot>::operator=(
    std::shared_ptr<Common::ComponentRoot> const &) noexcept;
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(Hosting2::HostingSubsystemHolder const &);
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(
    Hosting2::HostingSubsystem &, Common::ComponentRootSPtr const &);
template class Common::ResourceHolder<Common::HHandler>;
template Hosting2::HostProxyMap::iterator Hosting2::HostProxyMap::erase(Hosting2::HostProxyMap::iterator);
using SettingsMap = std::map<std::wstring, std::wstring>;
template SettingsMap::const_iterator SettingsMap::find(std::wstring const &) const;
template SettingsMap::map(SettingsMap const &);
template void Common::TraceError(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    Common::StringLiteral const &);
template void Common::TraceWarning(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    Common::StringLiteral const &, std::wstring const &);
template void Common::TraceInfo(Common::TraceTaskCodes::Enum, Common::StringLiteral,
    Common::StringLiteral const &, std::wstring const &, size_t const &);
template void Common::TextTraceWriter::operator()(
    Common::StringLiteral, Common::StringLiteral, std::wstring const &) const;
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, std::wstring const &, Common::StringLiteral const &,
    Common::ErrorCode const &, std::wstring const &) const;

// Parse the proxy message adapters with the transport serializers visible.
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActorHeader const &);
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActionHeader const &);
template void Transport::MessageHeaders::Replace(Transport::ActorHeader const &);
template Transport::Message::Message(Hosting2::ActivateCodePackageRequest const &, bool);
template Transport::Message::Message(Hosting2::DeactivateCodePackageRequest const &, bool);
template Transport::Message::Message(Hosting2::UpdateCodePackageContextRequest const &, bool);
template Transport::Message::Message(Hosting2::CodePackageEventNotificationRequest const &, bool);
template Transport::Message::Message(Management::ResourceMonitor::HostUpdateRM const &, bool);
template bool Transport::Message::GetBody(Hosting2::ActivateCodePackageReply &);
template bool Transport::Message::GetBody(Hosting2::DeactivateCodePackageReply &);
template bool Transport::Message::GetBody(Hosting2::UpdateCodePackageContextReply &);
template bool Transport::Message::GetBody(Hosting2::CodePackageEventNotificationReply &);
template bool Transport::Message::GetBody(Hosting2::ApplicationHostCodePackageOperationRequest &);
template bool Transport::Message::GetBody(Hosting2::CodePackageTerminationNotificationRequest &);
template bool Transport::Message::GetBody(Hosting2::InvalidateLeaseReplyBody &);
template bool Transport::Message::GetBody(Hosting2::StartRegisterApplicationHostRequest &);
template bool Transport::Message::GetBody(Hosting2::FinishRegisterApplicationHostRequest &);
template bool Transport::Message::GetBody(Hosting2::UnregisterApplicationHostRequest &);
template bool Transport::Message::GetBody(Hosting2::RegisterFabricRuntimeRequest &);
template bool Transport::Message::GetBody(Hosting2::UnregisterFabricRuntimeRequest &);
template bool Transport::Message::GetBody(Hosting2::RegisterServiceTypeRequest &);
template bool Transport::Message::GetBody(Management::ResourceMonitor::ResourceMonitorServiceRegistration &);
template Transport::Message::Message(Hosting2::ApplicationHostCodePackageOperationReply const &, bool);
template Transport::Message::Message(Hosting2::GetFabricProcessSidReply const &, bool);
template Transport::Message::Message(Hosting2::StartRegisterApplicationHostReply const &, bool);
template Transport::Message::Message(Hosting2::FinishRegisterApplicationHostReply const &, bool);
template Transport::Message::Message(Hosting2::UnregisterApplicationHostReply const &, bool);
template Transport::Message::Message(Hosting2::RegisterFabricRuntimeReply const &, bool);
template Transport::Message::Message(Hosting2::UnregisterFabricRuntimeReply const &, bool);
template Transport::Message::Message(Hosting2::RegisterServiceTypeReply const &, bool);
template Transport::Message::Message(Management::ResourceMonitor::ResourceMonitorServiceRegistrationResponse const &, bool);

export namespace Common
{
    using ::Common::ActivityDescription;
    using ::Common::ActivityId;
    namespace ActivityType { using ::Common::ActivityType::Enum; }
    using ::Common::AsyncFabricComponent;
    using ::Common::AsyncManualResetEvent;
    using ::Common::ByteBuffer;
    using ::Common::ByteBufferUPtr;
    using ::Common::CertContextUPtr;
    using ::Common::ComProxyConfigStore;
    using ::Common::CryptoUtility;
    using ::Common::Directory;
    using ::Common::Environment;
    using ::Common::EnvironmentVariable;
    using ::Common::EventArgs;
    using ::Common::FabricEnvironment;
    using ::Common::FabricComponent;
    using ::Common::FabricComponentState;
    using ::Common::File;
    using ::Common::FileWriter;
    using ::Common::HHandler;
    using ::Common::LinuxCryptUtil;
    using ::Common::NamingUri;
    using ::Common::Path;
    using ::Common::SecureString;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
    namespace SystemHealthReportCode
    {
        using ::Common::SystemHealthReportCode::Enum;
        using ::Common::SystemHealthReportCode::Hosting_DeleteDeployedApplication;
        using ::Common::SystemHealthReportCode::Hosting_DeleteDeployedServicePackage;
        using ::Common::SystemHealthReportCode::Hosting_DeleteEvent;
        using ::Common::SystemHealthReportCode::Hosting_ServiceTypeDisabled;
        using ::Common::SystemHealthReportCode::Hosting_ServiceTypeRegistered;
        using ::Common::SystemHealthReportCode::Hosting_ServiceTypeRegistrationTimeout;
        using ::Common::SystemHealthReportCode::Hosting_ServiceTypeUnregistered;
    }
    namespace IpUtility { using ::Common::IpUtility::GetAdapterAddressOnTheSameNetwork; }
}

namespace Common
{
    using ::Common::Handle;
    using ::Common::HandleUPtr;
    using ::Common::ProcessWait;
    using ::Common::ProcessWaitSPtr;

    inline ErrorCode OpenHostProcess(DWORD processId, HandleUPtr & handle)
    {
        return ProcessUtility::OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId, handle);
    }
}

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::IpcReceiverContext;
    using ::Transport::IpcReceiverContextUPtr;
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
    namespace Actor
    {
        using ::Transport::Actor::ApplicationHost;
        using ::Transport::Actor::ApplicationHostManager;
        using ::Transport::Actor::FabricRuntimeManager;
        using ::Transport::Actor::HM;
        using ::Transport::Actor::ResourceMonitor;
    }
}

export namespace Management::ResourceMonitor
{
    using ::Management::ResourceMonitor::ApplicationHostEvent;
    using ::Management::ResourceMonitor::HostUpdateRM;
    using ::Management::ResourceMonitor::ResourceMonitorServiceRegistration;
    using ::Management::ResourceMonitor::ResourceMonitorServiceRegistrationResponse;
}

export namespace Client
{
    using ::Client::ClientConfig;
    using ::Client::HealthReportingComponentSPtr;
}

export namespace ClientServerTransport
{
    using ::ClientServerTransport::HealthManagerTcpMessage;
}

export namespace Reliability
{
    using ::Reliability::ServiceDescription;
}

export namespace ResourceMonitor
{
    using ::ResourceMonitor::ResourceMonitorServiceConfig;
}

export namespace Management::ImageModel
{
    using ::Management::ImageModel::RunLayoutSpecification;
}

export namespace DNS
{
    using ::DNS::DnsServiceConfig;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
    using ::ServiceModel::AttributeList;
    using ::ServiceModel::EntityHealthInformation;
    using ::ServiceModel::HealthAttributeNames;
    using ::ServiceModel::HealthReport;
    using ::ServiceModel::DeployedServiceTypeQueryResult;
    using ::ServiceModel::ServicePackageActivationContext;
    using ::ServiceModel::ServicePackageVersionInstance;
    using ::ServiceModel::ServiceTypeIdentifier;
    using ::ServiceModel::VersionedServiceTypeIdentifier;
    namespace CodePackageIsolationPolicyType
    {
        using ::ServiceModel::CodePackageIsolationPolicyType::DedicatedProcess;
    }
    using ::ServiceModel::ContainerLabelDescription;
    using ::ServiceModel::ContainerLogDriverConfigDescription;
    using ::ServiceModel::ContainerVolumeDescription;
    using ::ServiceModel::DriverOptionDescription;
    using ::ServiceModel::EndpointDescription;
    using ::ServiceModel::ImageOverridesDescription;
    using ::ServiceModel::LogConfigDescription;
    using ::ServiceModel::RepositoryCredentialsDescription;
    using ::ServiceModel::ResourceGovernancePolicyDescription;
    using ::ServiceModel::ServicePackageDescription;
    using ::ServiceModel::ServicePackageResourceGovernanceDescription;
    namespace ContainerIsolationMode
    {
        using ::ServiceModel::ContainerIsolationMode::hyperv;
        using ::ServiceModel::ContainerIsolationMode::process;
    }
    namespace ExeHostWorkingFolder
    {
        using ::ServiceModel::ExeHostWorkingFolder::Work;
        using ::ServiceModel::ExeHostWorkingFolder::CodePackage;
        using ::ServiceModel::ExeHostWorkingFolder::CodeBase;
    }
    namespace NetworkType
    {
        using ::ServiceModel::NetworkType::Enum;
        using ::ServiceModel::NetworkType::operator|;
    }
    namespace EntryPointType
    {
        using ::ServiceModel::EntryPointType::Enum;
        using enum ::ServiceModel::EntryPointType::Enum;
    }
}

export namespace Hosting2::ApplicationHostType
{
    using ::Hosting2::ApplicationHostType::Enum;
    using enum ::Hosting2::ApplicationHostType::Enum;
}

export namespace Hosting2::ApplicationHostRegistrationStatus
{
    using ::Hosting2::ApplicationHostRegistrationStatus::Completed;
}

export namespace Hosting2::ServiceTypeStatus
{
    using ::Hosting2::ServiceTypeStatus::Enum;
    using enum ::Hosting2::ServiceTypeStatus::Enum;
    using ::Hosting2::ServiceTypeStatus::IsDisabled;
    using ::Hosting2::ServiceTypeStatus::IsRegistered;
    using ::Hosting2::ServiceTypeStatus::ToPublicRegistrationStatus;
}

export namespace Hosting2
{
    using ::Hosting2::ApplicationHostClosedEventArgs;
    using ::Hosting2::ApplicationHostCodePackageOperationReply;
    using ::Hosting2::ApplicationHostManager;
    using ::Hosting2::ApplicationHostRegistration;
    using ::Hosting2::ApplicationHostRegistrationSPtr;
    using ::Hosting2::ApplicationHostRegistrationTable;
    using ::Hosting2::ApplicationHostTerminatedEventArgs;
    using ::Hosting2::CaseInsensitiveStringSet;
    using ::Hosting2::CodePackageActivationIdUPtr;
    using ::Hosting2::CodePackageTerminationNotificationRequest;
    using ::Hosting2::ContainerHealthCheckStatusChangedEventArgs;
    using ::Hosting2::CreateServiceTypeRegistration;
    using ::Hosting2::FabricRuntimeContext;
    using ::Hosting2::FabricRuntimeManager;
    using ::Hosting2::FinishRegisterApplicationHostReply;
    using ::Hosting2::FinishRegisterApplicationHostRequest;
    using ::Hosting2::GetFabricProcessSidReply;
    using ::Hosting2::IFabricActivatorClientSPtr;
    using ::Hosting2::InvalidateLeaseReplyBody;
    using ::Hosting2::RegisterFabricRuntimeReply;
    using ::Hosting2::RegisterFabricRuntimeRequest;
    using ::Hosting2::RegisterServiceTypeReply;
    using ::Hosting2::RegisterServiceTypeRequest;
    using ::Hosting2::RuntimeClosedEventArgs;
    using ::Hosting2::RuntimeRegistration;
    using ::Hosting2::RuntimeRegistrationSPtr;
    using ::Hosting2::RuntimeRegistrationTable;
    using ::Hosting2::ServiceTypeInstanceIdentifier;
    using ::Hosting2::ServiceTypeRegistrationEventArgs;
    using ::Hosting2::ServiceTypeRegistrationSPtr;
    using ::Hosting2::ServiceTypeState;
    using ::Hosting2::ServiceTypeStateManager;
    using ::Hosting2::ServiceTypeStatusEventArgs;
    using ::Hosting2::StartRegisterApplicationHostReply;
    using ::Hosting2::StartRegisterApplicationHostRequest;
    using ::Hosting2::UnregisterApplicationHostReply;
    using ::Hosting2::UnregisterApplicationHostRequest;
    using ::Hosting2::UnregisterFabricRuntimeReply;
    using ::Hosting2::UnregisterFabricRuntimeRequest;
    using ::Hosting2::ActivateCodePackageReply;
    using ::Hosting2::ActivateCodePackageRequest;
    using ::Hosting2::ApplicationHostActivationTable;
    using ::Hosting2::ApplicationHostCodePackageOperationRequest;
    using ::Hosting2::ApplicationHostContext;
    using ::Hosting2::ApplicationHostIsolationContext;
    using ::Hosting2::ApplicationHostProxy;
    using ::Hosting2::ApplicationHostProxySPtr;
    using ::Hosting2::CodePackageActivationId;
    using ::Hosting2::CodePackageContext;
    using ::Hosting2::CodePackageEventDescription;
    using ::Hosting2::CodePackageEventNotificationRequest;
    using ::Hosting2::CodePackageEventNotificationReply;
    using ::Hosting2::CodePackageInstanceIdentifier;
    using ::Hosting2::CodePackageInstanceSPtr;
    using ::Hosting2::CodePackageRuntimeInformation;
    using ::Hosting2::CodePackageRuntimeInformationSPtr;
    using ::Hosting2::ContainerDescription;
    using ::Hosting2::ContainerDescriptionUPtr;
    using ::Hosting2::ContainerHealthStatusInfo;
    using ::Hosting2::ContainerHelper;
    using ::Hosting2::ContainerLogDriverConfig;
    using ::Hosting2::ContainerNetworkConfigDescription;
    using ::Hosting2::ContainerPodDescription;
    using ::Hosting2::DeactivateCodePackageReply;
    using ::Hosting2::DeactivateCodePackageRequest;
    using ::Hosting2::GuestServiceTypeHostManagerUPtr;
    using ::Hosting2::GuestServiceTypeInfo;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::HostingHealthManager;
    using ::Hosting2::HostingHelper;
    using ::Hosting2::HostingSubsystem;
    using ::Hosting2::HostingSubsystemHolder;
    using ::Hosting2::HostProxyMap;
    using ::Hosting2::PodPortMapping;
    using ::Hosting2::ProcessActivator;
    using ::Hosting2::ProcessDebugParameters;
    using ::Hosting2::ProcessDebugParametersJson;
    using ::Hosting2::ProcessDescription;
    using ::Hosting2::ProcessDescriptionUPtr;
    using ::Hosting2::ServicePackageInstanceIdentifier;
    using ::Hosting2::SingleCodePackageApplicationHostProxy;
    using ::Hosting2::UpdateCodePackageContextReply;
    using ::Hosting2::UpdateCodePackageContextRequest;

    inline void ReadActivatorAddress(std::wstring const & variable, std::wstring & address)
    {
        Common::Environment::GetEnvironmentVariable(variable, address, Common::NOTHROW());
    }

    inline Common::ErrorCode ReadProcessDebugParameters(
        ProcessDebugParametersJson & parameters, Common::ByteBufferUPtr const & json)
    {
        return Common::JsonHelper::Deserialize(parameters, json);
    }

    inline Common::ErrorCode ReadContainerLogOptions(
        ServiceModel::ContainerLogDriverConfigDescription & options, std::wstring const & json)
    {
        return Common::JsonHelper::Deserialize(options, json);
    }

    ApplicationHostProxySPtr CreateInProcessHostProxy(
        HostingSubsystemHolder const & hostingHolder,
        std::wstring const & hostId,
        ApplicationHostIsolationContext const & isolationContext,
        CodePackageInstanceSPtr const & codePackageInstance);

    ApplicationHostProxySPtr CreateMultiPackageHostProxy(
        HostingSubsystemHolder const & hostingHolder,
        std::wstring const & hostId,
        ApplicationHostIsolationContext const & isolationContext,
        CodePackageInstanceSPtr const & codePackageInstance);
}
