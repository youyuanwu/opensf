#pragma once

#include "data/utilities/OperationTypes.h"
#include <functional>
#include "Common/WaitHandle.h"
#include "ServiceModel/federation/NodeId.h"
#include "TransactionCore.h"

namespace TxnReplicator
{
    using ::_delete;

    // Used in IStateProvider2.h
    interface ITransactionalReplicator;
}

namespace LoggingReplicatorTests
{
    using ::_delete;
}

#include "Pointers.h"

#include "IRuntimeFolders.h"

#include "ApplyContext.h"

#include "EnumerationCompletionResult.h"
#include "TryRemoveVersionResult.h"
#include "IVersionProvider.h"
#include "IVersionManager.h"

#include "IOperationDataStream.h"
#include "OperationDataStream.h"

#include "IDataLossHandler.h"

// Backup
#include "BackupVersion.h"
#include "BackupInfo.h"
#include "IBackupCallbackHandler.h"

// State Provider & notification related classes and interfaces.
#include "StateProviderInfo.h"
#include "IStateProvider2.h"
#include "ITransactionChangeHandler.h"
#include "IStateManagerChangeHandler.h"
#include "IStateProviderMap.h"
#include "ITransactionalReplicator.h"
