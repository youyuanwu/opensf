#pragma once

#include "Common/AsyncOperation.h"
#include "Common/FabricVersionInstance.h"
#include "Common/RwLock.h"
#include "ServiceModel/ApplicationIdentifier.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "Reliability/Failover/common/FailoverConfigTypes.h"
#include "NodeDeactivationTypes.h"
#include "ServiceModel/reliability/failover/NodeProgress.h"
#include "CacheEntry.h"
#include "UpgradeDomainSortPolicy.h"
#include "UpgradeDomains.h"

namespace Reliability::FailoverManagerComponent
{
    class NodeCounts;
    class NodePeriodicTaskCounts;
}

#include "NodeCache.h"
