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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders const & runtimeFolders,
                /* [in] */ Data::Utilities::IStatefulPartition & partition,
                /* [in] */ IStateReplicator & stateReplicator,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ KString const & logDirectory,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                /* [in] */ Data::Log::LogManager & dataLogManager,
                /* [in] */ TxnReplicator::IDataLossHandler & dataLossHandler,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                /* [in] */ bool hasPersistedState,
                /* [in] */ KAllocator& allocator,
                /* [out] */ IStateProvider::SPtr & stateProvider);

            bool get_HasPersistedState() const override;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [out] */ TxnReplicator::RecoveryInformation & recoveryInformation) noexcept override;

            ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [in][optional] */ TxnReplicator::IBackupFolderInfo const * const backupFolderInfo,
                /* [out] */ TxnReplicator::RecoveryInformation & recoveryInformation) noexcept override;

            ktl::Awaitable<ktl::StatusCode> PerformRecoveryAsync(/* [in] */ TxnReplicator::RecoveryInformation const & recoveryInfo) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomeActiveSecondaryAsync(/* [in] */ StateManagerBecomeSecondaryDelegate stateManagerBecomeSecondaryDelegate) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomeIdleSecondaryAsync() noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomeNoneAsync() noexcept override;

            ktl::Awaitable<ktl::StatusCode> BecomePrimaryAsync(bool isForRestore) noexcept override;

            ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() noexcept override;

            ktl::StatusCode GetSafeLsnToRemoveStateProvider(/* [out] */ std::int64_t & lsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync() noexcept override;

            ktl::Awaitable<ktl::StatusCode> PrepareForRestoreAsync() noexcept override;

            void Dispose() override;
             
            bool IsReadable() noexcept override;

            ktl::StatusCode GetLastStableSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept override;

            ktl::StatusCode GetLastCommittedSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept override;

            ktl::StatusCode GetCurrentEpoch(/* [out] */ FABRIC_EPOCH & epoch) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BackupAsync(
                /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                /* [out] */ TxnReplicator::BackupInfo & backupInfo) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BackupAsync(
                /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [out] */ TxnReplicator::BackupInfo & backupInfo) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RestoreAsync(
                /* [in] */ KString const & backupFolder) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RestoreAsync(
                /* [in] */ KString const & backupFolder,
                /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

            ktl::StatusCode GetVersion(/* [out] */ std::int64_t & version) const noexcept override;
            
#pragma region IVersionManager: used to forward calls in to Version Manager from TransactionalReplicator
            ktl::Awaitable<ktl::StatusCode> TryRemoveCheckpointAsync(
                /* [in] */ std::int64_t checkpointLsnToBeRemoved,
                /* [in] */ std::int64_t nextCheckpointLsn) noexcept override;

            ktl::StatusCode TryRemoveVersion(
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t commitLsn,
                /* [in] */ std::int64_t nextCommitLsn,
                /* [out] */ TxnReplicator::TryRemoveVersionResult::SPtr & result) noexcept override;
#pragma endregion 

            __declspec(property(get = get_Role)) FABRIC_REPLICA_ROLE Role;
            FABRIC_REPLICA_ROLE get_Role() const override
            {
                return roleContextDrainState_->ReplicaRole;
            }

            ktl::StatusCode CreateTransaction(/* [out] */ KSharedPtr<TxnReplicator::Transaction> & transaction) noexcept override
            {
                transaction = nullptr;

                ASSERT_IFNOT(
                    false,
                    "{0}: LoggingReplicatorImpl::CreateTransaction() should never be called",
                    TraceId);

                return STATUS_NOT_IMPLEMENTED;
            }

            ktl::StatusCode CreateAtomicOperation(/* [out] */ KSharedPtr<TxnReplicator::AtomicOperation> & atomicOperation) noexcept override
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
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ TxnReplicator::OperationContext const & operationContext) noexcept override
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
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ std::int64_t transactionId) noexcept override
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
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
                /* [in][optional] */ Data::Utilities::OperationData const * const undo,
                /* [in][optional] */ Data::Utilities::OperationData const * const redo,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::Awaitable<ktl::StatusCode> BeginTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
                /* [in][optional] */ Data::Utilities::OperationData const * const undo,
                /* [in][optional] */ Data::Utilities::OperationData const * const redo,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & lsn) noexcept override;

            ktl::StatusCode AddOperation(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
                /* [in][optional] */ Data::Utilities::OperationData const * const undo,
                /* [in][optional] */ Data::Utilities::OperationData const * const redo,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicOperation & atomicOperation,
                /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
                /* [in][optional] */ Data::Utilities::OperationData const * const undo,
                /* [in][optional] */ Data::Utilities::OperationData const * const redo,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & lsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AddOperationAsync(
                /* [in] */ TxnReplicator::AtomicRedoOperation & atomicRedoOperation,
                /* [in][optional] */ Data::Utilities::OperationData const * const metaData,
                /* [in][optional] */ Data::Utilities::OperationData const * const redo,
                /* [in] */ std::int64_t stateProviderId,
                /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
                /* [out] */ std::int64_t & lsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> CommitTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [out] */ std::int64_t & commitLsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> AbortTransactionAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [out] */ std::int64_t & abortLsn) noexcept override;

            ktl::Awaitable<ktl::StatusCode> RegisterAsync(/* [out] */ std::int64_t & lsn) noexcept override;

            ktl::StatusCode UnRegister(std::int64_t visibilityVersionNumber) noexcept override;

            void Reuse();

            ktl::Awaitable<ktl::StatusCode> OnDataLossAsync(/* [out] */ bool & wasDataLost) noexcept;

            ktl::Awaitable<ktl::StatusCode> UpdateEpochAsync(
                /* [in] */ TxnReplicator::Epoch const & epoch,
                /* [in] */ std::int64_t lastLsnInPreviousEpoch) noexcept;

            ktl::StatusCode GetCopyContext(/* [out] */ TxnReplicator::IOperationDataStream::SPtr & result) noexcept;

            ktl::StatusCode GetCopyState(
                /* [in] */ std::int64_t uptoLsn,
                /* [in] */ TxnReplicator::OperationDataStream & copyContext,
                /* [out] */ TxnReplicator::IOperationDataStream::SPtr & result) noexcept;

            void Test_SetTestHookContext(TestHooks::TestHookContext const &);

            ktl::StatusCode Test_GetPeriodicCheckpointAndTruncationTimestampTicks(
                /* [out] */ std::int64_t & lastPeriodicCheckpointTimeTicks,
                /* [out] */ std::int64_t & lastPeriodicTruncationTimeTicks) noexcept override;

        public: // Notification APIs
            ktl::StatusCode RegisterTransactionChangeHandler(
                /* [in] */ TxnReplicator::ITransactionChangeHandler & transactionChangeHandler) noexcept override;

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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders const & runtimeFolders,
                /* [in] */ Data::Utilities::IStatefulPartition & partition,
                /* [in] */ IStateReplicator & stateReplicator,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords_,
                /* [in] */ TxnReplicator::IStateProviderManager & stateManager,
                /* [in] */ KString const & logDirectory,
                /* [in] */ LogManager & logManager,
                /* [in] */ RoleContextDrainState & roleContextDrainState,
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ TxnReplicator::IInternalVersionManager & versionManager,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ TxnReplicator::SLInternalSettingsSPtr const & ktlLoggerSharedLogConfig,
                /* [in] */ TxnReplicator::IDataLossHandler & dataLossHandler,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                /* [in] */ bool hasPersistedState,
                /* [out] */ IStateProvider::SPtr & stateProvider);
            
            ktl::StatusCode ErrorIfNoWriteStatus() const noexcept;

            //
            // This method ensures that the first ever replicated record on a new primary is a barrier
            //
            ktl::Awaitable<ktl::StatusCode> ReplicateBarrierIfPrimaryStatusIsBelowEstablishedAsync() noexcept;

            ktl::StatusCode ReplicateBarrierIfPrimaryStatusIsBelowEstablished() noexcept;

            ktl::Awaitable<void> AwaitProcessingBarrierRecord(LogRecordLib::BarrierLogRecord & barrierLogRecord) noexcept;

            ktl::Awaitable<FABRIC_REPLICA_ROLE> PrepareForReplicaRoleTransitionAsync(/* [in] */ FABRIC_REPLICA_ROLE newRole) noexcept;

            ktl::Awaitable<void> QuiesceReplicaActivityAsync() noexcept;

            ktl::Task AbortPendingTransactionsOrAddBarrierOnBecomingPrimary(
                /* [in] */ KSharedArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr>::SPtr abortingTransactions,
                /* [in] */ Utilities::ThreadSafeSPtrCache<ktl::AwaitableCompletionSource<void>> & completingSource,
                /* [in] */ Utilities::ThreadSafeSPtrCache<ktl::CancellationTokenSource> & cts) noexcept;

            ktl::Awaitable<ktl::StatusCode> CancelTheAbortingOfTransactionsIfNecessaryAsync() noexcept override;

            void ProcessFlushedRecordsCallback(/* [in] */ LoggedRecords const & loggedRecords) noexcept override;

            void ProcessedLogicalRecord(/* [in] */ LogRecordLib::LogicalLogRecord & logicalRecord) noexcept override;

            void ProcessedPhysicalRecord(/* [in] */ LogRecordLib::PhysicalLogRecord & physicalRecord) noexcept override;

            ktl::Awaitable<ktl::StatusCode> PerformUpdateEpochAsync(
                /* [in] */ TxnReplicator::Epoch const & epoch,
                /* [in] */ FABRIC_SEQUENCE_NUMBER previousEpochLastLsn) noexcept override;

            void PrepareToTransitionOutOfPrimary(/* [in] */ bool isSwapping) noexcept;

            ktl::Awaitable<ktl::StatusCode> WaitForLogFlushUptoLsn(/* [in] */ std::int64_t uptoLsn) noexcept;

            void WakeupWaitingStreams(
                /* [in] */ LogRecordLib::LogRecord & mostRecentFlushedRecord,
                /* [in] */ ktl::StatusCode flushError) noexcept;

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
