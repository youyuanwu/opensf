module;

import opensf.fabrictypes;
#include "Common/ActivityId.h"
#include "Common/RwLock.h"
#include "Store/CopyStatistics.h"
#include "Store/PartitionedReplicaId.h"
#include "Store/ReplicaActivityId.h"

export module opensf.store.diagnostics;

export namespace Store
{
    using ::Store::CopyStatistics;
    using ::Store::PartitionedReplicaId;
    using ::Store::ReplicaActivityId;
}
