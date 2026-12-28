module;

#include "../common/AsyncCallback.h"
#include "Hosting2/HostedServiceTypes.h"
#include "Hosting2/HostedServiceInstance.h"
#include "Hosting2/HostedServiceMap.h"
#include "Common/ResourceHolder.h"
#include "Hosting2/HttpEndpointSecurityProvider.h"
#include "Hosting2/ActivateHostedServiceRequest.h"
#include "Hosting2/DeactivateHostedServiceRequest.h"
#include "Hosting2/FabricHostOperationReply.h"
#include "Common/Environment.h"
#include "Common/FabricEnvironment.h"
#include "Common/File.h"
#include "Common/Timer.h"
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
template bool Transport::Message::GetBody(Hosting2::ActivateHostedServiceRequest &);
template bool Transport::Message::GetBody(Hosting2::DeactivateHostedServiceRequest &);
template Transport::Message::Message(Hosting2::FabricHostOperationReply const &, bool);

export namespace Common
{
    using ::Common::ComponentConfig;
    using ::Common::Config;
    using ::Common::Environment;
    using ::Common::FabricComponentState;
    using ::Common::FabricEnvironment;
    using ::Common::File;
    using ::Common::Guid;
    using ::Common::Path;
    using ::Common::SidUPtr;
    using ::Common::StringCollection;
    using ::Common::StringMap;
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
    using ::Transport::IpcReceiverContextUPtr;
    using ::Transport::Message;
    using ::Transport::MessageUPtr;
    namespace Actor { using ::Transport::Actor::HostedServiceActivator; }
}

export namespace Hosting2
{
    using ::Hosting2::ActivateHostedServiceRequest;
    using ::Hosting2::ComHostingSettingsResult;
    using ::Hosting2::ContainerActivatorServiceConfig;
    using ::Hosting2::ContainerLogDriverConfig;
    using ::Hosting2::DeactivateHostedServiceRequest;
    using ::Hosting2::FabricActivationManager;
    using ::Hosting2::FabricHostConfig;
    using ::Hosting2::FabricHostOperationReply;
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
    using ::Hosting2::ProcessDebugParameters;
    using ::Hosting2::ProcessDescription;
    using ::Hosting2::RunAsConfig;
    using ::Hosting2::SetupConfig;
}
