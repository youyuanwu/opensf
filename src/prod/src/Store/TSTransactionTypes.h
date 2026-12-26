#pragma once

#include "TSStoreTypes.h"
#include "Common/Stopwatch.h"
#include "data/utilities/ThreadSafeSPtrCache.h"

namespace Data::Utilities
{
    class BinaryReader;
    class BinaryWriter;
}
namespace TxnReplicator
{
    using ::_delete;
    class Transaction;
    class AtomicOperation;
    class AtomicRedoOperation;
}
namespace LoggingReplicatorTests { class TestTransaction; }

#include "data/utilities/OperationData.h"
#include "data/txnreplicator/common/Pointers.h"
#include "data/txnreplicator/common/ITransaction.h"
#include "data/txnreplicator/common/OperationContext.h"
#include "data/txnreplicator/common/LockContext.h"
#include "data/txnreplicator/common/ITransactionVersionManager.h"
#include "data/txnreplicator/common/ITransactionManager.h"
#include "data/txnreplicator/common/TransactionState.h"
#include "data/txnreplicator/common/TransactionBase.h"
#include "data/txnreplicator/common/Transaction.h"
#include "TSTransaction.h"
