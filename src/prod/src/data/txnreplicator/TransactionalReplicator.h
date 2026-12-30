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
            /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
            /* [in] */ IRuntimeFolders & runtimeFolders,
            /* [in] */ Data::Utilities::IStatefulPartition & partition,
            /* [in] */ Data::LoggingReplicator::IStateReplicator & stateReplicator,
            /* [in] */ Data::StateManager::IStateProvider2Factory & stateProviderFactory,
            /* [in] */ TRInternalSettingsSPtr && transactionalReplicatorConfig,
            /* [in] */ SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            /* [in] */ Data::Log::LogManager & logManager,
            /* [in] */ IDataLossHandler & dataLossHandler,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ bool hasPersistedState,
            /* [in] */ KAllocator& allocator);

        __declspec(property(get = get_Config)) TRInternalSettingsSPtr const & Config;
        TRInternalSettingsSPtr const & get_Config() const { return transactionalReplicatorConfig_; }

        __declspec(property(get = get_SharedLogConfig)) SLInternalSettingsSPtr const & SLConfig;
        SLInternalSettingsSPtr const & get_SharedLogConfig() const { return ktlLoggerSharedLogConfig_; }

        Data::LoggingReplicator::IStateProvider::SPtr GetStateProvider()
        {
            return stateProvider_;
        }

        ktl::StatusCode RegisterTransactionChangeHandler(
            /* [in] */ ITransactionChangeHandler & transactionChangeHandler) noexcept override;

        ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept override;

        ktl::StatusCode RegisterStateManagerChangeHandler(
            /* [in] */ IStateManagerChangeHandler & stateManagerChangeHandler) noexcept override;

        ktl::StatusCode UnRegisterStateManagerChangeHandler() noexcept override;

        ktl::Awaitable<ktl::StatusCode> BackupAsync(
            /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
            /* [out] */ TxnReplicator::BackupInfo & result) noexcept override;

        ktl::Awaitable<ktl::StatusCode> BackupAsync(
            /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
            /* [in] */ FABRIC_BACKUP_OPTION backupOption,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken,
            /* [out] */ TxnReplicator::BackupInfo & result) noexcept override;

        ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            /* [in] */ KString const & backupFolder) noexcept override;

        ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            /* [in] */ KString const & backupFolder,
            /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept override;

        void Test_SetTestHookContext(TestHooks::TestHookContext const &) override;
        TestHooks::TestHookContext const & Test_GetTestHookContext() override;

        ktl::Awaitable<ktl::StatusCode> OpenAsync();

        ktl::Awaitable<ktl::StatusCode> CloseAsync();

        ktl::Awaitable<ktl::StatusCode> ChangeRoleAsync(FABRIC_REPLICA_ROLE newRole);

        void Abort();

        bool get_IsReadable() const noexcept override;

        bool get_HasPersistedState() const noexcept override;

        Data::Utilities::IStatefulPartition::SPtr get_StatefulPartition() const override;

        ktl::StatusCode GetLastStableSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept override;

        ktl::StatusCode GetLastCommittedSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept override;

        ktl::StatusCode GetCurrentEpoch(/* [out] */ FABRIC_EPOCH & epoch) noexcept override;

        ktl::Awaitable<ktl::StatusCode> TryRemoveCheckpointAsync(
            std::int64_t checkpointLsnToBeRemoved,
            std::int64_t nextCheckpointLsn) noexcept override;

        ktl::StatusCode TryRemoveVersion(
            std::int64_t stateProviderId,
            std::int64_t commitLsn,
            std::int64_t nextCommitLsn,
            /* [out] */ TryRemoveVersionResult::SPtr & result) noexcept override;

        FABRIC_REPLICA_ROLE get_Role() const override;

        ktl::StatusCode CreateTransaction(/* [out] */ KSharedPtr<TxnReplicator::Transaction> & transaction) noexcept override;

        ktl::StatusCode CreateAtomicOperation(/* [out] */ KSharedPtr<TxnReplicator::AtomicOperation> & atomicOperation) noexcept override;

        ktl::StatusCode CreateAtomicRedoOperation(KSharedPtr<TxnReplicator::AtomicRedoOperation> & atomicRedoOperation) noexcept override;
        
        ktl::StatusCode SingleOperationTransactionAbortUnlock(
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ TxnReplicator::OperationContext const & operationContext) noexcept override;

        ktl::StatusCode ErrorIfStateProviderIsNotRegistered(
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ std::int64_t transactionId) noexcept override;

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

        ktl::StatusCode Get(
            /* [in] */ KUriView const & stateProviderName,
            /* [out] */ IStateProvider2::SPtr & stateProvider) noexcept override;

        ktl::Awaitable<ktl::StatusCode> AddAsync(
            /* [in] */ Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ KStringView const & stateProvider,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters = nullptr,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::Awaitable<ktl::StatusCode> RemoveAsync(
            /* [in] */ Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::StatusCode CreateEnumerator(
            /* [in] */ bool parentsOnly,
            /* [out] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept override;

        ktl::Awaitable<ktl::StatusCode> GetOrAddAsync(
            /* [in] */ Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ KStringView const & stateProviderTypeName,
            /* [out] */ IStateProvider2::SPtr & stateProvider,
            /* [out] */ bool & alreadyExist,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters = nullptr,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::StatusCode Test_GetPeriodicCheckpointAndTruncationTimestampTicks(
            /* [out] */ std::int64_t & lastPeriodicCheckpointTimeTicks,
            /* [out] */ std::int64_t & lastPeriodicTruncationTimeTicks) noexcept override;

        class AsyncOpenContext;
        class AsyncChangeRoleContext;
        class AsyncCloseContext;

        ktl::StatusCode CreateAsyncOpenContext(/* [out] */ KSharedPtr<AsyncOpenContext> & asyncContext);
        ktl::StatusCode CreateAsyncChangeRoleContext(/* [out] */ KSharedPtr<AsyncChangeRoleContext> & asyncContext);
        ktl::StatusCode CreateAsyncCloseContext(/* [out] */ KSharedPtr<AsyncCloseContext> & asyncContext);

    public: // Test Support
        ktl::StatusCode Test_RequestCheckpointAfterNextTransaction() noexcept override;

    protected:
        void OnServiceOpen() override;
        void OnServiceClose() override;

    private:

        TransactionalReplicator(
            /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
            /* [in] */ IRuntimeFolders & runtimeFolders,
            /* [in] */ Data::Utilities::IStatefulPartition & partition,
            /* [in] */ Data::LoggingReplicator::IStateReplicator & stateReplicator,
            /* [in] */ Data::StateManager::IStateProvider2Factory & stateProviderFactory,
            /* [in] */ TxnReplicator::TRInternalSettingsSPtr && transactionalReplicatorConfig,
            /* [in] */ TxnReplicator::SLInternalSettingsSPtr && ktlLoggerSharedLogConfig,
            /* [in] */ Data::Log::LogManager & logManager,
            /* [in] */ IDataLossHandler & dataLossHandler,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ bool hasPersistedState);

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
