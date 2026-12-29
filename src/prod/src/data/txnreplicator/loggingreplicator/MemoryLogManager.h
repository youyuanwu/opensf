// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class MemoryLogManager final
            : public LogManager
        {
            K_FORCE_SHARED(MemoryLogManager)

        public:
            static MemoryLogManager::SPtr Create(
                Data::Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> CreateCopyLogAsync(
                TxnReplicator::Epoch const startingEpoch,
                std::int64_t startingLsn,
                LogRecordLib::IndexingLogRecord::SPtr & newHead) override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() override;

            ktl::Awaitable<ktl::StatusCode> RenameCopyLogAtomicallyAsync() override;

        protected:

            ktl::Awaitable<ktl::StatusCode> CreateLogFileAsync(
                bool createNew,
                ktl::CancellationToken const & cancellationToken,
                Data::Log::ILogicalLog::SPtr & result) override;

        private:
            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;

            MemoryLogManager(
                Data::Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

        };
    }
}