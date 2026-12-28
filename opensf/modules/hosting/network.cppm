module;

#include "Common/ComponentImports.h"
#include "Hosting2/FlatIPConfiguration.h"
#include "Hosting2/OverlayIPAMTypes.h"
#include "Hosting2/OverlayNetworkDefinition.h"
#include "Hosting2/OverlayNetworkContainerParameters.h"
#include "Hosting2/OverlayNetworkResourceProvider.h"
#include "Hosting2/OverlayNetworkRoute.h"
#include "Hosting2/OverlayNetworkRoutingInformation.h"

export module opensf.hosting.network;

export namespace Common
{
    using ::Common::ComProxyXmlLiteReader;
    using ::Common::ComProxyXmlLiteReaderUPtr;
    using ::Common::FabricComponentState;
    using ::Common::Threadpool;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
}

export namespace Hosting2
{
    using ::Hosting2::FlatIPConfiguration;
    using ::Hosting2::GhostChangeCallback;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::IOverlayIPAMSPtr;
    using ::Hosting2::InternalReplenishNetworkResourcesCallback;
    using ::Hosting2::OverlayIPAM;
    using ::Hosting2::OverlayNetworkContainerParameters;
    using ::Hosting2::OverlayNetworkDefinition;
    using ::Hosting2::OverlayNetworkDefinitionSPtr;
    using ::Hosting2::OverlayNetworkResource;
    using ::Hosting2::OverlayNetworkResourceProvider;
    using ::Hosting2::OverlayNetworkResourceSPtr;
    using ::Hosting2::OverlayNetworkRoute;
    using ::Hosting2::OverlayNetworkRouteSPtr;
    using ::Hosting2::OverlayNetworkRoutingInformation;
}
