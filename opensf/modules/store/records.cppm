module;

#include "Common/ActivityId.h"
#include "Common/RetailSerialization.h"
#include "Common/Stopwatch.h"
#include "Common/TextTraceComponent.h"
#include "Store/PartitionedReplicaId.h"
#include "Store/ReplicaActivityId.h"
#include "Store/ReplicaActivityTraceComponent.h"
#include "Store/StoreData.h"
#include "Store/FabricTimeData.h"
#include "Store/LocalStoreIncrementalBackupData.h"
#include "Store/PartialCopyProgressData.h"
#include "Store/ProgressVectorData.h"
#include "Store/TombstoneData.h"

export module opensf.store.records;

// Parse the trace base constructors before importers use them with delayed parsing.
template class Store::ReplicaActivityTraceComponent<Common::TraceTaskCodes::ReplicatedStore>;

export namespace Store
{
    using ::Store::FabricTimeData;
    using ::Store::LocalStoreIncrementalBackupData;
    using ::Store::PartialCopyProgressData;
    using ::Store::PartitionedReplicaId;
    using ::Store::ProgressVectorData;
    using ::Store::ProgressVectorEntry;
    using ::Store::ReplicaActivityId;
    using ::Store::ReplicaActivityTraceComponent;
    using ::Store::StoreData;
    using ::Store::TombstoneData;
}
