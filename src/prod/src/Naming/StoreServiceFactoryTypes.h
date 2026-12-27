#pragma once

#include <FabricClient.h>
#include "Common/AsyncFabricComponent.h"
#include "Common/FabricNodeConfig.h"
#include "Hosting2/HostingPointers.h"
#include "Hosting2/Hosting.RuntimePointers.h"
#include "Reliability/Failover/ResolverTypes.h"
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IStatefulServiceFactory.h"
#include "systemservices/SystemServiceFilterHeader.h"
#include "systemservices/SystemServiceLocation.h"
#include "INamingMessageProcessor.h"
#include "IGateway.h"
#include "NamingPointers.h"
#include "NamingService.h"
#include "StoreServiceFactory.h"
