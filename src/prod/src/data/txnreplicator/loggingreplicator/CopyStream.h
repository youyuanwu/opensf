// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Data
{
    namespace LoggingReplicator
    {
        class CopyStream final
            : public TxnReplicator::OperationDataStream
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(CopyStream)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            typedef KDelegate<ktl::Awaitable<ktl::StatusCode>(std::int64_t)> WaitForLogFlushUpToLsnCallback;

            static CopyStream::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ TxnReplicator::IStateProviderManager& stateManager,
                /* [in] */ ICheckpointManager & checkpointManager,
                /* [in] */ WaitForLogFlushUpToLsnCallback const & waitForLogFlushUptoLsn,
                /* [in] */ std::int64_t replicaId,
                /* [in] */ std::int64_t uptoLsn,
                /* [in] */ TxnReplicator::OperationDataStream & copyContext,
                /* [in] */ LogRecordLib::CopyStageBuffers & copyStageBuffers,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ bool hasPersistedState,
                /* [in] */ KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> GetNextAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ Utilities::OperationData::CSPtr & result) noexcept override;

            void Dispose() override;

        private:
            CopyStream(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ ICheckpointManager & checkpointManager,
                /* [in] */ WaitForLogFlushUpToLsnCallback const & waitForLogFlushUptoLsn,
                /* [in] */ std::int64_t replicaId,
                /* [in] */ std::int64_t uptoLsn,
                /* [in] */ TxnReplicator::OperationDataStream & copyContext,
                /* [in] */ LogRecordLib::CopyStageBuffers & copyStageBuffers,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ bool hasPersistedState,
                /* [in] */ KAllocator & allocator);

            ktl::Awaitable<ktl::StatusCode> GetNextAsyncSafe(
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                Utilities::OperationData::CSPtr & result);

            //
            // returns the metadata for the copied state that contains:
            // - version of the copy metadata state
            // - progress ProgressVectorEntry of the copied checkpoint
            // - copied Checkpoints Epoch
            // - sequence number of the first operation in the log to be copied
            // - sequence number of the copied checkpoints sequence number
            // - uptoSequence number for the copy provided by the volatile replicator
            // - highest possible the state providers could have copied
            //
            Utilities::OperationData::CSPtr GetCopyMetadata(/* [in] */ LogRecordLib::CopyStage::Enum copyStageToWrite);

            Utilities::OperationData::CSPtr GetCopyStateMetadata();

            // Returns the copy batch size
            // Returns 1 if the configured CopyBatchSizeInKB is greater than MaxReplicationMessageSize
            std::int64_t GetCopyBatchSizeInBytes();

            std::uint32_t const copyMetadataVersion_ = 1;
            std::uint32_t const copyStateMetadataVersion_ = 1;
            // 2 * sizeof(int) + sizeof(long)
            std::uint32_t const copyMetadataByteSize_ = 16;
            // sizeof(int) + 6 * sizeof(long)
            std::uint32_t const copyStateMetadataByteSizeNotIncludingProgressVector_ = 52;

            ReplicatedLogManager::SPtr const replicatedLogManager_;
            ICheckpointManager::SPtr const checkpointManager_;
            TxnReplicator::IStateProviderManager::SPtr const stateManager_;
            std::int64_t const replicaId_;

            LogRecordLib::CopyStageBuffers::SPtr const copyStageBuffers_;

            // Pointer to a config object shared throughout this replicator instance
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            bool hasPersistedState_ = true;

            TxnReplicator::OperationDataStream::SPtr copyContext_;
            
            KDelegate<ktl::Awaitable<ktl::StatusCode>(std::int64_t)> waitForLogFlushUptoLsn_;
            LogRecordLib::BeginCheckpointLogRecord::SPtr beginCheckpointRecord_;
            std::uint32_t copiedRecordNumber_;
            LogRecordLib::CopyStage::Enum copyStage_;
            TxnReplicator::OperationDataStream::SPtr copyStateStream_;
            
            std::int64_t currentTargetLsn_;
            std::int64_t latestRecoveredAtomicRedoOperationLsn_;
            Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr logRecordsToCopy_;
            std::int64_t sourceStartingLsn_;
            
            TxnReplicator::Epoch targetLogHeadEpoch_;
            std::int64_t targetLogHeadLsn_;
            LogRecordLib::ProgressVector::SPtr targetProgressVector_;
            std::int64_t targetReplicaId_;
            std::int64_t targetStartingLsn_;
            
            std::int64_t uptoLsn_;
            Utilities::BinaryWriter bw_;

#ifdef DBG
            Common::StopwatchTime previousGetNextCallReturnedTime_;
#endif

            bool isDisposed_;

            // Maximum replication message size from V1 replicator
            std::int64_t const maxReplicationMessageSizeInBytes_;
        };
    }
}
