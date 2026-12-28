module;

#include "../common/AsyncCallback.h"
#include "Hosting2/HostedServiceTypes.h"
#include "Hosting2/HostedServiceInstance.h"
#include "Hosting2/HostedServiceMap.h"
#include "Hosting2/ApplicationServiceTypes.h"
#include "Hosting2/ActivatorRequestor.h"
#include "Hosting2/FabricRestartManager.h"
#include "Hosting2/TraceSessionManager.h"
#include "Hosting2/CertificateAclingManager.h"
#include "Hosting2/IContainerActivator.h"
#include "Hosting2/DisableNodeRequest.h"
#include "Hosting2/EnableNodeRequest.h"
#include "Hosting2/NodeDisabledNotification.h"
#include "Hosting2/NodeEnabledNotification.h"
#include "Hosting2/RegisterFabricActivatorClientReply.h"
#include "Common/ResourceHolder.h"
#include "Hosting2/HttpEndpointSecurityProvider.h"
#include "Hosting2/ActivateHostedServiceRequest.h"
#include "Hosting2/DeactivateHostedServiceRequest.h"
#include "Hosting2/FabricHostOperationReply.h"
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/FabricEnvironment.h"
#include "Common/File.h"
#include "Common/FileWriter.h"
#include "Common/RegistryKey.h"
#include "Common/SecurityUtility.h"
#include "Common/Threadpool.h"
#include "Common/Timer.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "Hosting2/ContainerActivatorServiceConfig.h"
#include "Hosting2/ContainerLogDriverConfig.h"
#include "Hosting2/RunAsConfig.h"
#include "Hosting2/SetupConfig.h"
#include <FabricContainerActivatorService_.h>
#include "Common/ComUnknownBase.h"
#include "Hosting2/ComHostingSettingsResult.h"

export module opensf.hosting.config;

// Parse find here but let HostedService emit it. An explicit instantiation
// makes FabricHost pull the same lookup from ApplicationHostProxy and its runtime.
namespace opensf::detail
{
    inline auto find_environment_entry(Common::EnvironmentMap & environment, std::wstring const & key)
    {
        return environment.find(key);
    }
}

template std::weak_ptr<Common::ComponentRoot> & std::weak_ptr<Common::ComponentRoot>::operator=(
    std::shared_ptr<Common::ComponentRoot> const &) noexcept;
using ServiceSettings = std::map<std::wstring, std::wstring>;
template ServiceSettings::map(ServiceSettings const &);
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, std::wstring const &, Common::StringLiteral const &,
    Common::ErrorCode const &) const;
template void Hosting2::HostedServiceMap::Operation::operator()(Hosting2::HostedServiceSPtr &) const;
template Hosting2::HostedServiceHolder::RootedObjectHolder(Hosting2::HostedServiceHolder const &);
template Hosting2::HostedServiceHolder::RootedObjectHolder(
    Hosting2::HostedService &, Common::ComponentRootSPtr const &);
template Hosting2::HostedServiceActivationManagerHolder::RootedObjectHolder(
    Hosting2::HostedServiceActivationManagerHolder const &);
template Hosting2::HostedServiceActivationManagerHolder::RootedObjectHolder(
    Hosting2::HostedServiceActivationManager &, Common::ComponentRootSPtr const &);
template Hosting2::ProcessActivationManagerHolder::RootedObjectHolder(
    Hosting2::ProcessActivationManagerHolder const &);
template Hosting2::FabricHostClientProcessTerminationCallback::function(
    Hosting2::FabricHostClientProcessTerminationCallback const &);
template void Hosting2::FabricHostClientProcessTerminationCallback::operator()(
    uint32, std::wstring, Common::ErrorCode, uint64) const;
template bool Transport::Message::GetBody(Hosting2::ActivateHostedServiceRequest &);
template bool Transport::Message::GetBody(Hosting2::DeactivateHostedServiceRequest &);
template Transport::Message::Message(Hosting2::FabricHostOperationReply const &, bool);
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActorHeader const &);
template NTSTATUS Transport::MessageHeaders::Add(Transport::ActionHeader const &);
template Transport::Message::Message(Hosting2::RegisterFabricActivatorClientReply const &, bool);
template Transport::Message::Message(Hosting2::DisableNodeRequest const &, bool);
template Transport::Message::Message(Hosting2::EnableNodeRequest const &, bool);
template Transport::Message::Message(Hosting2::NodeDisabledNotification const &, bool);
template Transport::Message::Message(Hosting2::NodeEnabledNotification const &, bool);
template bool Transport::Message::GetBody(Hosting2::NodeDisabledNotification &);
template bool Transport::Message::GetBody(Hosting2::NodeEnabledNotification &);

