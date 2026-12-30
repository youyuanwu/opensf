// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ktllogger/KtlLoggerPointers.h"

namespace Store
{
    class TSUnitTestStore : public IReplicatedStore
    {
    private:

        TSUnitTestStore(std::wstring const & workingDirectory);

    public:

        virtual ~TSUnitTestStore();

        static IReplicatedStoreUPtr Create(std::wstring const & workingDirectory);

    public:

        //
        // IStoreBase
        //

        virtual ::FABRIC_TRANSACTION_ISOLATION_LEVEL GetDefaultIsolationLevel() override;

        virtual Common::ErrorCode CreateTransaction(TransactionSPtr &) override;

        virtual FILETIME GetStoreUtcFILETIME() override;

        virtual Common::ErrorCode CreateEnumerationByTypeAndKey(
            TransactionSPtr const & transaction,
            std::wstring const & type,
            std::wstring const & keyStart,
            EnumerationSPtr & enumerationSPtr) override;

        virtual Common::ErrorCode ReadExact(
            TransactionSPtr const & tx,
            std::wstring const & type,
            std::wstring const & keyStart,
            std::vector<byte> & value,
            int64 & operationLsn) override;

        virtual Common::ErrorCode ReadExact(
            TransactionSPtr const & tx,
            std::wstring const & type,
            std::wstring const & keyStart,
            std::vector<byte> & value,
            int64 & operationLsn,
            FILETIME & lastModified) override;

    public:

        //
        // FabricComponent
        //

        Common::ErrorCode OnClose() override;

    public:

        //
        // IReplicatedStore
        //

        virtual Common::ErrorCode InitializeLocalStoreForUnittests(bool databaseShouldExist) override;

        virtual bool GetIsActivePrimary() const override;
        virtual Common::ErrorCode GetLastCommittedSequenceNumber(FABRIC_SEQUENCE_NUMBER &) override;

        virtual Common::ErrorCode CreateSimpleTransaction(
            TransactionSPtr & transactionSPtr) override;

        virtual Common::ErrorCode Insert(
            TransactionSPtr const & transaction,
            std::wstring const & type,
            std::wstring const & key,
            void const * value,
            size_t valueSizeInBytes) override;

        virtual Common::ErrorCode Update(
            TransactionSPtr const & transaction,
            std::wstring const & type,
            std::wstring const & key,
            int64 checkOperationNumber,
            std::wstring const & newKey,
            void const * newValue,
            size_t valueSizeInBytes) override;

        virtual Common::ErrorCode Delete(
            TransactionSPtr const & transaction,
            std::wstring const & type,
            std::wstring const & key,
            int64 checkOperationNumber = ILocalStore::SequenceNumberIgnore) override;

        virtual Common::ErrorCode SetThrottleCallback(ThrottleCallback const &) override;

        virtual Common::ErrorCode GetCurrentEpoch(FABRIC_EPOCH &) const override;
            
        virtual Common::ErrorCode UpdateReplicatorSettings(FABRIC_REPLICATOR_SETTINGS const &) override;

        virtual Common::ErrorCode UpdateReplicatorSettings(Reliability::ReplicationComponent::ReplicatorSettingsUPtr const &) override;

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
            Common::ComPointer<::IFabricReplicator> & replicator) override;

        virtual Common::AsyncOperationSPtr BeginChangeRole(
            ::FABRIC_REPLICA_ROLE newRole,
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & parent) override;    

        virtual Common::ErrorCode EndChangeRole(
            Common::AsyncOperationSPtr const & asyncOperation, 
            std::wstring & serviceLocation) override;

        virtual Common::AsyncOperationSPtr BeginClose(
            Common::AsyncCallback const & callback, 
            Common::AsyncOperationSPtr const & parent) override;

        virtual Common::ErrorCode EndClose(
            Common::AsyncOperationSPtr const & asyncOperation) override;

        virtual void Abort() override;

    private:

        class CloseAsyncOperation;

        std::wstring workingDirectory_;
        Common::ComponentRootSPtr mockComponentRoot_;
        std::shared_ptr<KtlLogger::KtlLoggerNode> ktlLogger_;
        std::shared_ptr<TSLocalStore> localStore_;
    };
}
