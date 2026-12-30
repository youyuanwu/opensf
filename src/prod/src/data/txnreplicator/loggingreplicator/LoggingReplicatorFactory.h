// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class Factory
        {
        public:

            static TxnReplicator::ILoggingReplicator::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders const & runtimeFolders,
                /* [in] */ KString const & logDirectory,
                /* [in] */ IStateReplicator & stateReplicator,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ Data::Utilities::IStatefulPartition & partition,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                /* [in] */ Data::Log::LogManager & logManager,
                /* [in] */ TxnReplicator::IDataLossHandler & dataLossHandler,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                /* [in] */ bool hasPersistedState,
                /* [in] */ KAllocator& allocator,
                /* [out] */ IStateProvider::SPtr & stateProvider);
        };
    }
}
