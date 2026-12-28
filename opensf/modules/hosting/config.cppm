module;

#include "Hosting2/HostedServiceTypes.h"
#include "Hosting2/HostedServiceMap.h"
#include "Hosting2/ContainerActivatorServiceConfig.h"
#include "Hosting2/ContainerLogDriverConfig.h"
#include "Hosting2/RunAsConfig.h"
#include "Hosting2/SetupConfig.h"
#include <FabricContainerActivatorService_.h>
#include "Common/ComUnknownBase.h"
#include "Hosting2/ComHostingSettingsResult.h"

export module opensf.hosting.config;

template void Hosting2::HostedServiceMap::Operation::operator()(Hosting2::HostedServiceSPtr &) const;

export namespace Common
{
    using ::Common::ComponentConfig;
    using ::Common::StringCollection;
    using ::Common::StringMap;
}

export namespace Hosting2
{
    using ::Hosting2::ComHostingSettingsResult;
    using ::Hosting2::ContainerActivatorServiceConfig;
    using ::Hosting2::ContainerLogDriverConfig;
    using ::Hosting2::FabricHostConfig;
    using ::Hosting2::HostedServiceActivationManager;
    using ::Hosting2::HostedServiceMap;
    using ::Hosting2::HostedServiceSPtr;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::RunAsConfig;
    using ::Hosting2::SetupConfig;
}