export namespace Common
{
    using ::Common::ComponentConfig;
    using ::Common::Config;
    using ::Common::Directory;
    using ::Common::Environment;
    using ::Common::FabricComponentState;
    using ::Common::FabricEnvironment;
    using ::Common::File;
    using ::Common::FileWriter;
    using ::Common::Guid;
    using ::Common::Path;
    using ::Common::RegistryKey;
    using ::Common::SecurityUtility;
    using ::Common::SidUPtr;
    using ::Common::StringCollection;
    using ::Common::StringMap;
    using ::Common::Threadpool;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
    namespace X509FindType
    {
        using ::Common::X509FindType::Enum;
        using ::Common::X509FindType::FindByThumbprint;
        using ::Common::X509FindType::Parse;
    }
}

export namespace Federation
{
    using ::Federation::NodeId;
}

export namespace Management::ResourceMonitor
{
    using ::Management::ResourceMonitor::ResourceMeasurement;
}

export namespace ServiceModel
{
    namespace ProtocolType { using ::ServiceModel::ProtocolType::Enum; }
    namespace SecurityPrincipalAccountType
    {
        using ::ServiceModel::SecurityPrincipalAccountType::FromString;
        using ::ServiceModel::SecurityPrincipalAccountType::Validate;
    }
}

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::IpcReceiverContextUPtr;
    using ::Transport::IpcServer;
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
    using ::Transport::SecuritySettings;
    namespace Actor
    {
        using ::Transport::Actor::HostedServiceActivator;
        using ::Transport::Actor::RestartManager;
        using ::Transport::Actor::RestartManagerClient;
    }
}

export namespace Hosting2
{
    using ::Hosting2::ActivateHostedServiceRequest;
    using ::Hosting2::ActivatorRequestor;
    namespace ActivatorRequestorType
    {
        using ::Hosting2::ActivatorRequestorType::Enum;
        using ::Hosting2::ActivatorRequestorType::FabricNode;
    }
    using ::Hosting2::ApplicationService;
    using ::Hosting2::CertificateAclingManager;
    using ::Hosting2::ComHostingSettingsResult;
    using ::Hosting2::ContainerActivatorServiceConfig;
    using ::Hosting2::ContainerDescription;
    using ::Hosting2::ContainerLogDriverConfig;
    using ::Hosting2::DeactivateHostedServiceRequest;
    using ::Hosting2::DisableNodeRequest;
    using ::Hosting2::EnableNodeRequest;
    using ::Hosting2::FabricActivationManager;
    using ::Hosting2::FabricHostClientProcessTerminationCallback;
    using ::Hosting2::FabricHostConfig;
    using ::Hosting2::FabricHostOperationReply;
    using ::Hosting2::FabricRestartManager;
    using ::Hosting2::HostedService;
    using ::Hosting2::HostedServiceActivationManager;
    using ::Hosting2::HostedServiceActivationManagerHolder;
    using ::Hosting2::HostedServiceHolder;
    using ::Hosting2::HostedServiceInstance;
    using ::Hosting2::HostedServiceInstanceSPtr;
    using ::Hosting2::HostedServiceMap;
    using ::Hosting2::HostedServiceParameters;
    using ::Hosting2::HostedServiceSPtr;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::NodeDisabledNotification;
    using ::Hosting2::NodeEnabledNotification;
    using ::Hosting2::ProcessActivationManager;
    using ::Hosting2::ProcessActivationManagerHolder;
    using ::Hosting2::ProcessActivatorUPtr;
    using ::Hosting2::ProcessDebugParameters;
    using ::Hosting2::ProcessDescription;
    using ::Hosting2::RegisterFabricActivatorClientReply;
    using ::Hosting2::RunAsConfig;
    using ::Hosting2::SetupConfig;
    using ::Hosting2::TraceSessionManager;
}
