#pragma once

#include "ServiceModel/InternalFabricTypes.h"
#include "Common/ActivityId.h"
#include "Common/ByteBufferTypes.h"
#include "Common/ComPointerFwd.h"
#include "Common/CompletedAsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/DateTime.h"
#include "Common/FabricComponent.h"
#include "Common/FormatHandler.h"
#include "Common/RootedObject.h"
#include "Common/ScopedHeap.h"
#include "Common/Timer.h"
#include "Common/Utility.h"
#include "ServiceModel/federation/NodeId.h"
#include "ServiceModel/store/RestoreSettings.h"
#include "../../test/TestHooks/TestHookContext.h"
#include "api/definitions/InterfacePointers.h"

struct IFabricReplicator;
struct IFabricStatefulServicePartition;

#include "api/definitions/IStatefulServiceReplica.h"

namespace Reliability::ReplicationComponent
{
    class ReplicatorSettings;
    using ReplicatorSettingsUPtr = std::unique_ptr<ReplicatorSettings>;
}
namespace Store
{
    using ::byte;
    class MigrationQueryResult;
    using MigrationQueryResultSPtr = std::shared_ptr<MigrationQueryResult>;
}

#include "StorePointers.h"
#include "PartitionedReplicaId.h"
#include "PartitionedReplicaTraceComponent.h"
#include "SecondaryNotificationMode.h"
#include "TransactionSettings.h"
#include "ILocalStore.h"
#include "IReplicatedStoreTxEventHandler.h"
#include "IReplicatedStore.h"
