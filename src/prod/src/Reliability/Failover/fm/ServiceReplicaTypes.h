#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
#include "Common/ComContracts.h"
import opensf.fabricruntime;
#else
#include <FabricRuntime.h>
#endif
#include "Common/ComponentRoot.h"
#include "Common/NamingUri.h"
#include "Common/RootedObject.h"
#include "Common/TextTraceComponent.h"
#include "ReplicatedStoreTypes.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "api/definitions/IKeyValueStoreReplica.h"
#include "api/definitions/ISecondaryEventHandler.h"
#include "api/definitions/IStoreEventHandler.h"
#include "Store/PartitionedReplicaId.h"
#include "Store/PartitionedReplicaTraceComponent.h"

namespace TxnReplicator { class SLConfigBase; }
namespace Store
{
    class DeadlockDetector;
    using DeadlockDetectorSPtr = std::shared_ptr<DeadlockDetector>;
    class EseLocalStoreSettings;
    class KeyValueStoreMigrator;
    using KeyValueStoreMigratorSPtr = std::shared_ptr<KeyValueStoreMigrator>;
    class MigrationInitData;
    class ReplicatedStoreSettings;
    class TSReplicatedStoreSettings;
    using TSReplicatedStoreSettingsUPtr = std::unique_ptr<TSReplicatedStoreSettings>;
}

#include "Store/KeyValueStoreReplica.h"
#include "Service.h"
