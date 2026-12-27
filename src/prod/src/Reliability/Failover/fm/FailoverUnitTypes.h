#pragma once

#include "Common/AsyncOperation.h"
#include "Common/RwLock.h"
#include "ReplicaTypes.h"
#include "Reliability/Failover/common/FailoverUnitFlags.h"
#include "RepartitionType.h"
#include "RepartitionInfo.h"

namespace ServiceModel
{
    class ServiceQueryResult;
    class ServiceGroupMemberQueryResult;
}
namespace Reliability
{
    class DoReconfigurationMessageBody;
    class FailoverUnitMessageBody;
    namespace LoadBalancingComponent
    {
        class FailoverUnitDescription;
        class ServiceDescription;
    }
}

#include "ServiceInfo.h"
#include "FailoverUnitHealthState.h"
#include "FailoverUnit.h"
#include "FailoverUnitCacheEntry.h"
#include "LockedFailoverUnitPtr.h"
