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
#include "Common/IpUtility.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "Management/DnsService/config/DnsServiceConfig.h"
#include "Management/ResourceMonitor/config/ResourceMonitorServiceConfig.h"
#include "ServiceModel/management/ResourceMonitor/ApplicationHostEvent.h"
#include "ServiceModel/management/ResourceMonitor/HostUpdateRM.h"
#include "Hosting2/ApplicationHostActivationTable.h"

export module opensf.hosting.proxies;

template std::weak_ptr<Common::ComponentRoot> & std::weak_ptr<Common::ComponentRoot>::operator=(
    std::shared_ptr<Common::ComponentRoot> const &) noexcept;
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;
template Hosting2::HostingSubsystemHolder::RootedObjectHolder(Hosting2::HostingSubsystemHolder const &);
template Hosting2::HostProxyMap::iterator Hosting2::HostProxyMap::erase(Hosting2::HostProxyMap::iterator);
using SettingsMap = std::map<std::wstring, std::wstring>;
template SettingsMap::const_iterator SettingsMap::find(std::wstring const &) const;
template SettingsMap::map(SettingsMap const &);
template void Common::TextTraceWriter::operator()(
    Common::StringLiteral, Common::StringLiteral, std::wstring const &) const;
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, std::wstring const &, Common::StringLiteral const &,
    Common::ErrorCode const &, std::wstring const &) const;

// Parse the proxy message adapters with the transport serializers visible.
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActorHeader const &);
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActionHeader const &);
template Transport::Message::Message(Hosting2::ActivateCodePackageRequest const &, bool);
template Transport::Message::Message(Hosting2::DeactivateCodePackageRequest const &, bool);
template Transport::Message::Message(Hosting2::UpdateCodePackageContextRequest const &, bool);
template Transport::Message::Message(Hosting2::CodePackageEventNotificationRequest const &, bool);
template Transport::Message::Message(Management::ResourceMonitor::HostUpdateRM const &, bool);
template bool Transport::Message::GetBody(Hosting2::ActivateCodePackageReply &);
template bool Transport::Message::GetBody(Hosting2::DeactivateCodePackageReply &);
template bool Transport::Message::GetBody(Hosting2::UpdateCodePackageContextReply &);
template bool Transport::Message::GetBody(Hosting2::CodePackageEventNotificationReply &);

export namespace Common
{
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
    using ::Common::FabricEnvironment;
    using ::Common::FabricComponentState;
    using ::Common::File;
    using ::Common::LinuxCryptUtil;
    using ::Common::NamingUri;
    using ::Common::Path;
    using ::Common::SecureString;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
    namespace IpUtility { using ::Common::IpUtility::GetAdapterAddressOnTheSameNetwork; }
}

namespace Common
{
    using ::Common::ActivityDescription;
    using ::Common::ActivityId;
    using ::Common::Handle;
    using ::Common::HandleUPtr;
    using ::Common::ProcessWait;
    using ::Common::ProcessWaitSPtr;
    namespace ActivityType { using ::Common::ActivityType::Enum; }

    inline ErrorCode OpenHostProcess(DWORD processId, HandleUPtr & handle)
    {
        return ProcessUtility::OpenProcess(SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId, handle);
    }
}

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
    namespace Actor
    {
        using ::Transport::Actor::ApplicationHost;
        using ::Transport::Actor::ResourceMonitor;
    }
}

export namespace Management::ResourceMonitor
{
    using ::Management::ResourceMonitor::ApplicationHostEvent;
    using ::Management::ResourceMonitor::HostUpdateRM;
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
    using ::ServiceModel::ContainerLabelDescription;
    using ::ServiceModel::ContainerLogDriverConfigDescription;
    using ::ServiceModel::ContainerVolumeDescription;
    using ::ServiceModel::DriverOptionDescription;
    using ::ServiceModel::EndpointDescription;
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

export namespace Hosting2
{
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
