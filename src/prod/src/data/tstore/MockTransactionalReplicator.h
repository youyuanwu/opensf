// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define MOCKREPLICATOR_TAG 'prCM' 

namespace TStoreTests
{
    class MockTransactionalReplicator :
        public KAsyncServiceBase,
        public KWeakRefType<MockTransactionalReplicator>,
        public TxnReplicator::ITransactionalReplicator,
        public TxnReplicator::IVersionProvider
    {
        K_FORCE_SHARED(MockTransactionalReplicator)
            K_SHARED_INTERFACE_IMP(ITransactionalReplicator)
            K_SHARED_INTERFACE_IMP(IStateProviderMap)
            K_SHARED_INTERFACE_IMP(ITransactionManager)
            K_SHARED_INTERFACE_IMP(ITransactionVersionManager)
            K_SHARED_INTERFACE_IMP(IVersionManager)
            K_SHARED_INTERFACE_IMP(IVersionProvider)
            K_WEAKREF_INTERFACE_IMP(ITransactionManager, MockTransactionalReplicator)
            K_WEAKREF_INTERFACE_IMP(ITransactionalReplicator, MockTransactionalReplicator)
            K_WEAKREF_INTERFACE_IMP(IVersionProvider, MockTransactionalReplicator)

    public:

        static ktl::StatusCode Create(
            /* [in] */ KAllocator & allocator,
            /* [in] */ bool hasPersistedState,
            /* [out] */ MockTransactionalReplicator::SPtr& result);

        //ITransactionManager APIs
        bool IsReadable();

        __declspec(property(get = get_HasPersistedState)) bool HasPeristedState;
        bool get_HasPersistedState() const override
        {
            return hasPersistedState_;
        }

        std::int64_t IncrementAndGetCommitSequenceNumber();

        bool TryGetStateProvider(
            /* [in] */ std::int64_t stateProviderId,
            /* [out] */ TxnReplicator::IStateProvider2::SPtr& result);

        ktl::Awaitable<void> AddAsync(
            /* [in] */ TxnReplicator::Transaction& transaction,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ TxnReplicator::IStateProvider2& stateProvider,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters);

        void RegisterStateProvider(
            /* [in] */ KUriView const&  stateProviderName,
            /* [in] */ TxnReplicator::IStateProvider2& stateProvider);

        bool get_IsReadable() const override;

        void SetReadable(bool value);

        // TODO: Remove
        __declspec(property(get = get_Role, put = put_Role)) FABRIC_REPLICA_ROLE Role;
        FABRIC_REPLICA_ROLE get_Role() const
        {
            return role_;
        }

        void put_Role(FABRIC_REPLICA_ROLE newRole)
        {
            role_ = newRole;
        }

        __declspec(property(get = get_DelayAddOperationAndThrow, put = put_DelayAddOperationAndThrow)) bool DelayAddOperationAndThrow;
        bool get_DelayAddOperationAndThrow() const
        {
            return delayAddOperationAndThrow_;
        }

        void put_DelayAddOperationAndThrow(bool delay)
        {
            delayAddOperationAndThrow_ = delay;
        }

        __declspec(property(get = get_ShouldSynchPrepareAndApply, put = set_ShouldSynchPrepareAndApply)) bool ShouldSynchronizePrepareAndApply;
        bool get_ShouldSynchPrepareAndApply() const
        {
            return shouldSynchPrepareAndApply_;
        }

        void set_ShouldSynchPrepareAndApply(bool enable)
        {
            shouldSynchPrepareAndApply_ = enable;
        }

        __declspec(property(get = get_Timeout, put = put_Timeout)) std::uint32_t Timeout;
        std::uint32_t get_Timeout() const
        {
            return timeout_;
        }

        std::uint32_t put_Timeout(std::uint32_t timeout)
        {
            timeout_ = timeout;
        }

        __declspec(property(get = get_PrepareApplyLock)) Data::Utilities::ReaderWriterAsyncLock::SPtr PrepareApplyLockSPtr;
        Data::Utilities::ReaderWriterAsyncLock::SPtr get_PrepareApplyLock()
        {
            return prepareApplyLockSPtr_;
        }

        ktl::Awaitable<ktl::StatusCode> WaitForTimeoutAndThrowAsync();

        void ClearSecondary();

        ktl::Awaitable<void> OpenAsync();

        ktl::Awaitable<void> SimulateFalseProgressAsync(/* [in] */ TxnReplicator::TransactionBase& tx);

        ktl::Awaitable<void> SimulateSecondaryFalseProgressAsync(/* [in] */ TxnReplicator::TransactionBase& tx);

        ktl::Awaitable<void> RemoveStateAndCloseAsync(bool doNotRemoveState = false);

        ktl::StatusCode RegisterTransactionChangeHandler(
            /* [in] */ TxnReplicator::ITransactionChangeHandler & transactionChangeHandler) noexcept override;

        ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept override;

        ktl::StatusCode RegisterStateManagerChangeHandler(
            /* [in] */ TxnReplicator::IStateManagerChangeHandler & stateManagerChangeHandler) noexcept override;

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
            /* [out] */ TxnReplicator::IStateProvider2::SPtr & stateProvider) noexcept override;

