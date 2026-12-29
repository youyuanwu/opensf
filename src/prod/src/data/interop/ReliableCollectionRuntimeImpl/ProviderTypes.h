#pragma once

#include "AllocationTags.h"
#include "data/utilities/BinaryTypes.h"
#include "data/common/DataCommon.h"
#include "data/txnreplicator/common/ProviderTypes.h"
#include "data/txnreplicator/statemanager/StateManager.Public.h"
#include "data/utilities/PartitionedReplicaTraceComponent.h"
#include "data/utilities/StorageDiagnostics.h"
#include "data/tstore/Store.Public.h"
#include "data/reliableconcurrentqueue/QueueInterfaces.h"

namespace Data::Interop { using ::_delete; }

#include "RCREventSource.h"
#include "StateProviderInfo.h"
#include "StateProviderFactory.h"
#include "CompatRDStateProvider.h"
