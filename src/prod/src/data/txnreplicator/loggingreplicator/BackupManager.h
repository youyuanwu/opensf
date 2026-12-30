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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KString const & workFolder,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ IReplicatedLogManager & replicatedLogManager,
                /* [in] */ ILogManager & logManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ KAllocator & allocator);

        public:
            void Initialize(
                /* [in] */ TxnReplicator::IBackupRestoreProvider & backupRestoreProvider,
                /* [in] */ ICheckpointManager & checkpointManager,
                /* [in] */ IOperationProcessor & operationProcessor);

        public: // IBackupManager
            void SetLastCompletedBackupLogRecord(
                /* [in] */ LogRecordLib::BackupLogRecord const & backupLogRecord) override;

            LogRecordLib::BackupLogRecord::CSPtr GetLastCompletedBackupLogRecord() const override;

            void UndoLastCompletedBackupLogRecord() override;

            bool ShouldCleanState() const override;

            void StateCleaningComplete() override;

            bool IsLogUnavailableDueToRestore() const noexcept override;

            ktl::Awaitable<TxnReplicator::BackupInfo> BackupAsync(
                /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler) override;

            ktl::Awaitable<TxnReplicator::BackupInfo> BackupAsync(
                /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RestoreAsync(
                /* [in] */ KString const & backupFolder) override;

            ktl::Awaitable<void> RestoreAsync(
                /* [in] */ KString const & backupFolder,
                /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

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
                /* [in] */ KString const & workFolder,
                /* [in] */ KGuid const & partitionId,
                /* [in] */ std::int64_t replicaId,
                /* [in] */ KAllocator & allocator);

            static KString::CSPtr CreateRestoreFolderPath(
                /* [in] */ KString const & workFolder,
                /* [in] */ KGuid const & partitionId,
                /* [in] */ std::int64_t replicaId,
                /* [in] */ KAllocator & allocator);

        private:
            Common::Guid GenerateBackupId();

            ktl::Awaitable<void> PrepareBackupFolderAsync(
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ Common::Guid backupId);

            ktl::Awaitable<Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr> BackupStateManagerAndGetReplicatorLogsToBeBackedUpAsync(
                /* [in] */ Common::Guid backupId,
                /* [in] */ KString const & stateManagerBackupFolderPath,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            ktl::Awaitable<Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr> GetIncrementalLogRecordsAsync(
                /* [in] */ Common::Guid backupId,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr GetLogRecordsCallerHoldsLock(
                /* [in] */ LogRecordLib::LogRecord const & indexingLogRecord,
                /* [in] */ KString const & lockTakerName);

            Data::LogRecordLib::IndexingLogRecord::CSPtr GetIndexingLogRecordForFullBackup(
                /* [in] */ IReplicatedLogManager & replicatedLogManager);

            ktl::Awaitable<ReplicatorBackup> BackupReplicatorAsync(
                /* [in] */ Common::Guid backupId,
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ KString const & replicatorBackupFolder,
                /* [in] */ Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr> & logRecordsAsyncEnumerator,
                /* [in] */ ktl::CancellationToken const & cancellationToken);

            LogRecordLib::LogRecord::CSPtr FindFirstLogRecordForIncrementalBackup(
                /* [in] */ FABRIC_SEQUENCE_NUMBER highestBackedUpLSN,
                /* [in] */ Common::Guid const & backupId);

            ktl::Awaitable<ktl::StatusCode> WriteBackupMetadataFileAsync(
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ Common::Guid backupId,
                /* [in] */ Common::Guid parentBackupId,
                /* [in] */ ReplicatorBackup const & replicatorBackup,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> CallBackupCallbackAsync(
                /* [in] */ Common::Guid const & backupId,
                /* [in] */ TxnReplicator::BackupInfo const & backupInfo,
                /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept;

            ktl::Awaitable<ktl::StatusCode> ReplicateBackupLogRecordAsync(
                /* [in] */ Common::Guid const & backupId,
                /* [in] */ ReplicatorBackup const & replicatorBackup) noexcept;

            ktl::Awaitable<ktl::StatusCode> ReplicateAndAwaitBarrierLogRecordAsync(
                /* [in] */ Common::Guid const & backupId) noexcept;

            ktl::Awaitable<ktl::StatusCode> UnlockOnceApplyAndReplicationCompletesAsync(
                /* [in] */ LogRecordLib::BackupLogRecord & backupLogRecord) noexcept;

            ktl::Awaitable<ktl::StatusCode> RecoverRestoreDataAsync(
                /* [in] */ TxnReplicator::IBackupRestoreProvider & loggingReplicator,
                /* [in] */ Common::Guid & restoreId,
                /* [in] */ BackupFolderInfo const & backupFolderInfo) noexcept;

            virtual ktl::Awaitable<ktl::StatusCode> FinishRestoreAsync(
                /* [in] */ TxnReplicator::IBackupRestoreProvider & loggingReplicator,
                /* [in] */ TxnReplicator::Epoch & dataLossEpoch) noexcept;

        private: // Restore Token methods
            bool CheckIfRestoreTokenExists();

            ktl::Awaitable<void> CreateRestoreTokenAsync(
                /* [in] */ Common::Guid const & id);

            void DeleteRestoreToken(
                /* [in] */ Common::Guid const & id);

        private: // Locks
            ktl::Awaitable<void> AcquireEntryLock(
                /* [in] */ Common::Guid const & id,
                /* [in] */ Common::TimeSpan timeout,
                /* [in] */ LockRequester requester);
            void ReleaseEntryLock();

        private: // Drain related operations
            ktl::StatusCode StartDrainableBackupPhase() noexcept;
            void CompleteDrainableBackupPhase() noexcept;

        private: // ThrowIf
            void ThrowIfFullBackupIsMissing(
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ Common::Guid const & backupId);

            void ThrowIfAccumulatedIncrementalBackupLogsIsTooLarge(
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ Common::Guid const & backupId,
                /* [in] */ ReplicatorBackup const & replicatorBackup);

            void ThrowIfOnDataLossIsNotInflight();

            void ThrowIfInvalidState(
                /* [in] */ Common::Guid const & restoreId);

            void ThrowIfNotSafe(
                /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
                /* [in] */ BackupFolderInfo const & backupFolderInfo,
                /* [in] */ Common::Guid const & restoreId);

        private: // Helper functions
            TxnReplicator::IBackupRestoreProvider::SPtr  GetLoggingReplicator();
            ICheckpointManager::SPtr GetCheckpointManager();
            IOperationProcessor::SPtr GetOperationProcessor();

            void TraceException(
                /* [in] */ Common::Guid const & backupId,
                /* [in] */ std::wstring const & message,
                /* [in] */ ktl::Exception & exception) const;

        private:
            BackupManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KString const & workFolder,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ IReplicatedLogManager & replicatedLogManager,
                /* [in] */ ILogManager & logManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords);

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
