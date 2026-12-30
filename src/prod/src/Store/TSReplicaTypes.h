#pragma once

#include "StoreInterfaceTypes.h"
#include "TSSettingsTypes.h"
#include "TSTransactionTypes.h"
#include <sal.h>
#include "Common/ComPointer.h"
import opensf.fabrictypes.internal;
import opensf.fabricruntime.internal;
#include <FabricAsyncContextBase.h>
#include "prebuilt/internal/SfStatus.h"
#include "api/definitions/IDataLossHandler.h"
#include "data/utilities/IStatefulPartition.h"

namespace TxnReplicator
{
    struct ITransactionalReplicator;
    struct ITransactionChangeHandler;
    struct IBackupCallbackHandler;
    class BackupInfo;
}

#include "data/txnreplicator/common/ApplyContext.h"
#include "data/txnreplicator/common/EnumerationCompletionResult.h"
#include "data/txnreplicator/common/TryRemoveVersionResult.h"
#include "data/txnreplicator/common/IVersionManager.h"
#include "data/txnreplicator/common/IOperationDataStream.h"
#include "data/txnreplicator/common/OperationDataStream.h"
#include "data/txnreplicator/common/StateProviderInfo.h"
#include "data/txnreplicator/common/IStateProvider2.h"
#include "data/txnreplicator/common/IStateManagerChangeHandler.h"
#include "data/txnreplicator/common/IStateProviderMap.h"
#include "data/txnreplicator/common/ITransactionalReplicator.h"
#include "TSChangeHandler.h"
#include "TSReplicatedStore.h"
