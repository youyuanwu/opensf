#pragma once

#include <queue>
#include "data/txnreplicator/common/ProviderTypes.h"
#include "data/txnreplicator/statemanager/StateManager.Public.h"
#include "data/utilities/StorageFile.h"
#include "data/utilities/PartitionedReplicaTraceComponent.h"
#ifdef OPENSF_STORAGE_CORE
import opensf.data.paths;
#else
#include "Common/Directory.h"
#include "Common/Path.h"
#endif
#include "CopyTypes.h"
#include "IStoreTransaction.h"
#include "StoreTransaction.h"
#include "IDictionaryChangeHandler.h"
#include "IStore.h"
#include "StoreFactory.h"

#include "RecoveryStoreEnumerator.h"
#include "RecoveryStoreComponent.h"
#include "StoreComponentReadResult.h"
#include "SnapshotComponent.h"
#include "SnapshotContainer.h"
#include "DifferentialStoreComponent.h"
#include "DifferentialStateEnumerator.h"
#include "DeltaEnumerator.h"
#include "SweepEnumerator.h"
#include "DifferentialData.h"
#include "DifferentialDataEnumerator.h"
#include "ConsolidatedStoreComponent.h"
#include "AggregatedStoreComponent.h"
#include "PostMergeMetadataTableInformation.h"
#include "IConsolidationProvider.h"
#include "ConsolidationManager.h"
#include "ConsolidationTask.h"
#include "ISweepProvider.h"
#include "SweepManager.h"
#include "VolatileStoreCopyStream.h"
#include "VolatileCopyManager.h"
#include "RebuiltStateEnumerator.h"
#include "StoreKeysEnumerator.h"
#include "StoreKeyValueEnumerator.h"
