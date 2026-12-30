#pragma once

struct IFabricRuntime;

#include "ServiceModel/federation/NodeInstance.h"
#include "Common/RootedObjectHolderT.h"
#include "Common/FabricNodeConfig.h"
#include "Common/TimedAsyncOperation.h"
#include "Common/WaitHandle.h"
#include "Federation/NodeTraceComponent.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "Store/KeyValueReplicaTypes.h"
#include "Store/StoreDataTypes.h"
#include "Naming/RequestTrackerTypes.h"
#include "api/definitions/IStatefulServiceFactory.h"
#include "api/definitions/IClientFactory.h"
#include "systemservices/RoutingTypes.h"
