#pragma once

#include "AllocationTags.h"
#include "data/utilities/LockTypes.h"
#include "../common/ReplicationTypes.h"
#include "StateManager.Public.h"
#include "StateManager.Internal.h"
#include "TracingHeaders.h"
#include "CheckpointTypes.h"
#include "Helper.h"

namespace Data::StateManager
{
    class MetadataManager;
    class StateManagerTransactionContext;
}

#include "StateManagerLockMode.h"
#include "OperationType.h"
#include "StateManagerLockContext.h"
#include "StateManagerTransactionContext.h"

#include "ApiDispatcher.h"
#include "MetadataManager.h"
#include "CheckpointManager.h"

namespace StateManagerTests
{
    using ::_delete;

    class RecoveryTest;
    class StateManagerTest;
}

#include "StateManager.h"
