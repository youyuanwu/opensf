#pragma once

#include "data/utilities/OperationTypes.h"
#include <functional>
#include "Common/Atomics.h"
#include "Common/Stopwatch.h"
#include "Common/WaitHandle.h"
#include "ServiceModel/federation/NodeId.h"

namespace TxnReplicator
{
    using ::_delete;

    // Used in ITransactionManager.h
    class Transaction;
    // Used in ITransactionManager.h
    class AtomicOperation;
    // Used in ITransactionManager.h
    class AtomicRedoOperation;

    // Used in IStateProvider2.h
    interface ITransactionalReplicator;
}

namespace LoggingReplicatorTests
{
    using ::_delete;

    // Used in Transaction.h to define a friend
    class TestTransaction;
}

#include "Pointers.h"

#include "ITransaction.h"
#include "IRuntimeFolders.h"

#include "ApplyContext.h"
#include "OperationContext.h"
#include "LockContext.h"

#include "EnumerationCompletionResult.h"
#include "TryRemoveVersionResult.h"
#include "IVersionProvider.h"
#include "IVersionManager.h"
#include "ITransactionVersionManager.h"
#include "ITransactionManager.h"

#include "IOperationDataStream.h"
#include "OperationDataStream.h"
#include "TransactionState.h"
#include "TransactionBase.h"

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

#include "Transaction.h"
#include "AtomicOperation.h"
#include "AtomicRedoOperation.h"
