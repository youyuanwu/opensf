// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace Data
{
    namespace LoggingReplicator
    {
        class BackupManager final
            : public KObject<BackupManager>
            , public KShared<BackupManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
            , public IBackupManager
        {
            friend class LoggingReplicatorTests::BackupManagerTests;

            K_FORCE_SHARED(BackupManager);
            K_SHARED_INTERFACE_IMP(IBackupLog);

        public:
            static KStringView const FullMetadataFileName;
            static KStringView const IncrementalMetadataFileName;

            // Parent folder name
            static KStringView const BackupFolderName;

            // State manager folder name under parent
            static KStringView const StateManagerBackupFolderName;

            // Replicator folder name under parent.
            static KStringView const ReplicatorBackupFolderName;

            // Replicator log name under replicator folder.
            static KStringView const ReplicatorBackupLogName;

        public:
            static BackupManager::SPtr Create(
                Utilities::PartitionedReplicaId const & traceId,
                KString const & workFolder,
                TxnReplicator::IStateProviderManager & stateManager,
                IReplicatedLogManager & replicatedLogManager,
                ILogManager & logManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                LogRecordLib::InvalidLogRecords & invalidLogRecords,
                KAllocator & allocator);

        public:
            void Initialize(
                TxnReplicator::IBackupRestoreProvider & backupRestoreProvider,
                ICheckpointManager & checkpointManager,
                IOperationProcessor & operationProcessor);

        public: // IBackupManager
            void SetLastCompletedBackupLogRecord(
                LogRecordLib::BackupLogRecord const & backupLogRecord) override;

            LogRecordLib::BackupLogRecord::CSPtr GetLastCompletedBackupLogRecord() const override;

            void UndoLastCompletedBackupLogRecord() override;

            bool ShouldCleanState() const override;

            void StateCleaningComplete() override;

            bool IsLogUnavailableDueToRestore() const noexcept override;

            ktl::Awaitable<TxnReplicator::BackupInfo> BackupAsync(
                TxnReplicator::IBackupCallbackHandler & backupCallbackHandler) override;

            ktl::Awaitable<TxnReplicator::BackupInfo> BackupAsync(
                TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                FABRIC_BACKUP_OPTION backupOption,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RestoreAsync(
                KString const & backupFolder) override;

            ktl::Awaitable<void> RestoreAsync(
                KString const & backupFolder,
                FABRIC_RESTORE_POLICY restorePolicy,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) override;

            void EnableBackup() noexcept override;
            ktl::Awaitable<void> DisableBackupAndDrainAsync() override;

            void EnableRestore() noexcept override;
            void DisableRestore() noexcept override;

            ktl::StatusCode DeletePersistedState() noexcept override;

        private:
            enum LockRequester
            {
                Backup,
                Restore
            };

        private:
            static KString::CSPtr CreateBackupFolderPath(
                KString const & workFolder,
                KGuid const & partitionId,
                std::int64_t replicaId,
                KAllocator & allocator);

            static KString::CSPtr CreateRestoreFolderPath(
                KString const & workFolder,
                KGuid const & partitionId,
                std::int64_t replicaId,
                KAllocator & allocator);

        private:
            Common::Guid GenerateBackupId();

            ktl::Awaitable<void> PrepareBackupFolderAsync(
                FABRIC_BACKUP_OPTION backupOption,
                Common::Guid backupId);

            ktl::Awaitable<Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr> BackupStateManagerAndGetReplicatorLogsToBeBackedUpAsync(
                Common::Guid backupId,
                KString const & stateManagerBackupFolderPath,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr> GetIncrementalLogRecordsAsync(
                Common::Guid backupId,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken);

            Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr GetLogRecordsCallerHoldsLock(
                LogRecordLib::LogRecord const & indexingLogRecord,
                KString const & lockTakerName);

            Data::LogRecordLib::IndexingLogRecord::CSPtr GetIndexingLogRecordForFullBackup(
                IReplicatedLogManager & replicatedLogManager);

            ktl::Awaitable<ReplicatorBackup> BackupReplicatorAsync(
                Common::Guid backupId,
                FABRIC_BACKUP_OPTION backupOption,
                KString const & replicatorBackupFolder,
                Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr> & logRecordsAsyncEnumerator,
                ktl::CancellationToken const & cancellationToken);

            LogRecordLib::LogRecord::CSPtr FindFirstLogRecordForIncrementalBackup(
                FABRIC_SEQUENCE_NUMBER highestBackedUpLSN,
                Common::Guid const & backupId);

            ktl::Awaitable<ktl::StatusCode> WriteBackupMetadataFileAsync(
                FABRIC_BACKUP_OPTION backupOption,
                Common::Guid backupId,
                Common::Guid parentBackupId,
                ReplicatorBackup const & replicatorBackup,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CallBackupCallbackAsync(
                Common::Guid const & backupId,
                TxnReplicator::BackupInfo const & backupInfo,
                TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ReplicateBackupLogRecordAsync(
                Common::Guid const & backupId,
                ReplicatorBackup const & replicatorBackup) noexcept;

            ktl::Awaitable<ktl::StatusCode> ReplicateAndAwaitBarrierLogRecordAsync(
                Common::Guid const & backupId) noexcept;

            ktl::Awaitable<ktl::StatusCode> UnlockOnceApplyAndReplicationCompletesAsync(
                LogRecordLib::BackupLogRecord & backupLogRecord) noexcept;

            ktl::Awaitable<ktl::StatusCode> RecoverRestoreDataAsync(
                TxnReplicator::IBackupRestoreProvider & loggingReplicator,
                Common::Guid & restoreId,
                BackupFolderInfo const & backupFolderInfo) noexcept;

            virtual ktl::Awaitable<ktl::StatusCode> FinishRestoreAsync(
                TxnReplicator::IBackupRestoreProvider & loggingReplicator,
                TxnReplicator::Epoch & dataLossEpoch) noexcept;

        private: // Restore Token methods
            bool CheckIfRestoreTokenExists();

            ktl::Awaitable<void> CreateRestoreTokenAsync(
                Common::Guid const & id);

            void DeleteRestoreToken(
                Common::Guid const & id);

        private: // Locks
            ktl::Awaitable<void> AcquireEntryLock(
                Common::Guid const & id,
                Common::TimeSpan timeout,
                LockRequester requester);
            void ReleaseEntryLock();

        private: // Drain related operations
            ktl::StatusCode StartDrainableBackupPhase() noexcept;
            void CompleteDrainableBackupPhase() noexcept;

        private: // ThrowIf
            void ThrowIfFullBackupIsMissing(
                FABRIC_BACKUP_OPTION backupOption,
                Common::Guid const & backupId);

            void ThrowIfAccumulatedIncrementalBackupLogsIsTooLarge(
                FABRIC_BACKUP_OPTION backupOption,
                Common::Guid const & backupId,
                ReplicatorBackup const & replicatorBackup);

            void ThrowIfOnDataLossIsNotInflight();

            void ThrowIfInvalidState(
                Common::Guid const & restoreId);

            void ThrowIfNotSafe(
                FABRIC_RESTORE_POLICY restorePolicy,
                BackupFolderInfo const & backupFolderInfo,
                Common::Guid const & restoreId);

        private: // Helper functions
            TxnReplicator::IBackupRestoreProvider::SPtr  GetLoggingReplicator();
            ICheckpointManager::SPtr GetCheckpointManager();
            IOperationProcessor::SPtr GetOperationProcessor();

            void TraceException(
                Common::Guid const & backupId,
                std::wstring const & message,
                ktl::Exception & exception) const;

        private:
            BackupManager(
                Utilities::PartitionedReplicaId const & traceId,
                KString const & workFolder,
                TxnReplicator::IStateProviderManager & stateManager,
                IReplicatedLogManager & replicatedLogManager,
                ILogManager & logManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                LogRecordLib::InvalidLogRecords & invalidLogRecords);

        private:
            static std::int32_t const StartingBackoffInMilliSeconds = 500;
            static std::int32_t const MaxRetryCount = 7;
            static KStringView const RestoreFolderName;
            static KStringView const RestoreTokenName;

        private: // Initializer list const.
            TxnReplicator::IStateProviderManager::SPtr const stateManagerSPtr_;
            IReplicatedLogManager::SPtr const replicatedLogManagerSPtr_;
            ILogManager::SPtr const logManagerSPtr_;
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            LogRecordLib::InvalidLogRecords::SPtr const invalidLogRecordsSPtr_;
            KString::CSPtr const backupFolderCSPtr_;
            KString::CSPtr const lrBackupFolderCSPtr_;
            KString::CSPtr const smBackupFolderCSPtr_;
            KString::CSPtr const fullMetadataFilePathCSPtr_;
            KString::CSPtr const incrementalMetadataFilePathCSPtr_;
            KString::CSPtr const restoreTokenFolderPathCSPtr_;
            KString::CSPtr const restoreTokenFilePathCSPtr_;
            KString::CSPtr const replicatorLogBackupFilePathCSPtr_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;

        private: // Members for drainable backup logic.
            std::mutex backupDrainLock_;
            bool isBackupDrainablePhaseAllowed_ = false;
            bool isBackupPhaseInflight_ = false;
            bool isLogUnavailableDueToRestore_ = false;
            ktl::AwaitableCompletionSource<void>::SPtr drainBackupCallBackAcsSPtr_;

        private: 
            volatile bool isOnDataLossInProgress_ = false;

        private: // Set once.
            KWeakRef<TxnReplicator::IBackupRestoreProvider>::SPtr backupRestoreProviderWRef_;
            KWeakRef<ICheckpointManager>::SPtr checkpointManagerWRef_;
            KWeakRef<IOperationProcessor>::SPtr operationProcessorWRef_;

            // Note: change SpinLock to ReaderWriterAsyncLock for the reason that coroutine will cause thread change thus
            // we can not guarantee acquire lock and release lock in the same thread.
            Data::Utilities::ReaderWriterAsyncLock::SPtr backupAndRestoreLock_;
            
        private:
            /// <summary>
            /// The last completed backup log record.
            /// </summary>
            Utilities::ThreadSafeCSPtrCache<LogRecordLib::BackupLogRecord> lastCompletedBackupLogRecordThreadSafeCache_;
           
        private:
            /// <summary>
            /// Test variable that causes the DeleteRestoreToken call to no-op instead of deleting the token. 
            /// </summary>
            bool testFlagNoOpDeleteRestoreToken_ = false;

            /// <summary>
            /// Test variable that causes the DeleteRestoreToken call to no-op instead of deleting the token. 
            /// </summary>
            bool testFlagFailRestoreData_ = false;
        };
    }
}
