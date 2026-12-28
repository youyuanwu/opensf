#pragma once

#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/AsyncFabricComponent.h"
#include "Common/Event.h"
#include "ServiceModel/NetworkType.h"
#endif
#include "Hosting2/HostingPointers.h"
#include "Hosting2/ManageOverlayNetworkAction.h"

namespace Management::NetworkInventoryManager { class PublishNetworkTablesRequestMessage; }
namespace ServiceModel
{
    struct ContainerCertificateDescription;
    struct PrincipalsDescription;
    struct ServicePackageResourceGovernanceDescription;
}
namespace Hosting2
{
    class ContainerPodDescription;
    class HostedServiceParameters;
}

#include "Hosting2/IFabricActivatorClient.h"
