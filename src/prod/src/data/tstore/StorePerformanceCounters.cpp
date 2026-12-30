// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceProviderDefinition.h"
import opensf.fabrictypes;
#include "StorePerformanceCounters.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;
INITIALIZE_COUNTER_SET(StorePerformanceCounters)

StorePerformanceCountersSPtr StorePerformanceCounters::CreateInstance(
    /* [in] */ Common::Guid const& partitionId,
    /* [in] */ FABRIC_REPLICA_ID const& replicaId,
    /* [in] */ std::int64_t const& stateProviderId)
{
    std::wstring id;
    Common::StringWriter writer(id);
    writer.Write(
        "{0}:{1}:{2}",
        partitionId,
        replicaId,
        stateProviderId);
    return CreateInstance(id);
}
