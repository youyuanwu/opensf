// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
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
        // FabricComponent
        //

        Common::ErrorCode OnClose() override;

    public:

        //
        // IReplicatedStore
        //

        virtual Common::ErrorCode InitializeLocalStoreForUnittests(bool databaseShouldExist) override;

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

    private:

        class CloseAsyncOperation;

        std::wstring workingDirectory_;
        Common::ComponentRootSPtr mockComponentRoot_;
        std::shared_ptr<KtlLogger::KtlLoggerNode> ktlLogger_;
        std::shared_ptr<TSLocalStore> localStore_;
    };
}
