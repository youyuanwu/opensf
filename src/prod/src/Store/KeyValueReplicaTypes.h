#pragma once

#include "StoreInterfaceTypes.h"
#include "TSSettingsTypes.h"
#include "Common/NamingUri.h"
#include "Reliability/Replication/SettingsTypes.h"
#include "api/definitions/IEseLocalStoreSettingsResult.h"
#include "api/definitions/IKeyValueStoreReplica.h"
#include "api/definitions/IKeyValueStoreReplicaSettingsResult.h"
#include "api/definitions/ISecondaryEventHandler.h"
#include "api/definitions/IStoreEventHandler.h"
#include "EseLocalStoreSettings.h"
#include "FullCopyMode.h"
#include "ReplicatedStoreSettings.h"
#include "StoreConfig.h"

namespace Store
{
    class DeadlockDetector;
    using DeadlockDetectorSPtr = std::shared_ptr<DeadlockDetector>;
    class KeyValueStoreMigrator;
    using KeyValueStoreMigratorSPtr = std::shared_ptr<KeyValueStoreMigrator>;
    class MigrationInitData;
}

#include "KeyValueStoreReplica.h"
