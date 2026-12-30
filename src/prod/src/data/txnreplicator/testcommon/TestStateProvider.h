// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    namespace TestCommon
    {
        class TestStateProvider
            : public KObject<TestStateProvider>
            , public KShared<TestStateProvider>
            , public IStateProvider2
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::TestSession>
        {
            K_FORCE_SHARED(TestStateProvider)
            K_SHARED_INTERFACE_IMP(IStateProvider2)

        public:
            class UndoOperationData;

        public:
            static Common::WStringLiteral const TypeName;
            static std::wstring const FabricTestStateProviderNamePrefix;

            // The starting version number is 1 (Instead of 0) because in fabric test, when there is a race to insert a new key (new SP),
            // the thread which loses the race must return version_mismatch error code with the newer version
            //
            // Since the absence of a key is represented by 0, creating a key(SP) must be different from 0 and is hence 1.
            // We can be guaranteed that no tx starts at 1 as the replicator's starting lsn is 2
            static const FABRIC_SEQUENCE_NUMBER StartingVersionNumber = 1;

        public:
            static SPtr Create(
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments,
                /* [in] */ KAllocator & allocator);

            // Note: Add this ctor for Backup and Restore back compatible test to avoid throwing file not exist exception of the wrapper.
            // In the managed code, reliable dictionary is a wrapper of tsore, so when we do the back compatible test, dataStore is one 
            // actually restored from the file and we should ignore the wrapper.
            static SPtr Create(
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments,
                /* [in] */ bool backCompatibleTest,
                /* [in] */ KAllocator & allocator);

        public: // Test Properties
            __declspec(property(get = get_StateProviderId)) FABRIC_STATE_PROVIDER_ID StateProviderId;
            FABRIC_STATE_PROVIDER_ID get_StateProviderId() const { return stateProviderId_; }

            __declspec(property(get = get_PartitionId)) KGuid PartitionId;
            KGuid get_PartitionId() const { return partitionId_; };
            
            __declspec(property(get = get_ReplicaId)) FABRIC_REPLICA_ID ReplicaId;
            FABRIC_REPLICA_ID get_ReplicaId() const { return replicaId_; };
            
        public: // Test APIs
            ktl::Awaitable<void> GetAsync(
                /* [out] */ FABRIC_SEQUENCE_NUMBER & version,
                /* [out] */ KString::SPtr & value);

            ktl::Awaitable<void> GetAsync(
                /* [in] */ Common::TimeSpan const & timeout,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & version,
                /* [out] */ KString::SPtr & value);

            ktl::Awaitable<bool> TryUpdateAsync(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ KStringView const & newValue,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & currentVersionIfFailed,
                /* [in][optional] */ FABRIC_SEQUENCE_NUMBER oldVersion);

            ktl::Awaitable<bool> TryUpdateAsync(
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ KStringView const & newValue,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & currentVersionIfFailed,
                /* [in][optional] */ FABRIC_SEQUENCE_NUMBER oldVersion);

            ktl::Awaitable<bool> TryRemoveMyself(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ TxnReplicator::ITransactionalReplicator & replicator,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & currentVersionIfFailed,
                /* [in][optional] */ FABRIC_SEQUENCE_NUMBER oldVersion);

            ktl::Awaitable<bool> TryRemoveMyself(
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ TxnReplicator::ITransactionalReplicator & replicator,
                /* [out] */ FABRIC_SEQUENCE_NUMBER & currentVersionIfFailed,
                /* [in][optional] */ FABRIC_SEQUENCE_NUMBER oldVersion);

        public: // Test Verify initialization parameters
            Data::Utilities::OperationData::CSPtr GetInitializationParameters() const;

        public: // IStateProvider APIs.
            KUriView const GetName() const override;

            KArray<StateProviderInfo> GetChildren(/* [in] */ KUriView const & rootName) override;

        public: // State Provider Life cycle operations
            void Initialize(
                /* [in] */ KWeakRef<ITransactionalReplicator> & transactionalReplicatorWRef,
                /* [in] */ KStringView const & workFolder,
                /* [in][optional] */ KSharedArray<IStateProvider2::SPtr> const * const children) override;

            ktl::Awaitable<void> OpenAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> ChangeRoleAsync(
                /* [in] */ FABRIC_REPLICA_ROLE newRole,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken) override;
            void Abort() noexcept override;

        public: // IStateProvide2 persisted state related APIs.
            void PrepareCheckpoint(/* [in] */ FABRIC_SEQUENCE_NUMBER checkpointLSN) override;

            ktl::Awaitable<void> PerformCheckpointAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> CompleteCheckpointAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RecoverCheckpointAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> BackupCheckpointAsync(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RestoreCheckpointAsync(
                /* [in] */ KString const & backupDirectory,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RemoveStateAsync(
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

            OperationDataStream::SPtr GetCurrentState() override;

            ktl::Awaitable<void> BeginSettingCurrentStateAsync() override;

            ktl::Awaitable<void> SetCurrentStateAsync(
                /* [in] */ std::int64_t stateRecordNumber,
                /* [in] */ Data::Utilities::OperationData const & operationData,
                /* [in] */ ktl::CancellationToken const& cancellationToken) override;

            ktl::Awaitable<void> EndSettingCurrentStateAsync(
                /* [in] */ ktl::CancellationToken const& cancellationToken) override;

        public: // Remove State Provider operations. Table lock.
            ktl::Awaitable<void> PrepareForRemoveAsync(
                /* [in] */ TransactionBase const & transactionBase,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

        public: // State Provider Operations
            ktl::Awaitable<OperationContext::CSPtr> ApplyAsync(
                /* [in] */ std::int64_t logicalSequenceNumber,
                /* [in] */ TransactionBase const & transactionBase,
                /* [in] */ ApplyContext::Enum applyContext,
                /* [in][optional] */ Data::Utilities::OperationData const * const metadataPtr,
                /* [in][optional] */ Data::Utilities::OperationData const * const dataPtr) override;

            void Unlock(/* [in] */ OperationContext const & operationContext) override;

        public:
            TestStateProvider(
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments,
                /* [in] */ bool isBackCompatibleTest);
            
        private:
            ktl::Awaitable<void> AcquireLock(
                /* [in] */ Common::TimeSpan const & timeout,
                std::wstring const & caller);

            // CheckpointFile will save the CurrentVersion and CurrentValue
            ktl::Awaitable<void> CreateCheckpointFileAsync(
                /* [in] */ KString const & value,
                /* [in] */ FABRIC_SEQUENCE_NUMBER version,
                /* [in] */ bool writeCurrentFile);

            ktl::Awaitable<bool> OpenCheckpointFileAsync(/* [in] */ KWString & filePath);

            ktl::Awaitable<void> SafeFileReplaceAsync(
                /* [in] */ KString const & checkpointFileName,
                /* [in] */ KString const & temporaryCheckpointFileName,
                /* [in] */ KString const & backupCheckpointFileName,
                /* [in] */ ktl::CancellationToken const & cancellationToken,
                /* [in] */ KAllocator & allocator);

            // Helper function to concat fileName to the workDirectory 
            KString::CSPtr GetCheckpointFilePath(/* [in] */ KStringView const & fileName);

            void ThrowIfNotReadable() const;

            void TraceAndThrowOnFailure(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ std::wstring const & traceInfo) const;

            KString::SPtr ReadInitializationParamaters();

        private:
            enum LifeState
            {
                Created = 0,
                Initialized = 1,
                Open = 2,
                Primary = 3,
                Idle = 4,
                Secondary = 5,
                None = 6,
                Closed = 7,
            };

            enum CheckpointState
            {
                Invalid = 0,
                Restored = 1,
                Recovered = 2,
                Prepared = 3,
                Performed = 4,
                Completed = 5,
                Removed = 6,
            };

        private: // Constants   
            KStringView const CurrentCheckpointPrefix = L"TestStateProvider.cpt";
            KStringView const TempCheckpointPrefix = L"TestStateProvider.tmp";
            KStringView const BackupCheckpointPrefix = L"TestStateProvider.bkp";

        private:
            bool const isBackCompatibleTest_;

        private: 
            KString::CSPtr workFolder_;
            KString::CSPtr tempCheckpointFilePath_;
            KString::CSPtr currentCheckpointFilePath_;
            KString::CSPtr backupCheckpointFilePath_;

        private:
            LifeState lifeState_ = Created;
            CheckpointState checkpointState_ = Invalid;

            bool isBeginSettingCurrentStateCalled_ = false;
            bool isEndSettingCurrentStateCalled = false;

            Data::Utilities::AsyncLock::SPtr lock_;

            // State
            FABRIC_SEQUENCE_NUMBER currentVersion_ = StartingVersionNumber;
            KString::SPtr currentValue_;
            Data::Utilities::BinaryWriter serializer_;

            Data::Utilities::ThreadSafeCSPtrCache<VersionedState> lastPrepareCheckpointData_;
            Data::Utilities::ThreadSafeCSPtrCache<VersionedState> lastCheckpointedData_;

            // Checkpoint LSNs.
            FABRIC_SEQUENCE_NUMBER consumedCopyCheckpointLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;
            FABRIC_SEQUENCE_NUMBER prepareCheckpointLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;
            FABRIC_SEQUENCE_NUMBER performCheckpointLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;
            FABRIC_SEQUENCE_NUMBER completeCheckpointLSN_ = FABRIC_INVALID_SEQUENCE_NUMBER;

        private:
            KUri::SPtr name_;
            FABRIC_STATE_PROVIDER_ID stateProviderId_;
            KGuid partitionId_;
            FABRIC_REPLICA_ID replicaId_;

            bool hasPersistedState_ = true;

            Data::Utilities::OperationData::CSPtr initializationParameters_;
            KWeakRef<ITransactionalReplicator>::SPtr replicatorWRef_;
        };
    }
}
