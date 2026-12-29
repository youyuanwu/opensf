#pragma once

#include "AllocationTags.h"
#include "data/utilities/LockTypes.h"
#include "../common/ProviderTypes.h"
#include "../common/TRInternalSettings.h"
#include "../common/RecoveryInformation.h"
#include "../common/ILoggingReplicator.h"
#include "../common/IStateProviderManager.h"
#include "StateManager.Public.h"
#include "StateManager.Internal.h"
#include "DispatchTypes.h"
#include "CheckpointTypes.h"
#include "CheckpointManager.h"

namespace StateManagerTests
{
    using ::_delete;

    class RecoveryTest;
    class StateManagerTest;
}

#include "StateManager.h"
