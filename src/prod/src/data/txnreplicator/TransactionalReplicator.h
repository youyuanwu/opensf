// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    class TransactionalReplicator final
        : public KAsyncServiceBase
        , public KWeakRefType<TransactionalReplicator>
        , public ITransactionalReplicator
        , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::TR>
    {
        K_FORCE_SHARED(TransactionalReplicator)

        K_SHARED_INTERFACE_IMP(IStateProviderMap)
        K_SHARED_INTERFACE_IMP(ITransactionManager)
        K_SHARED_INTERFACE_IMP(ITransactionVersionManager)
        K_SHARED_INTERFACE_IMP(IVersionManager)
        K_SHARED_INTERFACE_IMP(ITransactionalReplicator)
        K_WEAKREF_INTERFACE_IMP(ITransactionManager, TransactionalReplicator)
        K_WEAKREF_INTERFACE_IMP(ITransactionalReplicator, TransactionalReplicator)

    public:

        static TransactionalReplicator::SPtr Create(
            Data::Utilities::PartitionedReplicaId const & traceId,
            IRuntimeFolders & runtimeFolders,
            Data::Utilities::IStatefulPartition & partition,
            Data::LoggingReplicator::IStateReplicator & stateReplicator,
            Data::StateManager::IStateProvider2Factory & stateProviderFactory,
            TRInternalSettingsSPtr && transactionalReplicatorConfig,
            SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            Data::Log::LogManager & logManager,
            IDataLossHandler & dataLossHandler,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            bool hasPersistedState,
            KAllocator& allocator);

        __declspec(property(get = get_Config)) TRInternalSettingsSPtr const & Config;
        TRInternalSettingsSPtr const & get_Config() const { return transactionalReplicatorConfig_; }

        __declspec(property(get = get_SharedLogConfig)) SLInternalSettingsSPtr const & SLConfig;
        SLInternalSettingsSPtr const & get_SharedLogConfig() const { return ktlLoggerSharedLogConfig_; }

        Data::LoggingReplicator::IStateProvider::SPtr GetStateProvider()
        {
            return stateProvider_;
        }

        ktl::StatusCode RegisterTransactionChangeHandler(
            ITransactionChangeHandler & transactionChangeHandler) noexcept override;

        ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept override;

        ktl::StatusCode RegisterStateManagerChangeHandler(
            IStateManagerChangeHandler & stateManagerChangeHandler) noexcept override;

        ktl::StatusCode UnRegisterStateManagerChangeHandler() noexcept override;

        ktl::Awaitable<ktl::StatusCode> BackupAsync(
            TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
            TxnReplicator::BackupInfo & result) noexcept override;

        ktl::Awaitable<ktl::StatusCode> BackupAsync(
            TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
            FABRIC_BACKUP_OPTION backupOption,
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken,
            TxnReplicator::BackupInfo & result) noexcept override;

        ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            KString const & backupFolder) noexcept override;

        ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            KString const & backupFolder,
            FABRIC_RESTORE_POLICY restorePolicy,
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken) noexcept override;

        void Test_SetTestHookContext(TestHooks::TestHookContext const &) override;
        TestHooks::TestHookContext const & Test_GetTestHookContext() override;

        ktl::Awaitable<ktl::StatusCode> OpenAsync();

        ktl::Awaitable<ktl::StatusCode> CloseAsync();

        ktl::Awaitable<ktl::StatusCode> ChangeRoleAsync(FABRIC_REPLICA_ROLE newRole);

        void Abort();

        bool get_IsReadable() const noexcept override;

        bool get_HasPersistedState() const noexcept override;

        Data::Utilities::IStatefulPartition::SPtr get_StatefulPartition() const override;

        ktl::StatusCode GetLastStableSequenceNumber(std::int64_t & lsn) noexcept override;

        ktl::StatusCode GetLastCommittedSequenceNumber(std::int64_t & lsn) noexcept override;

        ktl::StatusCode GetCurrentEpoch(FABRIC_EPOCH & epoch) noexcept override;

        ktl::Awaitable<ktl::StatusCode> TryRemoveCheckpointAsync(
            std::int64_t checkpointLsnToBeRemoved,
            std::int64_t nextCheckpointLsn) noexcept override;

        ktl::StatusCode TryRemoveVersion(
            std::int64_t stateProviderId,
            std::int64_t commitLsn,
            std::int64_t nextCommitLsn,
            TryRemoveVersionResult::SPtr & result) noexcept override;

        FABRIC_REPLICA_ROLE get_Role() const override;

        ktl::StatusCode CreateTransaction(KSharedPtr<TxnReplicator::Transaction> & transaction) noexcept override;

        ktl::StatusCode CreateAtomicOperation(KSharedPtr<TxnReplicator::AtomicOperation> & atomicOperation) noexcept override;

        ktl::StatusCode CreateAtomicRedoOperation(KSharedPtr<TxnReplicator::AtomicRedoOperation> & atomicRedoOperation) noexcept override;
        
        ktl::StatusCode SingleOperationTransactionAbortUnlock(
            std::int64_t stateProviderId,
            TxnReplicator::OperationContext const & operationContext) noexcept override;

        ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
            std::int64_t stateProviderId,
            std::int64_t transactionId) noexcept override;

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

        ktl::StatusCode Get(
            KUriView const & stateProviderName,
            IStateProvider2::SPtr & stateProvider) noexcept override;

        ktl::Awaitable<ktl::StatusCode> AddAsync(
            Transaction & transaction,
            KUriView const & stateProviderName,
            KStringView const & stateProvider,
            Data::Utilities::OperationData const * const initializationParameters = nullptr,
            Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::Awaitable<ktl::StatusCode> RemoveAsync(
            Transaction & transaction,
            KUriView const & stateProviderName,
            Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::StatusCode CreateEnumerator(
            bool parentsOnly,
            Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept override;

        ktl::Awaitable<ktl::StatusCode> GetOrAddAsync(
            Transaction & transaction,
            KUriView const & stateProviderName,
            KStringView const & stateProviderTypeName,
            IStateProvider2::SPtr & stateProvider,
            bool & alreadyExist,
            Data::Utilities::OperationData const * const initializationParameters = nullptr,
            Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::StatusCode Test_GetPeriodicCheckpointAndTruncationTimestampTicks(
            std::int64_t & lastPeriodicCheckpointTimeTicks,
            std::int64_t & lastPeriodicTruncationTimeTicks) noexcept override;

        class AsyncOpenContext;
        class AsyncChangeRoleContext;
        class AsyncCloseContext;

        ktl::StatusCode CreateAsyncOpenContext(KSharedPtr<AsyncOpenContext> & asyncContext);
        ktl::StatusCode CreateAsyncChangeRoleContext(KSharedPtr<AsyncChangeRoleContext> & asyncContext);
        ktl::StatusCode CreateAsyncCloseContext(KSharedPtr<AsyncCloseContext> & asyncContext);

    public: // Test Support
        ktl::StatusCode Test_RequestCheckpointAfterNextTransaction() noexcept override;

    protected:
        void OnServiceOpen() override;
        void OnServiceClose() override;

    private:

        TransactionalReplicator(
            Data::Utilities::PartitionedReplicaId const & traceId,
            IRuntimeFolders & runtimeFolders,
            Data::Utilities::IStatefulPartition & partition,
            Data::LoggingReplicator::IStateReplicator & stateReplicator,
            Data::StateManager::IStateProvider2Factory & stateProviderFactory,
            TxnReplicator::TRInternalSettingsSPtr && transactionalReplicatorConfig,
            TxnReplicator::SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            Data::Log::LogManager & logManager,
            IDataLossHandler & dataLossHandler,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            bool hasPersistedState);

        ktl::Task OnServiceOpenAsync() noexcept;
        ktl::Task OnServiceCloseAsync() noexcept;

        ktl::Awaitable<ktl::StatusCode> InvokeStateManagerChangeRoleDelegate(FABRIC_REPLICA_ROLE newRole, ktl::CancellationToken cancellationToken) noexcept;

        TRInternalSettingsSPtr const transactionalReplicatorConfig_;
        SLInternalSettingsSPtr const ktlLoggerSharedLogConfig_;
        IRuntimeFolders::SPtr const runtimeFolders_;
        Data::Utilities::IStatefulPartition::SPtr const partition_;
        Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const healthClient_;

        ILoggingReplicator::SPtr loggingReplicator_;
        bool loggingReplicatorRecovered_;

        Data::LoggingReplicator::IStateProvider::SPtr stateProvider_;

        Data::StateManager::IStateManager::SPtr stateManager_;
        bool stateManagerOpened_;

        TRPerformanceCountersSPtr perfCounters_;

        // Used for fault injection from FabricTest
        //
        TestHooks::TestHookContext testHookContext_;
    };
}
