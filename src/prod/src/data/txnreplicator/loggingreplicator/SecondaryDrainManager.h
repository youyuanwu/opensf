// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class SecondaryDrainManager final
            : public KObject<SecondaryDrainManager>
            , public KShared<SecondaryDrainManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(SecondaryDrainManager)

        public:

            static SecondaryDrainManager::SPtr Create(
                Utilities::PartitionedReplicaId const & traceId,
                RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                RoleContextDrainState & roleContextDrainState,
                OperationProcessor & recordsProcessor,
                IStateReplicator & fabricReplicator,
                IBackupLog & backupManager,
                CheckpointManager & checkpointManager,
                TransactionManager & transactionManager,
                ReplicatedLogManager & replicatedLogManager,
                TxnReplicator::IStateProviderManager & stateManager,
                RecoveryManager & recoveryManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                LogRecordLib::InvalidLogRecords & invalidLogRecords,
                KAllocator & allocator);

            void Reuse();

            void OnSuccessfulRecovery(std::int64_t recoveredLsn);

            ktl::Awaitable<void> WaitForCopyAndReplicationDrainToCompleteAsync();

            ktl::Awaitable<void> WaitForCopyDrainToCompleteAsync();

            void StartBuildingSecondary();

            __declspec(property(get = get_ReadConsistentAfterLsn)) std::int64_t ReadConsistentAfterLsn;
            std::int64_t get_ReadConsistentAfterLsn() const
            {
                return readConsistentAfterLsn_;
            }

            void Test_SetTestHookContext(TestHooks::TestHookContext const &);

        private:

            // This is used primarly in the copy drain logic where a batch of copy operations must synchronize on an atomic count before ack-ing the upper level operation
            // However, since using atomic is not possible (due to the variable going out of scope after 1 copy operation gets drained), we need a shared pointer version of it
            class SharedAtomicLong
                : public KObject<SharedAtomicLong>
                , public KShared<SharedAtomicLong>
            {
                K_FORCE_SHARED(SharedAtomicLong)

            public:
                static SharedAtomicLong::SPtr Create(
                    long startingCount,
                    KAllocator & allocator);

                long DecrementAndGet();

            private:
                SharedAtomicLong(long startingCount);

                Common::atomic_long long_;
            };

            SecondaryDrainManager(
                Utilities::PartitionedReplicaId const & traceId,
                RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                RoleContextDrainState & roleContextDrainState,
                OperationProcessor & recordsProcessor,
                IStateReplicator & fabricReplicator,
                IBackupLog & backupManager,
                CheckpointManager & checkpointManager,
                TransactionManager & transactionManager,
                ReplicatedLogManager & replicatedLogManager,
                TxnReplicator::IStateProviderManager & stateManager,
                RecoveryManager & recoveryManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                LogRecordLib::InvalidLogRecords & invalidLogRecords);

            static void ProcessDuplicateRecord(LogRecordLib::LogRecord & record);

            void InitializeCopyAndReplicationDrainTcs();

            ktl::Task BuildSecondaryAsync();

            ktl::Awaitable<ktl::StatusCode> BuildSecondaryInternalAsync();

            bool CopiedUpdateEpoch(LogRecordLib::UpdateEpochLogRecord & record);

            ktl::Awaitable<ktl::StatusCode> CopyOrBuildReplicaAsync(IOperationStream & copyStream);

            ktl::Awaitable<ktl::StatusCode> DrainCopyStreamAsync(
                IOperationStream & copyStream,
                IOperation * operation,
                LogRecordLib::BeginCheckpointLogRecord * copiedCheckpointRecord,
                bool renamedCopyLogSuccessfully);

            ktl::Awaitable<ktl::StatusCode> DrainReplicationStreamAsync(IOperationStream & replicationStream);

            ktl::Awaitable<ktl::StatusCode> DrainStateStreamAsync(
                IOperationStream & copyStateStream,
                IOperation::SPtr & result);

            ktl::Awaitable<void> LogLogicalRecordOnSecondaryAsync(LogRecordLib::LogicalLogRecord & record);

            void StartLoggingOnSecondary(LogRecordLib::LogicalLogRecord & record);

            ktl::Awaitable<ktl::StatusCode> TruncateTailAsync(std::int64_t tailLsn);

            ktl::Awaitable<ktl::StatusCode> TruncateTailIfNecessary(
                IOperationStream & copyStream,
                IOperation::SPtr & result);

            ktl::Task AwaitFlushingCopiedRecordTask(
                LogRecordLib::LogicalLogRecord & copiedRecord,
                SharedAtomicLong & flushesOutstanding,
                ktl::AwaitableCompletionSource<void> & allRecordsFlushedTcs);

            ktl::Task AcknowledgeCopyOperationTask(
                ktl::AwaitableCompletionSource<void> & allRecordsFlushedTcs,
                IOperation & operation,
                Common::atomic_long & acksOutstanding,
                ktl::AwaitableCompletionSource<void> & allOperationsAckedTcs);

            ktl::Task AwaitFlushingReplicatedRecordTask(
                LogRecordLib::LogicalLogRecord & replicatedRecord,
                IOperation & operation,
                std::int64_t operationSize,
                Common::atomic_long & acksOutstanding,
                Common::atomic_long & bytesOutstanding,
                ktl::AwaitableCompletionSource<void> & allOperationsAckedTcs);

            ReplicatedLogManager::SPtr const replicatedLogManager_;
            CheckpointManager::SPtr const checkpointManager_;
            TransactionManager::SPtr const transactionManager_;
            IStateReplicator::SPtr const fabricReplicator_;
            IBackupLog::SPtr const backupManager_;
            TxnReplicator::IStateProviderManager::SPtr const stateManager_;
            RecoveryManager::SPtr const recoveryManager_;

            RoleContextDrainState::SPtr const roleContextDrainState_;
            OperationProcessor::SPtr const recordsProcessor_;
            std::int64_t copiedUptoLsn_;

            LogRecordLib::InvalidLogRecords::SPtr const invalidLogRecords_;

            RecoveredOrCopiedCheckpointState::SPtr const recoveredOrCopiedCheckpointState_;

            // Pointer to a config object shared throughout this replicator instance
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;

            ktl::AwaitableCompletionSource<void>::SPtr copyStreamDrainCompletionTcs_;
            ktl::AwaitableCompletionSource<void>::SPtr replicationStreamDrainCompletionTcs_;

            std::int64_t readConsistentAfterLsn_;

            // Used for fault injection from FabricTest
            //
            TestHooks::TestHookContext testHookContext_;
        };
    }
}
