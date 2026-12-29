#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
import opensf.fabrictypes.internal;
#else
#include "ServiceModel/InternalFabricTypes.h"
#endif
#include "data/utilities/CollectionTypes.h"
#include "data/utilities/PartitionedReplicaId.h"
#include "data/utilities/IStatefulPartition.h"
#include "TransactionCore.h"

namespace TxnReplicator
{
    using ::_delete;
    struct ITransactionalReplicator;
}

namespace LoggingReplicatorTests { using ::_delete; }

#include "Pointers.h"
#include "IRuntimeFolders.h"
#include "ApplyContext.h"
#include "EnumerationCompletionResult.h"
#include "TryRemoveVersionResult.h"
#include "IVersionProvider.h"
#include "IVersionManager.h"
#include "OperationDataStream.h"
#include "IDataLossHandler.h"
#include "BackupVersion.h"
#include "BackupInfo.h"
#include "IBackupCallbackHandler.h"
#include "StateProviderInfo.h"
#include "IStateProvider2.h"
#include "ITransactionChangeHandler.h"
#include "IStateManagerChangeHandler.h"
#include "IStateProviderMap.h"
#include "ITransactionalReplicator.h"
