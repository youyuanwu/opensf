// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class CopyContext final
            : public TxnReplicator::OperationDataStream 
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(CopyContext)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            static CopyContext::SPtr Create(
                Data::Utilities::PartitionedReplicaId const & traceId,
                std::int64_t replicaId,
                ProgressVector & progressVector,
                IndexingLogRecord const & logHeadRecord,
                std::int64_t logTailLsn,
                std::int64_t latestRecoveredAtomicRedoOperationLsn,
                KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                ktl::CancellationToken const & cancellationToken,
                Utilities::OperationData::CSPtr & result) noexcept override;

            void Dispose() override;

        private:
            CopyContext(
                Data::Utilities::PartitionedReplicaId const & traceId,
                std::int64_t replicaId,
                ProgressVector & progressVector,
                IndexingLogRecord const & logHeadRecord,
                std::int64_t logTailLsn,
                std::int64_t LatestRecoveredAtomicRedoOperationLsn,
                KAllocator & allocator);

            Utilities::OperationData::CSPtr copyData_;
            bool isDone_;
        };
    }
}
