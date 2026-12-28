#pragma once

#include "Common/NamingUri.h"
#include "Common/AsyncOperation.h"
#include "Common/RwLock.h"
#include "Reliability/Failover/common/FailoverConfigTypes.h"
#include "Reliability/Failover/common/UpgradeTypes.h"
#include "Reliability/Failover/FailoverPointers.h"
#include "ServiceModel/reliability/failover/ServiceTypeUpdateKind.h"
#include "CacheEntry.h"

namespace Naming { class ServiceUpdateDescription; }
namespace ServiceModel
{
    class FabricUpgradeSpecification;
    class ServiceGroupMemberQueryResult;
    class ServiceQueryResult;
}
namespace Reliability
{
    class ApplicationCapacityDescription;
    class NodeUpdateServiceReplyMessageBody;
    class NodeUpgradeProgress;
    class UpgradeApplicationReplyMessageBody;
    namespace FailoverManagerComponent { class ServiceCounts; }
}

#include "UpgradeRequestMessageBody.h"
#include "ServiceCache.h"
