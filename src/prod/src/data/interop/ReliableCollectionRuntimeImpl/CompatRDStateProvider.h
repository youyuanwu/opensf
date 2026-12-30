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
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments,
                /* [in] */ KAllocator & allocator,
                /* [out] */ CompatRDStateProvider::SPtr& dummyStateProvider);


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

            KArray<TxnReplicator::StateProviderInfo> GetChildren(/* [in] */ KUriView const & rootName) override;

        public:
            KString* GetLangTypeInfo(KStringView const & lang) const override;

            ktl::StatusCode SetLangTypeInfo(KStringView const & lang, KStringView const & typeInfo) override;

            StateProviderKind GetKind() const override;

        public: // State Provider Life cycle operations
            void Initialize(
                /* [in] */ KWeakRef<TxnReplicator::ITransactionalReplicator> & transactionalReplicatorWRef,
                /* [in] */ KStringView const & workFolder,
                /* [in][optional] */ KSharedArray<TxnReplicator::IStateProvider2::SPtr> const * const children) override;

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

            TxnReplicator::OperationDataStream::SPtr GetCurrentState() override;

            ktl::Awaitable<void> BeginSettingCurrentStateAsync() override;

            ktl::Awaitable<void> SetCurrentStateAsync(
                /* [in] */ std::int64_t stateRecordNumber,
                /* [in] */ Data::Utilities::OperationData const & operationData,
                /* [in] */ ktl::CancellationToken const& cancellationToken) override;

            ktl::Awaitable<void> EndSettingCurrentStateAsync(
                /* [in] */ ktl::CancellationToken const& cancellationToken) override;

        public: // Remove State Provider operations. Table lock.
            ktl::Awaitable<void> PrepareForRemoveAsync(
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ ktl::CancellationToken const & cancellationToken) override;

        public: // State Provider Operations
            ktl::Awaitable<TxnReplicator::OperationContext::CSPtr> ApplyAsync(
                /* [in] */ std::int64_t logicalSequenceNumber,
                /* [in] */ TxnReplicator::TransactionBase const & transactionBase,
                /* [in] */ TxnReplicator::ApplyContext::Enum applyContext,
                /* [in][optional] */ Data::Utilities::OperationData const * const metadataPtr,
                /* [in][optional] */ Data::Utilities::OperationData const * const dataPtr) override;

            void Unlock(/* [in] */ TxnReplicator::OperationContext const & operationContext) override;

        private:
            void TraceAndThrowOnFailure(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ std::wstring const & traceInfo) const;

            CompatRDStateProvider(
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments);
            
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
