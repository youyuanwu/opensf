module;

#include "Common/TraceEventWriter.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/SequenceNumber.h"
#include "Common/TimeSpan.h"
import opensf.fabrictypes;
#include "data/txnreplicator/common/TRPerformanceCounters.h"
#include "data/tstore/StorePerformanceCounters.h"

export module opensf.data.diagnostics;

export namespace Common
{
    using ::Common::TraceEventWriter;
    using ::Common::PerformanceCounterData;
    using ::Common::PerformanceCounterValue;
}

export namespace TxnReplicator
{
    using ::TxnReplicator::TRPerformanceCounters;
    using ::TxnReplicator::TRPerformanceCountersSPtr;
}

export namespace Data::TStore
{
    using ::Data::TStore::StorePerformanceCounters;
    using ::Data::TStore::StorePerformanceCountersSPtr;
}
