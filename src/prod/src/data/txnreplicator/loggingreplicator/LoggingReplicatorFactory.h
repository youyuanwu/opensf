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
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders const & runtimeFolders,
                KString const & logDirectory,
                IStateReplicator & stateReplicator,
                TxnReplicator::IStateProviderManager & stateManager,
                Data::Utilities::IStatefulPartition & partition,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                Data::Log::LogManager & logManager,
                TxnReplicator::IDataLossHandler & dataLossHandler,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                bool hasPersistedState,
                KAllocator& allocator,
                IStateProvider::SPtr & stateProvider);
        };
    }
}
