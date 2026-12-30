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
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ IRuntimeFolders const & runtimeFolders,
    /* [in] */ KString const & logDirectory,
    /* [in] */ IStateReplicator & stateReplicator,
    /* [in] */ IStateProviderManager & stateManager,
    /* [in] */ IStatefulPartition & partition,
    /* [in] */ TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    /* [in] */ SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
    /* [in] */ Data::Log::LogManager & logManager,
    /* [in] */ IDataLossHandler & dataLossHandler,
    /* [in] */ TRPerformanceCountersSPtr const & perfCounters,
    /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
    /* [in] */ ITransactionalReplicator & transactionalReplicator,
    /* [in] */ bool hasPersistedState,
    /* [in] */ KAllocator& allocator,
    /* [out] */ IStateProvider::SPtr & stateProvider)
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