        ktl::Awaitable<ktl::StatusCode> AddAsync(
            /* [in] */ TxnReplicator::Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ KStringView const & stateProvider,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters = nullptr,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::Awaitable<ktl::StatusCode> RemoveAsync(
            /* [in] */ TxnReplicator::Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

        ktl::StatusCode CreateEnumerator(
            /* [in] */ bool parentsOnly,
            /* [out] */ Data::IEnumerator<Data::KeyValuePair<KUri::CSPtr, TxnReplicator::IStateProvider2::SPtr>>::SPtr & outEnumerator) noexcept override;

        ktl::Awaitable<ktl::StatusCode> GetOrAddAsync(
            /* [in] */ TxnReplicator::Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ KStringView const & stateProviderTypeName,
            /* [out] */ TxnReplicator::IStateProvider2::SPtr & stateProvider,
            /* [out] */ bool & alreadyExist,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters = nullptr,
            /* [in][optional] */ Common::TimeSpan const & timeout = Common::TimeSpan::MaxValue,
            /* [in][optional] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) noexcept override;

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
            /* [out] */ TxnReplicator::TryRemoveVersionResult::SPtr & result) noexcept override;

        ktl::StatusCode GetVersion(/* [out] */ std::int64_t & version) const noexcept override;

        template<typename T>
        bool TryAddStateSerializer(Data::StateManager::IStateSerializer<T>& stateSerializer)
        {
            //todo: use a dictionary instead?

            //return this.serializationManager.TryAddStateSerializer<T>(stateSerializer);
            return true;
        }

        template<typename T>
        bool TryAddStateSerializer(KUriView const & name, Data::StateManager::IStateSerializer<T>& stateSerializer)
        {
            //return this.serializationManager.TryAddStateSerializer<T>(name, stateSerializer);
            return true;
        }

        template<typename T>
        Data::StateManager::IStateSerializer<T> GetStateSerializer(KUriView & name)
        {
            //return this.serializationManager.GetStateSerializer<T>(name);
            throw Exception(STATUS_NOT_IMPLEMENTED);
        }

        Data::Utilities::IStatefulPartition::SPtr get_StatefulPartition() const override;
        void SetWriteStatus(/* [in] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus);
        void SetReadStatus(/* [in] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus);

        __declspec(property(get = get_CommitSequenceNumber, put = set_CommitSequenceNumber)) std::int64_t CommitSequenceNumber;
        std::int64_t get_CommitSequenceNumber()
        {
            return lastLSN_;
        }

        void set_CommitSequenceNumber(std::int64_t commitSequenceNumber)
        {
            lastLSN_ = commitSequenceNumber;
        }

        void Initialize(/* [in] */ Data::Utilities::PartitionedReplicaId const & traceId);

        void RegisterSecondary(/* [in] */ MockTransactionalReplicator & replicator);

        void MockTransactionalReplicator::UpdateLSN(/* [in] */ std::int64_t lsn);
        void MockTransactionalReplicator::UpdateSecondaryLSN();

    private:
        MockTransactionalReplicator(/* [in] */ bool hasPersistedState);

        void AddTransaction(
            /* [in] */ TxnReplicator::Transaction & transaction,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ TestTransactionContext operation);

        ktl::Awaitable<void> CommitAsync(
            /* [in] */ TxnReplicator::Transaction & tx);

        void ReplicateTransaction(
            /* [in] */ TxnReplicator::Transaction & tx,
            /* [in] */ std::int64_t stateProviderId,
            /* [in] */ TestTransactionContext operation);

        ktl::Awaitable<void> ReplicateCommitAsync(
            /* [in] */ TxnReplicator::Transaction & tx);

        FABRIC_REPLICA_ROLE role_ = FABRIC_REPLICA_ROLE_UNKNOWN;
        std::atomic<std::int64_t> lastLSN_ = 0;
        bool isReadable_ = false;

        bool hasPersistedState_;

        Data::Utilities::ConcurrentDictionary<std::int64_t, KSharedArray<TestTransactionContext>::SPtr>::SPtr inflightTransactionMapSPtr_;
        Data::Utilities::ReaderWriterAsyncLock::SPtr readerWriterLockSPtr_;

        Data::Utilities::ConcurrentDictionary<std::int64_t, TxnReplicator::IStateProvider2::SPtr>::SPtr stateProvidersSPtr_;
        TxnReplicator::IStateProvider2::SPtr stateProvider_ = nullptr;

        KSharedArray<MockTransactionalReplicator::SPtr>::SPtr secondariesReplicatorSPtr_;

        Data::TestCommon::TestStatefulServicePartition::SPtr partition_ = nullptr;

        TxnReplicator::IVersionManager::SPtr versionManager_;

        bool delayAddOperationAndThrow_;

        std::uint32_t timeout_;

        Data::Utilities::ReaderWriterAsyncLock::SPtr prepareApplyLockSPtr_;
        bool shouldSynchPrepareAndApply_ = true;
    };
}
