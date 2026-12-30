#pragma once

#include "StoreInterfaceTypes.h"
#include "Common/NamingUri.h"
#include "api/definitions/IKeyValueStoreReplica.h"
#include "api/definitions/ISecondaryEventHandler.h"
#include "api/definitions/IStoreEventHandler.h"

namespace TxnReplicator { class SLConfigBase; }
namespace Store
{
    class DeadlockDetector;
    using DeadlockDetectorSPtr = std::shared_ptr<DeadlockDetector>;
    class KeyValueStoreMigrator;
    using KeyValueStoreMigratorSPtr = std::shared_ptr<KeyValueStoreMigrator>;
    class MigrationInitData;
    class EseLocalStoreSettings;
    class ReplicatedStoreSettings;
    class TSReplicatedStoreSettings;
    using TSReplicatedStoreSettingsUPtr = std::unique_ptr<TSReplicatedStoreSettings>;
}

#include "KeyValueStoreReplica.h"
