#pragma once

#include <deque>
#include "ManagerTypes.h"
#include "Common/TextTraceComponent.h"
#include "ServiceModel/Query/QueryNames.h"
#include "Management/NetworkInventoryManager/common/NetworkInventoryManagerConfig.h"
#include "Management/NetworkInventoryManager/lib/NIMNetworkAllocationPool.h"

namespace ServiceModel
{
    class ApplicationNetworkQueryResult;
    class QueryArgumentMap;
    class QueryResult;
}
namespace Management::NetworkInventoryManager
{
    class CreateNetworkMessageBody;
    class NetworkCreateResponseMessage;
    class NetworkErrorCodeResponseMessage;
    class NetworkInventoryAllocationManager;
    class PublishNetworkTablesRequestMessage;
}

#include "Management/NetworkInventoryManager/lib/NIMNetworkInventoryService.h"
