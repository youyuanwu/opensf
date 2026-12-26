#pragma once

#include <unordered_set>
#include "ServiceModel/InternalFabricTypes.h"
#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ActivityId.h"
#include "Common/ComPointer.h"
#include "Common/CompletedAsyncOperation.h"
#include "Common/ComponentRoot.h"
#include "Common/DateTime.h"
#include "Common/FabricComponent.h"
#include "Common/FormatHandler.h"
#include "Common/RootedObject.h"
#include "Common/ScopedHeap.h"
#include "Common/SystemHealthReportCode.h"
#include "Common/Timer.h"
#include "Common/Utility.h"
#include "ServiceModel/federation/NodeId.h"
#include "ServiceModel/store/RestoreSettings.h"
#include "../../test/TestHooks/TestHookContext.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IStatefulServiceReplica.h"
#include "api/definitions/IStateProvider.h"
#include "api/definitions/IKeyValueStoreReplicaSettingsResult.h"

namespace Reliability::ReplicationComponent
{
    class ReplicatorSettings;
    using ReplicatorSettingsUPtr = std::unique_ptr<ReplicatorSettings>;
}
namespace ServiceModel { class ServicePartitionInformation; }
namespace Store
{
    using ::byte;
    class BackupRestoreData;
    class DataSerializer;
    using DataSerializerUPtr = std::unique_ptr<DataSerializer>;
    class IRepairPolicy;
    using IRepairPolicySPtr = std::shared_ptr<IRepairPolicy>;
    class MigrationQueryResult;
    using MigrationQueryResultSPtr = std::shared_ptr<MigrationQueryResult>;
    class ReplicatedStorePerformanceCounters;
    using ReplicatedStorePerformanceCountersSPtr = std::shared_ptr<ReplicatedStorePerformanceCounters>;
    namespace StoreBackupType { enum Enum : ULONG; }
    class TombstoneLowWatermarkData;
}

#include "StorePointers.h"
#include "PartitionedReplicaId.h"
#include "PartitionedReplicaTraceComponent.h"
#include "SecondaryNotificationMode.h"
#include "FullCopyMode.h"
#include "ReplicatedStoreSettings.h"
#include "TransactionSettings.h"
#include "ILocalStore.h"
#include "IReplicatedStoreTxEventHandler.h"
#include "IReplicatedStore.h"
#include "CopyStatistics.h"
#include "CopyType.h"
#include "ScopedActiveBackupState.h"
#include "ReplicatedStorestate.h"
#include "ReplicatedStore.h"
