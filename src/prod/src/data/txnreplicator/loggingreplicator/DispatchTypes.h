#pragma once

#include "LogTypes.h"
#include "TracingHeaders.h"
#include "TraceMacros.h"
#include "../common/TRInternalSettings.h"
#include "../common/TransactionCore.h"

namespace TxnReplicator { struct ITransactionalReplicator; }

#include "../common/ITransactionChangeHandler.h"
#include "RecordProcessingMode.h"
#include "IOperationProcessor.h"
#include "LogRecordsDispatcher.h"
#include "ParallelLogRecordsDispatcher.h"
#include "SerialLogRecordsDispatcher.h"
