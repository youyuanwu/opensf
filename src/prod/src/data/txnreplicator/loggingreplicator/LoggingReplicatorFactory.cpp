// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ReplicatorCore.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LoggingReplicator;
using namespace TxnReplicator;
using namespace Data::Utilities;

ILoggingReplicator::SPtr Factory::Create(
    PartitionedReplicaId const & traceId,
    IRuntimeFolders const & runtimeFolders,
    KString const & logDirectory,
    IStateReplicator & stateReplicator,
    IStateProviderManager & stateManager,
    IStatefulPartition & partition,
    TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
    Data::Log::LogManager & logManager,
    IDataLossHandler & dataLossHandler,
    TRPerformanceCountersSPtr const & perfCounters,
    Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
    ITransactionalReplicator & transactionalReplicator,
    bool hasPersistedState,
    KAllocator& allocator,
    IStateProvider::SPtr & stateProvider)
{
    LoggingReplicatorImpl::SPtr result = LoggingReplicatorImpl::Create(
        traceId,
        runtimeFolders,
        partition,
        stateReplicator,
        stateManager,
        logDirectory,
        transactionalReplicatorConfig,
        ktlLoggerSharedLogConfig,
        logManager,
        dataLossHandler,
        perfCounters,
        healthClient,
        transactionalReplicator,
        hasPersistedState,
        allocator,
        stateProvider);
    
    ASSERT_IFNOT(
        ktl::status::succeeded(result->Status()),
        "{0}: Failed to create LoggingReplicatorImpl with {1:x}",
        traceId.TraceId,
        result->Status());

    return ILoggingReplicator::SPtr(result.RawPtr());
}
