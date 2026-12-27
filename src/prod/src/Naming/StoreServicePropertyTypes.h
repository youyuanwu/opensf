#pragma once

#include "Common/TraceEventWriter.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "ServiceModel/reliability/failover/ConsistencyUnitId.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "NamingConfig.h"
#include "NamingServiceCuidCollection.h"
#include "StoreServiceEventSource.h"

namespace Reliability
{
    class ServiceAdminClient;
    class ServiceResolver;
}
namespace Naming
{
    class INamingStoreServiceRouter;
    class NamePropertyKey;
    class NamingPerformanceCounters;
    using PerformanceCountersSPtr = std::shared_ptr<NamingPerformanceCounters>;
    class PsdCache;
    template <class TKey> class RequestInstanceTracker;
    using NameRequestInstanceTracker = RequestInstanceTracker<Common::NamingUri>;
    using NamePropertyRequestInstanceTracker = RequestInstanceTracker<NamePropertyKey>;
    class StoreServiceHealthMonitor;
}

#include "StoreServiceProperties.h"
