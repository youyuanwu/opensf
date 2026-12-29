// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // Used by SecondaryDrainManager to perform log tail truncation if false progress is detected
        //
        class TruncateTailManager final
            : public KObject<TruncateTailManager>
            , public KShared<TruncateTailManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(TruncateTailManager)

        public:

            static TruncateTailManager::SPtr Create(
                Utilities::PartitionedReplicaId const & traceId,
                ReplicatedLogManager & replicatedLogManager,
                TransactionMap & transactionsMap,
                TxnReplicator::IStateProviderManager & stateManager,
                IBackupLog & backupManager,
                std::int64_t tailLsn,
                TxnReplicator::ApplyContext::Enum falseProgressApplyContext,
                LogRecordLib::RecoveryPhysicalLogReader & recoveryLogsReader,
                LogRecordLib::InvalidLogRecords & invalidLogRecords,
                KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> TruncateTailAsync(LogRecordLib::LogRecord::SPtr & newTail) noexcept;

        private:

            TruncateTailManager(
                Utilities::PartitionedReplicaId const & traceId,
                ReplicatedLogManager & replicatedLogManager,
                TransactionMap & transactionsMap,
                TxnReplicator::IStateProviderManager & stateManager,
                IBackupLog & backupManager,
                std::int64_t tailLsn,
                TxnReplicator::ApplyContext::Enum falseProgressApplyContext,
                LogRecordLib::RecoveryPhysicalLogReader & recoveryLogsReader,
                LogRecordLib::InvalidLogRecords & invalidLogRecords);

            ReplicatedLogManager::SPtr const replicatedLogManager_;
            TransactionMap::SPtr const transactionsMap_;
            TxnReplicator::IStateProviderManager::SPtr const stateManager_;
            IBackupLog::SPtr const backupManager_;
            std::int64_t const tailLsn_;
            TxnReplicator::ApplyContext::Enum const falseProgressApplyContext_;
            LogRecordLib::RecoveryPhysicalLogReader::SPtr const recoveryLogsReader_;
            LogRecordLib::InvalidLogRecords::SPtr const invalidRecords_;
        };
    }
}
