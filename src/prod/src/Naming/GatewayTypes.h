#pragma once

#include <set>
#include <FabricClient.h>
#include "Common/AsyncFabricComponent.h"
#include "Common/FabricComponent.h"
#include "Common/FabricNodeConfig.h"
#include "Common/LruPrefixCache.h"
#include "Common/RootedObject.h"
#include "ServiceModel/naming/NamingTypes.h"
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "Transport/MessageTypes.h"
#include "Transport/ISendTarget.h"
#include "client/HealthReportingTransport.h"
#include "INamingMessageProcessor.h"
#include "IGateway.h"
#include "IGatewayManager.h"
#include "NamingPointers.h"
#include "NamingConfig.h"
#include "NamingServiceCuidCollection.h"
#include "PsdCacheEntry.h"
#include "RequestInstance.h"

namespace Federation { class IRouter; }
namespace Query
{
    class QueryGateway;
    using QueryGatewayUPtr = std::unique_ptr<QueryGateway>;
    class QueryMessageHandler;
    using QueryMessageHandlerUPtr = std::unique_ptr<QueryMessageHandler>;
}
namespace ServiceModel { class QueryArgumentMap; }
namespace SystemServices
{
    class ServiceDirectMessagingClient;
    using ServiceDirectMessagingClientSPtr = std::shared_ptr<ServiceDirectMessagingClient>;
    class SystemServiceResolver;
    using SystemServiceResolverSPtr = std::shared_ptr<SystemServiceResolver>;
}
namespace Naming
{
    class GatewayEventSource;
    class ServiceNotificationManager;
    using ServiceNotificationManagerUPtr = std::unique_ptr<ServiceNotificationManager>;
}

#include "BroadcastRequestEntry.h"
#include "BroadcastRequestVector.h"
#include "BroadcastWaiters.h"
#include "BroadcastEventManager.h"
#include "GatewayProperties.h"
#include "EntreeService.h"
