#pragma once

#include <ktl.h>
#include <map>
#include <set>
#include <unordered_set>
#include "AllocationTags.h"
#include "ServiceModel/federation/NodeId.h"
#include "../../../test/TestHooks/TestHookContext.h"
#include "data/utilities/StorageDiagnostics.h"
#include "data/utilities/StatusConverter.h"
#include "data/utilities/PartitionedReplicaTraceComponent.h"
#include "common/ProviderTypes.h"
#include "common/CompletionTask.h"
#include "common/IStateProviderManager.h"
#include "common/RecoveryInformation.h"
#include "common/ILoggingReplicator.h"
#include "common/TRInternalSettings.h"
#include "common/SLInternalSettings.h"
#include "common/TREventSource.h"
#include "common/IOMonitor.h"
#include "statemanager/StateManager.Public.h"
#include "statemanager/StateManager.Internal.h"
#include "loggingreplicator/IOperation.h"
#include "loggingreplicator/IOperationStream.h"
#include "loggingreplicator/IStateReplicator.h"
#include "loggingreplicator/IStateProvider.h"

namespace Data::Log { class LogManager; }

#include "loggingreplicator/LoggingReplicatorFactory.h"
#include "TransactionalReplicator.h"
