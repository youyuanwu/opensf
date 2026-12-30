#pragma once

#include <unordered_set>
#include "StoreInterfaceTypes.h"
#include "Common/SystemHealthReportCode.h"
#include "Common/Win32Types.h"

import opensf.store.runtime;

struct IFabricInternalStateReplicator;

#include "api/definitions/IStateProvider.h"
#include "api/definitions/IKeyValueStoreReplicaSettingsResult.h"

namespace ServiceModel { class ServicePartitionInformation; }
namespace Store
{
    class BackupRestoreData;
    class DataSerializer;
    using DataSerializerUPtr = std::unique_ptr<DataSerializer>;
    class IRepairPolicy;
    using IRepairPolicySPtr = std::shared_ptr<IRepairPolicy>;
    class ReplicatedStorePerformanceCounters;
    using ReplicatedStorePerformanceCountersSPtr = std::shared_ptr<ReplicatedStorePerformanceCounters>;
    namespace StoreBackupType { enum Enum : Common::Win32ULong; }
    class TombstoneLowWatermarkData;
}

#include "FullCopyMode.h"
#include "ReplicatedStoreSettings.h"
#include "CopyStatistics.h"
#include "CopyType.h"
#include "ScopedActiveBackupState.h"
#include "ReplicatedStorestate.h"
#include "ReplicatedStore.h"
