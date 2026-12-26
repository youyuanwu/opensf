#pragma once

#include "Common/ActivityId.h"
#include "Common/ComPointer.h"
#include "StoreTypes.h"
#include "api/definitions/InterfacePointers.h"

struct IFabricReplicator;
struct IFabricStatefulServicePartition;

#include "api/definitions/IStatefulServiceReplica.h"
#include "Store/IReplicatedStoreTxEventHandler.h"

namespace TestHooks { class TestHookContext; }
namespace Store
{
    class MigrationQueryResult;
    class RestoreSettings;
    class TransactionSettings;
}
namespace Reliability::ReplicationComponent
{
    class ReplicatorSettings;
    using ReplicatorSettingsUPtr = std::unique_ptr<ReplicatorSettings>;
}

#include "Store/IReplicatedStore.h"
