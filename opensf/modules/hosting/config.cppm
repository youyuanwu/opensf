module;

#include "Hosting2/NodeServiceTypes.h"
#include "Common/ComImports.h"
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
#include "Hosting2/HttpEndpointSecurityProvider.h"
#include "Hosting2/ActivateHostedServiceRequest.h"
#include "Hosting2/DeactivateHostedServiceRequest.h"
#include "Hosting2/FabricHostOperationReply.h"
#include "Hosting2/ContainerActivatorServiceConfig.h"
#include "Hosting2/ContainerLogDriverConfig.h"
#include "Hosting2/RunAsConfig.h"
#include "Hosting2/SetupConfig.h"
#include "Hosting2/ComHostingSettingsResult.h"

export module opensf.hosting.config;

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
