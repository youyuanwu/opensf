// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    namespace TestCommon
    {
        class NoopStateProvider
            : public KObject<NoopStateProvider>
            , public KShared<NoopStateProvider>
            , public IStateProvider2
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::TestSession>
        {
            K_FORCE_SHARED(NoopStateProvider);
            K_SHARED_INTERFACE_IMP(IStateProvider2)

        public:
            static KStringView const TypeName;

        public:
            static SPtr Create(
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments,
                /* [in] */ KAllocator & allocator);

        public: // Test Properties
            __declspec(property(get = get_StateProviderId)) FABRIC_STATE_PROVIDER_ID StateProviderId;
            FABRIC_STATE_PROVIDER_ID get_StateProviderId() const { return stateProviderId_; }

            __declspec(property(get = get_PartitionId)) KGuid PartitionId;
            KGuid get_PartitionId() const { return PartitionedReplicaIdentifier->PartitionId; };

            __declspec(property(get = get_ReplicaId)) FABRIC_REPLICA_ID ReplicaId;
            FABRIC_REPLICA_ID get_ReplicaId() const { return PartitionedReplicaIdentifier->ReplicaId; };

        public: // Test APIs
            ktl::StatusCode AddOperation(
                /* [in] */ TxnReplicator::Transaction & transaction,
                /* [in] */ Data::Utilities::OperationData const * const metadata,
                /* [in] */ Data::Utilities::OperationData const * const undo,
                /* [in] */ Data::Utilities::OperationData const * const redo,
                /* [in] */ TxnReplicator::OperationContext const * const context);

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
                /* [in] */ FABRIC_SEQUENCE_NUMBER logicalSequenceNumber,
                /* [in] */ TransactionBase const & transactionBase,
                /* [in] */ ApplyContext::Enum applyContext,
                /* [in][optional] */ Data::Utilities::OperationData const * const metadataPtr,
                /* [in][optional] */ Data::Utilities::OperationData const * const dataPtr) override;

            void Unlock(/* [in] */ OperationContext const & operationContext) override;

        public:
            NoopStateProvider(
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments);

        private:
            void TraceAndThrowOnFailure(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ std::wstring const & traceInfo) const;

        private: // Constants   
            FABRIC_STATE_PROVIDER_ID const stateProviderId_;
            Data::Utilities::OperationData::CSPtr const initializationParameters_;

        private:
            KString::CSPtr workFolder_;
            KUri::SPtr name_;
            KWeakRef<ITransactionalReplicator>::SPtr replicatorWRef_;
        };
    }
}
