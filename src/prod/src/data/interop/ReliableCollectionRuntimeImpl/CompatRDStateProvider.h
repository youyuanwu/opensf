// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Interop
    {
        // In current managed data stack DistributedDictionary StateProvider is just a wrapper state provider.
        // It has TStore as child state provider which state manager is aware of. This class is used to mimic 
        // the same behavior for data upgrade and rolling update scenarios. Instance of this class is 
        // created corresponding to DistributedDictionary state provider. This class has TStore as a child 
        // state provider. C# layer only interacts with TStore SP and not with instance of this class.
        class CompatRDStateProvider
            : public KObject<CompatRDStateProvider>
            , public KShared<CompatRDStateProvider>
            , public TxnReplicator::IStateProvider2
            , public IStateProviderInfo
            , public Data::Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::RCR>
        {
            K_FORCE_SHARED(CompatRDStateProvider)
            K_SHARED_INTERFACE_IMP(IStateProvider2)
            K_SHARED_INTERFACE_IMP(IStateProviderInfo)

        public:
            class UndoOperationData;

        private:
            static const std::wstring RelativePathForDataStore;

        public:
            static ktl::StatusCode Create(
                Data::StateManager::FactoryArguments const & factoryArguments,
                KAllocator & allocator,
                CompatRDStateProvider::SPtr& dummyStateProvider);


        public: 
            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t get_StateProviderId() const { return stateProviderId_; }

            __declspec(property(get = get_PartitionId)) KGuid PartitionId;
            KGuid get_PartitionId() const { return partitionId_; };
            
            __declspec(property(get = get_ReplicaId)) FABRIC_REPLICA_ID ReplicaId;
            FABRIC_REPLICA_ID get_ReplicaId() const { return replicaId_; };

            __declspec(property(get = get_DataStore)) Data::TStore::IStore<KString::SPtr, KBuffer::SPtr>::SPtr DataStore;
            Data::TStore::IStore<KString::SPtr, KBuffer::SPtr>::SPtr get_DataStore() const {
                Data::TStore::IStore<KString::SPtr, KBuffer::SPtr>::SPtr dataStore(dataStore_);
                return dataStore;
            };

        public: // IStateProvider APIs.
            KUriView const GetName() const override;

            KArray<TxnReplicator::StateProviderInfo> GetChildren(KUriView const & rootName) override;

        public:
            KString* GetLangTypeInfo(KStringView const & lang) const override;

            ktl::StatusCode SetLangTypeInfo(KStringView const & lang, KStringView const & typeInfo) override;

            StateProviderKind GetKind() const override;

        public: // State Provider Life cycle operations
            void Initialize(
                KWeakRef<TxnReplicator::ITransactionalReplicator> & transactionalReplicatorWRef,
                KStringView const & workFolder,
                KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children) override;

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

            TxnReplicator::OperationDataStream::SPtr GetCurrentState() override;

            ktl::Awaitable<void> BeginSettingCurrentStateAsync() override;

            ktl::Awaitable<void> SetCurrentStateAsync(
                std::int64_t stateRecordNumber,
                Data::Utilities::OperationData const & operationData,
                ktl::CancellationToken const& cancellationToken) override;

            ktl::Awaitable<void> EndSettingCurrentStateAsync(
                ktl::CancellationToken const& cancellationToken) override;

        public: // Remove State Provider operations. Table lock.
            ktl::Awaitable<void> PrepareForRemoveAsync(
                TxnReplicator::TransactionBase const & transactionBase,
                ktl::CancellationToken const & cancellationToken) override;

        public: // State Provider Operations
            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyAsync(
                std::int64_t logicalSequenceNumber,
                TxnReplicator::TransactionBase const & transactionBase,
                TxnReplicator::ApplyContext::Enum applyContext,
                Data::Utilities::OperationData const * const metadataPtr,
                Data::Utilities::OperationData const * const dataPtr) override;

            void Unlock(TxnReplicator::OperationContext const & operationContext) override;

        private:
            void TraceAndThrowOnFailure(
                ktl::StatusCode status,
                std::wstring const & traceInfo) const;

            CompatRDStateProvider(
                Data::StateManager::FactoryArguments const & factoryArguments);
            
            KUri::CSPtr name_;
            std::int64_t stateProviderId_;
            KGuid partitionId_;
            FABRIC_REPLICA_ID replicaId_;
            Data::TStore::IStore<KString::SPtr, KBuffer::SPtr>* dataStore_;
            KString::CSPtr typename_;

            Data::Utilities::OperationData::CSPtr initializationParameters_;
        };
    }
}
