// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

namespace Store
{
    class TSReplicatedStore
        : public IReplicatedStore
        , public Api::IDataLossHandler
        , public Common::RootedObject
        , public PartitionedReplicaTraceComponent<Common::TraceTaskCodes::ReplicatedStore>
        , protected TSComponent
    {
        DENY_COPY(TSReplicatedStore)

    public:

        static Common::Global<KUriView> TStoreProviderName;
        static Common::Global<KStringView> TStoreProviderType;

    public:

        TSReplicatedStore(
            Common::Guid const & partitionId,
            ::FABRIC_REPLICA_ID replicaId,
            Reliability::ReplicationComponent::ReplicatorSettingsUPtr &&,
            TSReplicatedStoreSettingsUPtr &&,
            Api::IStoreEventHandlerPtr const &,
            Api::ISecondaryEventHandlerPtr const &,
            Common::ComponentRoot const &);

        virtual ~TSReplicatedStore();

    public:

        ::FABRIC_REPLICA_ROLE GetReplicatorRole() const;

        KAllocator & GetAllocator();

        void WaitForInitialization();

        void TransientFault(std::wstring const & message, Common::ErrorCode const & error);

    public:

        //
        // IStoreBase
        //

        virtual ::FABRIC_TRANSACTION_ISOLATION_LEVEL GetDefaultIsolationLevel() override;

        virtual Common::ErrorCode CreateTransaction(/* [out] */ TransactionSPtr &) override;

        virtual FILETIME GetStoreUtcFILETIME() override;

        virtual Common::ErrorCode CreateEnumerationByTypeAndKey(
            /* [in] */ TransactionSPtr const & transaction,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & keyStart,
            /* [out] */ EnumerationSPtr & enumerationSPtr) override;

        virtual Common::ErrorCode ReadExact(
            /* [in] */ TransactionSPtr const & tx,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & keyStart,
            /* [out] */ std::vector<std::byte> & value,
            /* [out] */ std::int64_t & operationLsn) override;

        virtual Common::ErrorCode ReadExact(
            /* [in] */ TransactionSPtr const & tx,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & keyStart,
            /* [out] */ std::vector<std::byte> & value,
            /* [out] */ std::int64_t & operationLsn,
            /* [out] */ FILETIME & lastModified) override;

    public:

        //
        // IReplicatedStore
        //

        virtual bool GetIsActivePrimary() const override;
        virtual Common::ErrorCode GetLastCommittedSequenceNumber(/* [out] */ FABRIC_SEQUENCE_NUMBER &) override;

        virtual Common::ErrorCode CreateSimpleTransaction(
            /* [out] */ TransactionSPtr & transactionSPtr) override;

        virtual Common::ErrorCode Insert(
            /* [in] */ TransactionSPtr const & transaction,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & key,
            /* [in] */ void const * value,
            /* [in] */ size_t valueSizeInBytes) override;

        virtual Common::ErrorCode Update(
            /* [in] */ TransactionSPtr const & transaction,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & key,
            /* [in] */ std::int64_t checkOperationNumber,
            /* [in] */ std::wstring const & newKey,
            /* [in][optional] */ void const * newValue,
            /* [in] */ size_t valueSizeInBytes) override;

        virtual Common::ErrorCode Delete(
            /* [in] */ TransactionSPtr const & transaction,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & key,
            /* [in] */ std::int64_t checkOperationNumber = ILocalStore::SequenceNumberIgnore) override;

        virtual Common::ErrorCode SetThrottleCallback(ThrottleCallback const &) override;

        virtual Common::ErrorCode GetCurrentEpoch(/* [out] */ FABRIC_EPOCH &) const override;
            
        virtual Common::ErrorCode UpdateReplicatorSettings(FABRIC_REPLICATOR_SETTINGS const &) override;

        virtual Common::ErrorCode UpdateReplicatorSettings(Reliability::ReplicationComponent::ReplicatorSettingsUPtr const &) override;

        Common::ErrorCode GetQueryStatus(/* [out] */ Api::IStatefulServiceReplicaStatusResultPtr &) override;

        void SetQueryStatusDetails(std::wstring const &);
        void SetMigrationQueryResult(std::unique_ptr<MigrationQueryResult> &&) override;

        void Test_SetTestHookContext(TestHooks::TestHookContext const &) override;

    public:

        //
        // IStatefulServiceReplica
        //

        virtual Common::AsyncOperationSPtr BeginOpen(
            ::FABRIC_REPLICA_OPEN_MODE openMode,
            Common::ComPointer<::IFabricStatefulServicePartition> const & partition,
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & parent) override;

        virtual Common::ErrorCode EndOpen(
            Common::AsyncOperationSPtr const & asyncOperation, 
            /* [out] */ Common::ComPointer<::IFabricReplicator> & replicator) override;

        virtual Common::AsyncOperationSPtr BeginChangeRole(
            ::FABRIC_REPLICA_ROLE newRole,
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & parent) override;    

        virtual Common::ErrorCode EndChangeRole(
            Common::AsyncOperationSPtr const & asyncOperation, 
            /* [out] */ std::wstring & serviceLocation) override;

        virtual Common::AsyncOperationSPtr BeginClose(
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & parent) override;

        virtual Common::ErrorCode EndClose(
            Common::AsyncOperationSPtr const & asyncOperation) override;

        virtual void Abort() override;

    protected:

        //
        // IDataLossHandler
        //

        virtual Common::AsyncOperationSPtr BeginOnDataLoss(
            /* [in] */ Common::AsyncCallback const & callback,
            /* [in] */ Common::AsyncOperationSPtr const & parent) override;

        virtual Common::ErrorCode EndOnDataLoss(
            /* [in] */ Common::AsyncOperationSPtr const & asyncOperation,
            /* [out] */ bool & isStateChanged) override;

    protected:

        //
        // TSComponent
        //

        Common::StringLiteral const & GetTraceComponent() const override;
        std::wstring const & GetTraceId() const override;

    private:

        class ComTransactionalReplicatorRuntimeConfigurations;
        class ComStateProviderFactory;
        class OpenAsyncOperation;
        class ChangeRoleAsyncOperation;
        class CloseAsyncOperation;

        Common::ErrorCode InitializeReplicator(/* [out] */ Common::ComPointer<IFabricReplicator> &);
        void RetryInitializeStore();
        void ScheduleInitializeStore(Common::TimeSpan const & delay);
        ktl::Task InitializeStoreTask(Common::ComponentRootSPtr const & root);
        ktl::Awaitable<Common::ErrorCode> InitializeStoreAsync(Common::ComponentRootSPtr const & root);
        void CancelInitializationTimer();

        Common::ErrorCode OnOpen(/* [out] */ Common::ComPointer<IFabricReplicator> &);
        Common::ErrorCode OnChangeRole();

        //
        // FabricComponent (used by FM)
        //
        Common::ErrorCode OnClose() override;

        bool ApplicationCanReadWrite();
        bool HasReadStatus();
        bool HasWriteStatus();
        bool InternalHasReadStatus();
        bool InternalHasWriteStatus();
        Common::ComPointer<IFabricStatefulServicePartition> TryGetPartition();

        void TryUnregisterChangeHandler();

        IKvs::SPtr TSReplicatedStore::TryGetTStore() const;
        IKvsTransaction::SPtr TSReplicatedStore::GetTStoreTransaction(TransactionSPtr const &);
        Common::ErrorCode TryGetTxReplicator(/* [out] */ TxnReplicator::ITransactionalReplicator::SPtr &) const;

        FABRIC_REPLICATOR_SETTINGS const * CreateReplicatorSettings(
            /* [in] */ Common::ScopedHeap &,
            Reliability::ReplicationComponent::ReplicatorSettingsUPtr const &);

        Common::ErrorCode CreateKey(std::wstring const & type, std::wstring const & key, /* [out] */ KString::SPtr &);
        Common::ErrorCode CreateBuffer(void const * value, size_t valueSize, /* [out] */ KBuffer::SPtr &);

        Reliability::ReplicationComponent::ReplicatorSettingsUPtr replicatorSettings_;
        TSReplicatedStoreSettingsUPtr storeSettings_;

        KtlSystem * ktlSystem_;

        Common::ComPointer<IFabricTransactionalReplicator> stateReplicator_;
        TxnReplicator::ITransactionalReplicator::SPtr transactionalReplicator_;
        mutable Common::RwLock txReplicatorLock_;
        IKvs::SPtr innerStore_;
        mutable Common::RwLock innerStoreLock_;

        Api::IStoreEventHandlerPtr storeEventHandler_;
        Api::ISecondaryEventHandlerPtr secondaryEventHandler_;
        KSharedPtr<TSChangeHandler> changeHandler_;

        Common::atomic_bool isInitializationActive_;
        Common::TimerSPtr initializationTimer_;
        Common::RwLock initializationTimerLock_;
        Common::ManualResetEvent initializedEvent_;

        Common::ComPointer<::IFabricStatefulServicePartition> partition_;
        Common::RwLock partitionLock_;
        FABRIC_REPLICA_ROLE replicaRole_;
        Common::atomic_bool isActive_;

        Common::RwLock queryStatusDetailsLock_;
        std::wstring queryStatusDetails_;
        MigrationQueryResultSPtr migrationDetails_;

        // Used for fault injection from FabricTest
        //
        TestHooks::TestHookContext testHookContext_;
    };
}
