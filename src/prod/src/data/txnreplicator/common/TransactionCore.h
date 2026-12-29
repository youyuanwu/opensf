#pragma once

#include "Common/Atomics.h"
#include "Common/EnumTrace.h"
#include "Common/Stopwatch.h"
#include "Common/VariableArgument.h"
#include "data/utilities/UtilityBase.h"
#include "data/utilities/IDisposable.h"
#include "data/utilities/OperationData.h"
#include "data/utilities/ThreadSafeSPtrCache.h"

namespace TxnReplicator
{
    class Transaction;
    class AtomicOperation;
    class AtomicRedoOperation;
}

#include "ITransaction.h"
#include "OperationContext.h"
#include "LockContext.h"
#include "ITransactionVersionManager.h"
#include "ITransactionManager.h"
#include "TransactionState.h"
#include "TransactionBase.h"
#include "Transaction.h"
#include "AtomicOperation.h"
#include "AtomicRedoOperation.h"
