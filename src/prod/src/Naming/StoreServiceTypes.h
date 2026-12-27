#pragma once

#include "NamingStoreTypes.h"
#include "StoreServicePropertyTypes.h"
#include "RequestTrackerTypes.h"
#include "Common/LruCache.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/Stopwatch.h"
#include "Store/KeyValueReplicaTypes.h"
#include "Transport/MessageTypes.h"
#include "client/ClientPointers.h"
#include "systemservices/SystemServiceFilterHeader.h"
#include "systemservices/SystemServiceLocation.h"
#include "INamingStoreServiceRouter.h"
#include "NamingCounters.h"
#include "PsdCacheEntry.h"
#include "PsdCache.h"

namespace Common { template <typename T> class AsyncWorkJobQueue; }
namespace Federation { class RequestReceiverContext; }
namespace Reliability { class FederationWrapper; }
namespace ServiceModel
{
    class HealthReport;
    class EntityHealthInformation;
    using EntityHealthInformationSPtr = std::shared_ptr<EntityHealthInformation>;
}
namespace SystemServices
{
    class SystemServiceMessageFilter;
    using SystemServiceMessageFilterSPtr = std::shared_ptr<SystemServiceMessageFilter>;
}
namespace Naming
{
    class RecoverPrimaryAsyncOperation;
    using RecoverPrimaryAsyncOperationSPtr = std::shared_ptr<RecoverPrimaryAsyncOperation>;
}

#include "StoreServiceHealthMonitor.h"
#include "StoreService.h"
