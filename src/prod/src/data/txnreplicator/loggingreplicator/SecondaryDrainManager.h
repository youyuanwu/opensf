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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                /* [in] */ RoleContextDrainState & roleContextDrainState,
                /* [in] */ OperationProcessor & recordsProcessor,
                /* [in] */ IStateReplicator & fabricReplicator,
                /* [in] */ IBackupLog & backupManager,
                /* [in] */ CheckpointManager & checkpointManager,
                /* [in] */ TransactionManager & transactionManager,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ RecoveryManager & recoveryManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ KAllocator & allocator);

            void Reuse();

            void OnSuccessfulRecovery(/* [in] */ std::int64_t recoveredLsn);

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
                    /* [in] */ long startingCount,
                    /* [in] */ KAllocator & allocator);

                long DecrementAndGet();

            private:
                SharedAtomicLong(/* [in] */ long startingCount);

                Common::atomic_long long_;
            };

            SecondaryDrainManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                /* [in] */ RoleContextDrainState & roleContextDrainState,
                /* [in] */ OperationProcessor & recordsProcessor,
                /* [in] */ IStateReplicator & fabricReplicator,
                /* [in] */ IBackupLog & backupManager,
                /* [in] */ CheckpointManager & checkpointManager,
                /* [in] */ TransactionManager & transactionManager,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ RecoveryManager & recoveryManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords);

            static void ProcessDuplicateRecord(/* [in] */ LogRecordLib::LogRecord & record);

            void InitializeCopyAndReplicationDrainTcs();

            ktl::Task BuildSecondaryAsync();

            ktl::Awaitable<ktl::StatusCode> BuildSecondaryInternalAsync();

            bool CopiedUpdateEpoch(/* [in] */ LogRecordLib::UpdateEpochLogRecord & record);

            ktl::Awaitable<ktl::StatusCode> CopyOrBuildReplicaAsync(/* [in] */ IOperationStream & copyStream);

            ktl::Awaitable<ktl::StatusCode> DrainCopyStreamAsync(
                /* [in] */ IOperationStream & copyStream,
                /* [in] */ IOperation * operation,
                /* [in] */ LogRecordLib::BeginCheckpointLogRecord * copiedCheckpointRecord,
                /* [in] */ bool renamedCopyLogSuccessfully);

            ktl::Awaitable<ktl::StatusCode> DrainReplicationStreamAsync(/* [in] */ IOperationStream & replicationStream);

            ktl::Awaitable<ktl::StatusCode> DrainStateStreamAsync(
                /* [in] */ IOperationStream & copyStateStream,
                /* [out] */ IOperation::SPtr & result);

            ktl::Awaitable<void> LogLogicalRecordOnSecondaryAsync(/* [in] */ LogRecordLib::LogicalLogRecord & record);

            void StartLoggingOnSecondary(/* [in] */ LogRecordLib::LogicalLogRecord & record);

            ktl::Awaitable<ktl::StatusCode> TruncateTailAsync(/* [in] */ std::int64_t tailLsn);

            ktl::Awaitable<ktl::StatusCode> TruncateTailIfNecessary(
                /* [in] */ IOperationStream & copyStream,
                /* [out] */ IOperation::SPtr & result);

            ktl::Task AwaitFlushingCopiedRecordTask(
                /* [in] */ LogRecordLib::LogicalLogRecord & copiedRecord,
                /* [in][out] */ SharedAtomicLong & flushesOutstanding,
                /* [in] */ ktl::AwaitableCompletionSource<void> & allRecordsFlushedTcs);

            ktl::Task AcknowledgeCopyOperationTask(
                /* [in] */ ktl::AwaitableCompletionSource<void> & allRecordsFlushedTcs,
                /* [in] */ IOperation & operation,
                /* [in][out] */ Common::atomic_long & acksOutstanding,
                /* [in] */ ktl::AwaitableCompletionSource<void> & allOperationsAckedTcs);

            ktl::Task AwaitFlushingReplicatedRecordTask(
                /* [in] */ LogRecordLib::LogicalLogRecord & replicatedRecord,
                /* [in] */ IOperation & operation,
                /* [in] */ std::int64_t operationSize,
                /* [in][out] */ Common::atomic_long & acksOutstanding,
                /* [in][out] */ Common::atomic_long & bytesOutstanding,
                /* [in] */ ktl::AwaitableCompletionSource<void> & allOperationsAckedTcs);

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
