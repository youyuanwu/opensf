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
                Data::StateManager::FactoryArguments const & factoryArguments,
                KAllocator & allocator);

        public: // Test Properties
            __declspec(property(get = get_StateProviderId)) FABRIC_STATE_PROVIDER_ID StateProviderId;
            FABRIC_STATE_PROVIDER_ID get_StateProviderId() const { return stateProviderId_; }

            __declspec(property(get = get_PartitionId)) KGuid PartitionId;
            KGuid get_PartitionId() const { return PartitionedReplicaIdentifier->PartitionId; };

            __declspec(property(get = get_ReplicaId)) FABRIC_REPLICA_ID ReplicaId;
            FABRIC_REPLICA_ID get_ReplicaId() const { return PartitionedReplicaIdentifier->ReplicaId; };

        public: // Test APIs
            ktl::StatusCode AddOperation(
                TxnReplicator::Transaction & transaction,
                Data::Utilities::OperationData const * const metadata,
                Data::Utilities::OperationData const * const undo,
                Data::Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const context);

        public: // Test Verify initialization parameters
            Data::Utilities::OperationData::CSPtr GetInitializationParameters() const;

        public: // IStateProvider APIs.
            KUriView const GetName() const override;

            KArray<StateProviderInfo> GetChildren(KUriView const & rootName) override;

        public: // State Provider Life cycle operations
            void Initialize(
                KWeakRef<ITransactionalReplicator> & transactionalReplicatorWRef,
                KStringView const & workFolder,
                KSharedArray<IStateProvider2::SPtr> const * const children) override;

            ktl::Awaitable<void> OpenAsync(ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> ChangeRoleAsync(
                FABRIC_REPLICA_ROLE newRole,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> CloseAsync(ktl::CancellationToken const & cancellationToken) override;
            void Abort() noexcept override;

        public: // IStateProvide2 persisted state related APIs.
            void PrepareCheckpoint(FABRIC_SEQUENCE_NUMBER checkpointLSN) override;

            ktl::Awaitable<void> PerformCheckpointAsync(
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> CompleteCheckpointAsync(
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RecoverCheckpointAsync(
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> BackupCheckpointAsync(
                KString const & backupDirectory,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RestoreCheckpointAsync(
                KString const & backupDirectory,
                ktl::CancellationToken const & cancellationToken) override;

            ktl::Awaitable<void> RemoveStateAsync(
                ktl::CancellationToken const & cancellationToken) override;

            OperationDataStream::SPtr GetCurrentState() override;

            ktl::Awaitable<void> BeginSettingCurrentStateAsync() override;

            ktl::Awaitable<void> SetCurrentStateAsync(
                std::int64_t stateRecordNumber,
                Data::Utilities::OperationData const & operationData,
                ktl::CancellationToken const& cancellationToken) override;

            ktl::Awaitable<void> EndSettingCurrentStateAsync(
                ktl::CancellationToken const& cancellationToken) override;

        public: // Remove State Provider operations. Table lock.
            ktl::Awaitable<void> PrepareForRemoveAsync(
                TransactionBase const & transactionBase,
                ktl::CancellationToken const & cancellationToken) override;

        public: // State Provider Operations
            ktl::Awaitable<OperationContext::CSPtr> ApplyAsync(
                FABRIC_SEQUENCE_NUMBER logicalSequenceNumber,
                TransactionBase const & transactionBase,
                ApplyContext::Enum applyContext,
                Data::Utilities::OperationData const * const metadataPtr,
                Data::Utilities::OperationData const * const dataPtr) override;

            void Unlock(OperationContext const & operationContext) override;

        public:
            NoopStateProvider(
                Data::StateManager::FactoryArguments const & factoryArguments);

        private:
            void TraceAndThrowOnFailure(
                ktl::StatusCode status,
                std::wstring const & traceInfo) const;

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
