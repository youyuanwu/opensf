#pragma once

#include "Common/TimeoutHelper.h"
#include <unordered_map>
#include "Common/AsyncExclusiveLock.h"
#include "ServiceModel/naming/NamingTypes.h"
#include "Store/StoreInterfaceTypes.h"
#include "Transport/TransportFwd.h"
#include "Transport/MessageHeader.h"
#include "Transport/FabricActivityHeader.h"
#include "Constants.h"
#include "ILocalStore.h"
#include "HierarchyNameState.h"
#include "HierarchyNameData.h"
#include "NameData.h"

namespace Naming
{
    using ::byte;
    class StoreServiceProperties;
    using Common::StringWriter;
}

#include "ActivityTracedComponent.h"
#include "NamingStore.h"
