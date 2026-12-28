module;

#include "Hosting2/DeploymentTypes.h"
#include "Hosting2/ApplicationPrincipalTypes.h"
#include "Hosting2/HostingConfig.h"
#include "Hosting2/PrincipalsProvider.h"
#include "Hosting2/SecurityGroup.h"
#include "Hosting2/SecurityPrincipalInformation.h"
#include "Hosting2/PrincipalsProviderContext.h"
#include "Hosting2/ApplicationEnvironmentContext.h"
#include "Hosting2/NodeEnvironmentManager.h"
#include "Hosting2/SecurityIdentityMap.h"
#include "Hosting2/SecurityPrincipalsProvider.h"

export module opensf.hosting.principals;

export namespace Common
{
    using ::Common::BufferedSid;
    using ::Common::ComponentRoot;
    using ::Common::FabricComponent;
    using ::Common::FabricComponentState;
    using ::Common::MutexHandleUPtr;
    using ::Common::RootedObject;
    using ::Common::SecurityPrincipalHelper;
    using ::Common::SidSPtr;
    using ::Common::StateMachine;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
}

export namespace ServiceModel
{
    using ::ServiceModel::ApplicationIdentifier;
}

export namespace Hosting2
{
    using ::Hosting2::ApplicationEnvironmentContext;
    using ::Hosting2::ApplicationPrincipals;
    using ::Hosting2::ApplicationPrincipalsSPtr;
    using ::Hosting2::ConfigureSecurityPrincipalRequest;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::ISecurityPrincipal;
    using ::Hosting2::ISecurityPrincipalSPtr;
    using ::Hosting2::NodeEnvironmentManager;
    using ::Hosting2::NodeEnvironmentManagerSPtr;
    using ::Hosting2::PrincipalsProvider;
    using ::Hosting2::PrincipalsProviderContext;
    using ::Hosting2::SecurityGroupSPtr;
    using ::Hosting2::SecurityPrincipalInformation;
    using ::Hosting2::SecurityPrincipalInformationSPtr;
    using ::Hosting2::SecurityPrincipalsProvider;
    using ::Hosting2::SecurityUserSPtr;
}
