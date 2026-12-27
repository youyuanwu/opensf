#pragma once

#include <FabricRuntime_.h>
#include "Common/ComPointer.h"
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"
#include "Common/SequenceNumber.h"
#include "Common/ComponentConfig.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/Stopwatch.h"
#include "Common/TraceEventWriter.h"
#include "ServiceModel/ReplicationConfigTypes.h"
#include "ServiceModel/data/txnreplicator/TransactionalReplicatorSettings.h"
#include "ServiceModel/data/txnreplicator/KtlLoggerSharedLogSettings.h"
#include "TransactionalReplicatorConfig.h"
#include "TRPerformanceCounters.h"
