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
        class LoggingReplicatorImpl
            : public KObject<LoggingReplicatorImpl>
            , public TxnReplicator::IVersionProvider
            , public KShared<LoggingReplicatorImpl>
            , public TxnReplicator::ILoggingReplicator
            , public IFlushCallbackProcessor
            , public ICompletedRecordsProcessor
            , public TxnReplicator::IBackupRestoreProvider
            , public KWeakRefType<LoggingReplicatorImpl>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(LoggingReplicatorImpl)
            K_SHARED_INTERFACE_IMP(IDisposable)
            K_SHARED_INTERFACE_IMP(ITransactionManager)
            K_SHARED_INTERFACE_IMP(ITransactionVersionManager)
            K_SHARED_INTERFACE_IMP(IFlushCallbackProcessor)
            K_SHARED_INTERFACE_IMP(ICompletedRecordsProcessor)
            K_SHARED_INTERFACE_IMP(ILoggingReplicator)
            K_SHARED_INTERFACE_IMP(IVersionManager)
            K_SHARED_INTERFACE_IMP(IVersionProvider)
            K_SHARED_INTERFACE_IMP(IBackupRestoreProvider)
            K_WEAKREF_INTERFACE_IMP(ILoggingReplicator, LoggingReplicatorImpl)
            K_WEAKREF_INTERFACE_IMP(ITransactionManager, LoggingReplicatorImpl)
            K_WEAKREF_INTERFACE_IMP(IFlushCallbackProcessor, LoggingReplicatorImpl)
            K_WEAKREF_INTERFACE_IMP(ICompletedRecordsProcessor, LoggingReplicatorImpl)
            K_WEAKREF_INTERFACE_IMP(IVersionProvider, LoggingReplicatorImpl)
            K_WEAKREF_INTERFACE_IMP(IBackupRestoreProvider, LoggingReplicatorImpl)

        public:

            static LoggingReplicatorImpl::SPtr Create(
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders const & runtimeFolders,
                Data::Utilities::IStatefulPartition & partition,
                IStateReplicator & stateReplicator,
                TxnReplicator::IStateProviderManager & stateManager,
                KString const & logDirectory,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                Data::Log::LogManager & dataLogManager,
                TxnReplicator::IDataLossHandler & dataLossHandler,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                bool hasPersistedState,
                KAllocator& allocator,
                IStateProvider::SPtr & stateProvider);

            bool get_HasPersistedState() const override;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                TxnReplicator::RecoveryInformation & recoveryInformation) noexcept override;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                TxnReplicator::IBackupFolderInfo const * const backupFolderInfo,
                TxnReplicator::RecoveryInformation & recoveryInformation) noexcept override;

            ktl::Awaitable<ktl::StatusCode> PerformRecoveryAsync(TxnReplicator::RecoveryInformation const & recoveryInfo) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomeActiveSecondaryAsync(StateManagerBecomeSecondaryDelegate stateManagerBecomeSecondaryDelegate) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomeIdleSecondaryAsync() noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomeNoneAsync() noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomePrimaryAsync(bool isForRestore) noexcept override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() noexcept override;

            ktl::StatusCode GetSafeLsnToRemoveStateProvider(std::int64_t & lsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync() noexcept override;

            ktl::Awaitable<ktl::StatusCode> PrepareForRestoreAsync() noexcept override;

            void Dispose() override;
             
            bool IsReadable() noexcept override;

            ktl::StatusCode GetLastStableSequenceNumber(std::int64_t & lsn) noexcept override;

            ktl::StatusCode GetLastCommittedSequenceNumber(std::int64_t & lsn) noexcept override;

            ktl::StatusCode GetCurrentEpoch(FABRIC_EPOCH & epoch) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BackupAsync(
                TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                TxnReplicator::BackupInfo & backupInfo) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BackupAsync(
                TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                FABRIC_BACKUP_OPTION backupOption,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken,
                TxnReplicator::BackupInfo & backupInfo) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RestoreAsync(
                KString const & backupFolder) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RestoreAsync(
                KString const & backupFolder,
                FABRIC_RESTORE_POLICY restorePolicy,
                Common::TimeSpan const & timeout,
                ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::StatusCode GetVersion(std::int64_t & version) const noexcept override;
            
#pragma region IVersionManager: used to forward calls in to Version Manager from TransactionalReplicator
            ktl::Awaitable<ktl::StatusCode> TryRemoveCheckpointAsync(
                std::int64_t checkpointLsnToBeRemoved,
                std::int64_t nextCheckpointLsn) noexcept override;

            ktl::StatusCode TryRemoveVersion(
                std::int64_t stateProviderId,
                std::int64_t commitLsn,
                std::int64_t nextCommitLsn,
                TxnReplicator::TryRemoveVersionResult::SPtr & result) noexcept override;
#pragma endregion 

            __declspec(property(get = get_Role)) FABRIC_REPLICA_ROLE Role;
            FABRIC_REPLICA_ROLE get_Role() const override
            {
                return roleContextDrainState_->ReplicaRole;
            }

            ktl::StatusCode CreateTransaction(KSharedPtr<TxnReplicator::Transaction> & transaction) noexcept override
            {
                transaction = nullptr;

                ASSERT_IFNOT(
                    false,
                    "{0}: LoggingReplicatorImpl::CreateTransaction() should never be called",
                    TraceId);

                return STATUS_NOT_IMPLEMENTED;
            }

            ktl::StatusCode CreateAtomicOperation(KSharedPtr<TxnReplicator::AtomicOperation> & atomicOperation) noexcept override
            {
                atomicOperation = nullptr;

                ASSERT_IFNOT(
                    false,
                    "{0}: LoggingReplicatorImpl::CreateAtomicOperation() should never be called",
                    TraceId);

                return STATUS_NOT_IMPLEMENTED;
            }

            ktl::StatusCode CreateAtomicRedoOperation(KSharedPtr<TxnReplicator::AtomicRedoOperation> & atomicRedoOperation) noexcept override
            {
                atomicRedoOperation = nullptr;

                ASSERT_IFNOT(
                    false,
                    "{0}: LoggingReplicatorImpl::CreateAtomicRedoOperation() should never be called",
                    TraceId);

                return STATUS_NOT_IMPLEMENTED;
            }

            ktl::StatusCode SingleOperationTransactionAbortUnlock(
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const & operationContext) noexcept override
            {
                static_cast<void>(stateProviderId);
                static_cast<void>(operationContext);

                ASSERT_IFNOT(
                    false,
                    "{0}: LoggingReplicatorImpl::SingleOperationTransactionAbortUnlock() should never be called",
                    TraceId);

                return STATUS_NOT_IMPLEMENTED;
            }

            ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
                std::int64_t stateProviderId,
                std::int64_t transactionId) noexcept override
            {
                static_cast<void>(stateProviderId);
                static_cast<void>(transactionId);
                ASSERT_IFNOT(
                    false,
                    "{0}: LoggingReplicatorImpl::ErrorIfStateProviderIsNotRegistered() should never be called",
                    TraceId);

                return STATUS_NOT_IMPLEMENTED;
            }

            // Transaction operations
            ktl::StatusCode BeginTransaction(
                TxnReplicator::Transaction & transaction,
                Data::Utilities::OperationData const * const metaData,
                Data::Utilities::OperationData const * const undo,
                Data::Utilities::OperationData const * const redo,
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                TxnReplicator::Transaction & transaction,
                Data::Utilities::OperationData const * const metaData,
                Data::Utilities::OperationData const * const undo,
                Data::Utilities::OperationData const * const redo,
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & lsn) noexcept override;

            ktl::StatusCode AddOperation(
                TxnReplicator::Transaction & transaction,
                Data::Utilities::OperationData const * const metaData,
                Data::Utilities::OperationData const * const undo,
                Data::Utilities::OperationData const * const redo,
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicOperation & atomicOperation,
                Data::Utilities::OperationData const * const metaData,
                Data::Utilities::OperationData const * const undo,
                Data::Utilities::OperationData const * const redo,
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & lsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                Data::Utilities::OperationData const * const metaData,
                Data::Utilities::OperationData const * const redo,
                std::int64_t stateProviderId,
                TxnReplicator::OperationContext const * const operationContext,
                std::int64_t & lsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> CommitTransactionAsync(
                TxnReplicator::Transaction & transaction,
                std::int64_t & commitLsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AbortTransactionAsync(
                TxnReplicator::Transaction & transaction,
                std::int64_t & abortLsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RegisterAsync(std::int64_t & lsn) noexcept override;

            ktl::StatusCode UnRegister(std::int64_t visibilityVersionNumber) noexcept override;

            void Reuse();

            ktl::Awaitable<ktl::StatusCode> OnDataLossAsync(bool & wasDataLost) noexcept;

            ktl::Awaitable<ktl::StatusCode> UpdateEpochAsync(
                TxnReplicator::Epoch const & epoch,
                std::int64_t lastLsnInPreviousEpoch) noexcept;

            ktl::StatusCode GetCopyContext(TxnReplicator::IOperationDataStream::SPtr & result) noexcept;

            ktl::StatusCode GetCopyState(
                std::int64_t uptoLsn,
                TxnReplicator::OperationDataStream & copyContext,
                TxnReplicator::IOperationDataStream::SPtr & result) noexcept;

            void Test_SetTestHookContext(TestHooks::TestHookContext const &);

            ktl::StatusCode Test_GetPeriodicCheckpointAndTruncationTimestampTicks(
                std::int64_t & lastPeriodicCheckpointTimeTicks,
                std::int64_t & lastPeriodicTruncationTimeTicks) noexcept override;

        public: // Notification APIs
            ktl::StatusCode RegisterTransactionChangeHandler(
                TxnReplicator::ITransactionChangeHandler & transactionChangeHandler) noexcept override;

            ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept override;

        public: // Test Support

            ktl::StatusCode Test_RequestCheckpointAfterNextTransaction() noexcept override;

        private: 

            //
            // Indicates state of the primary 
            //
            typedef enum PrimaryElectionStatus
            {
                //
                // Replica that is not a primary.
                // 
                None = 0,

                //
                // Primary that is being demoted in favor of promoting an active secondary in configuration set.
                //
                SwappingOut = 1,

                //
                // Replica that retained the primary status across a failover.
                // Will only start executing when Reliability introduces reconfiguration free partition wide restarts.
                //
                Retained = 2,

                //
                // Replica that has been elected to be the new Primary (common case).
                //
                Elected = 3,

                //
                // Replica that has established it self as the new Primary
                // This means that it has started to replicate and log a Barrier log record.
                //
                Established = 4,
            }PrimaryElectionStatus;

            LoggingReplicatorImpl(
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders const & runtimeFolders,
                Data::Utilities::IStatefulPartition & partition,
                IStateReplicator & stateReplicator,
                LogRecordLib::InvalidLogRecords & invalidLogRecords_,
                TxnReplicator::IStateProviderManager & stateManager,
                KString const & logDirectory,
                LogManager & logManager,
                RoleContextDrainState & roleContextDrainState,
                RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                ReplicatedLogManager & replicatedLogManager,
                TxnReplicator::IInternalVersionManager & versionManager,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                TxnReplicator::IDataLossHandler & dataLossHandler,
                TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                bool hasPersistedState,
                IStateProvider::SPtr & stateProvider);
            
            ktl::StatusCode ErrorIfNoWriteStatus() const noexcept;

            //
            // This method ensures that the first ever replicated record on a new primary is a barrier
            //
            ktl::Awaitable<ktl::StatusCode> ReplicateBarrierIfPrimaryStatusIsBelowEstablishedAsync() noexcept;

            ktl::StatusCode ReplicateBarrierIfPrimaryStatusIsBelowEstablished() noexcept;

            ktl::Awaitable<void> AwaitProcessingBarrierRecord(LogRecordLib::BarrierLogRecord & barrierLogRecord) noexcept;

            ktl::Awaitable<FABRIC_REPLICA_ROLE> PrepareForReplicaRoleTransitionAsync(FABRIC_REPLICA_ROLE newRole) noexcept;

            ktl::Awaitable<void> QuiesceReplicaActivityAsync() noexcept;

            ktl::Task AbortPendingTransactionsOrAddBarrierOnBecomingPrimary(
                KSharedArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr>::SPtr abortingTransactions,
                Utilities::ThreadSafeSPtrCache<ktl::AwaitableCompletionSource<void>> & completingSource,
                Utilities::ThreadSafeSPtrCache<ktl::CancellationTokenSource> & cts) noexcept;

            ktl::Awaitable<ktl::StatusCode> CancelTheAbortingOfTransactionsIfNecessaryAsync() noexcept override;

            void ProcessFlushedRecordsCallback(LoggedRecords const & loggedRecords) noexcept override;

            void ProcessedLogicalRecord(LogRecordLib::LogicalLogRecord & logicalRecord) noexcept override;

            void ProcessedPhysicalRecord(LogRecordLib::PhysicalLogRecord & physicalRecord) noexcept override;

            ktl::Awaitable<ktl::StatusCode> PerformUpdateEpochAsync(
                TxnReplicator::Epoch const & epoch,
                FABRIC_SEQUENCE_NUMBER previousEpochLastLsn) noexcept override;

            void PrepareToTransitionOutOfPrimary(bool isSwapping) noexcept;

            ktl::Awaitable<ktl::StatusCode> WaitForLogFlushUptoLsn(std::int64_t uptoLsn) noexcept;

            void WakeupWaitingStreams(
                LogRecordLib::LogRecord & mostRecentFlushedRecord,
                ktl::StatusCode flushError) noexcept;

            void CreateAllManagers();

            void CreateOperationProcessor();

            bool hasPersistedState_ = true;

            TxnReplicator::IRuntimeFolders::CSPtr runtimeFolders_;
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;
            TxnReplicator::SLInternalSettingsSPtr const ktlLoggerSharedLogConfig_;
            Data::Utilities::IStatefulPartition::SPtr const partition_;
            TxnReplicator::IStateProviderManager::SPtr const stateManager_;
            LogRecordLib::InvalidLogRecords::SPtr const invalidLogRecords_;
            KString::CSPtr const logDirectory_;
            LogManager::SPtr const logManager_;
            RoleContextDrainState::SPtr const roleContextDrainState_;
            RecoveredOrCopiedCheckpointState::SPtr const recoveredOrCopiedCheckpointState_;
            ReplicatedLogManager::SPtr const replicatedLogManager_;
            TxnReplicator::IInternalVersionManager::SPtr const versionManager_;
            LogRecordLib::CopyStageBuffers::SPtr const copyStageBuffers_;
            PhysicalLogWriterCallbackManager::SPtr const logFlushCallbackManager_;
            Data::LoggingReplicator::IStateReplicator::SPtr const iStateReplicator_;
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;

            LogTruncationManager::SPtr logTruncationManager_;
            CheckpointManager::SPtr checkpointManager_;
            LogRecordsDispatcher::SPtr logRecordsDispatcher_;
            BackupManager::SPtr backupManager_;
            OperationProcessor::SPtr operationProcessor_;
            TransactionManager::SPtr transactionManager_;
            RecoveryManager::SPtr recoveryManager_;
            SecondaryDrainManager::SPtr secondaryDrainManager_;
            IStateProvider::SPtr stateProvider_;
            TxnReplicator::IDataLossHandler::SPtr dataLossHandler_;
            TxnReplicator::ITransactionalReplicator & iTransactionalReplicator_;

            bool isDisposed_;
            
            // This is volatile even though it is protected by lock.
            // This is because we check its value outside the lock in the hot path and acquire the lock only if needed
            volatile PrimaryElectionStatus primaryStatus_; 

            std::mutex flushWaitLock_;
            std::mutex primaryStatusLock_;
            std::mutex changeHandlerLock_;

            Utilities::ThreadSafeSPtrCache<ktl::AwaitableCompletionSource<void>> primaryTransactionsAbortingTask_;
            Utilities::ThreadSafeSPtrCache<ktl::CancellationTokenSource> primaryTransactionsAbortingCts_;
            TxnReplicator::ITransactionChangeHandler::SPtr changeHandlerCache_;

            typedef struct WaitingFlushStreamsContext
            {
                ktl::AwaitableCompletionSource<ktl::StatusCode>::SPtr Tcs;
                std::int64_t Lsn;
            }WaitingFlushStreamsContext;

            KArray<WaitingFlushStreamsContext> waitingStreams_;

            // Performance counters
            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;

            // Performance counter related stopwatches
            Common::Stopwatch logRecoveryWatch_;
            Common::Stopwatch stateManagerRecoveryWatch_;
        };
    }
}
