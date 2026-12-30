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
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ std::int64_t replicaId,
                /* [in] */ ProgressVector & progressVector,
                /* [in] */ IndexingLogRecord const & logHeadRecord,
                /* [in] */ std::int64_t logTailLsn,
                /* [in] */ std::int64_t latestRecoveredAtomicRedoOperationLsn,
                /* [in] */ KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ Utilities::OperationData::CSPtr & result) noexcept override;

            void Dispose() override;

        private:
            CopyContext(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ std::int64_t replicaId,
                /* [in] */ ProgressVector & progressVector,
                /* [in] */ IndexingLogRecord const & logHeadRecord,
                /* [in] */ std::int64_t logTailLsn,
                /* [in] */ std::int64_t LatestRecoveredAtomicRedoOperationLsn,
                /* [in] */ KAllocator & allocator);

            Utilities::OperationData::CSPtr copyData_;
            bool isDone_;
        };
    }
}
