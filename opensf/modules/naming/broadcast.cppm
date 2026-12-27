module;

#include "Common/NamingUri.h"
#include "ServiceModel/reliability/failover/ConsistencyUnitId.h"
#include "Naming/BroadcastRequestEntry.h"
#include "Naming/BroadcastRequestVector.h"

export module opensf.naming.broadcast;

export namespace Common { using ::Common::NamingUri; }
export namespace Reliability { using ::Reliability::ConsistencyUnitId; }

export namespace Naming
{
    using ::Naming::BroadcastRequestEntry;
    using ::Naming::BroadcastRequestVector;
}
