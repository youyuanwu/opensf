// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
#include "Common/SequenceNumber.h"
#include "Common/TimeSpan.h"
import opensf.fabrictypes;
#include "TRPerformanceCounters.h"

import std;
import opensf.common.tracing;

using namespace TxnReplicator;
INITIALIZE_COUNTER_SET(TRPerformanceCounters)

TRPerformanceCountersSPtr TRPerformanceCounters::CreateInstance(
    std::wstring const & partitionId,
    FABRIC_REPLICA_ID const & replicaId)
{
    std::wstring id;
    Common::StringWriter writer(id);
    writer.Write("{0}:{1}:{2}", partitionId, replicaId, Common::SequenceNumber::GetNext());
    return CreateInstance(id);
}
