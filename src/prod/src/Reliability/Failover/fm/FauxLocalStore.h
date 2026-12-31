// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

#include <cstddef>
namespace Reliability
{
    namespace FailoverManagerComponent
    {
        //This is dummy implementation of the IReplicatedStore interface which does nothing
        //It returns success for all writes and false for all reads
        //This is used by the FMM since its store is meant to be in memory and all the caches
        //already store the data
        class FauxLocalStore : public Store::IReplicatedStore
        {
        public:
            FauxLocalStore() {}

            virtual ~FauxLocalStore() {}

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

        public:
            //
            // IReplicatedStore
            //
            virtual bool GetIsActivePrimary() const override { return true; }

            virtual Common::ErrorCode GetLastCommittedSequenceNumber(/* [out] */ FABRIC_SEQUENCE_NUMBER &) override { return Common::ErrorCodeValue::NotImplemented; }

            virtual ::FABRIC_TRANSACTION_ISOLATION_LEVEL GetDefaultIsolationLevel() override
            {
                return FABRIC_TRANSACTION_ISOLATION_LEVEL::FABRIC_TRANSACTION_ISOLATION_LEVEL_DEFAULT;
            }

            virtual Common::ErrorCode CreateTransaction(
                /* [out] */ TransactionSPtr & transactionSPtr) override;

            virtual Common::ErrorCode CreateSimpleTransaction(
                /* [out] */ TransactionSPtr & transactionSPtr) override;

            virtual Common::ErrorCode CreateEnumerationByTypeAndKey(
                /* [in] */ TransactionSPtr const & transaction,
                /* [in] */ std::wstring const & type,
                /* [in] */ std::wstring const & keyStart,
                /* [out] */ EnumerationSPtr & enumerationSPtr) override;

            virtual Common::ErrorCode Insert(
                TransactionSPtr const & transaction,
                std::wstring const & type,
                std::wstring const & key,
                /* [in] */ void const * value,
                size_t valueSizeInBytes) override;

            virtual Common::ErrorCode Update(
                TransactionSPtr const & transaction,
                std::wstring const & type,
                std::wstring const & key,
                FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
                std::wstring const & newKey,
                /* [in][optional] */ void const * newValue,
                size_t valueSizeInBytes) override;

            virtual Common::ErrorCode Delete(
                TransactionSPtr const & transaction,
                std::wstring const & type,
                std::wstring const & key,
                FABRIC_SEQUENCE_NUMBER checkOperationNumber = Store::ILocalStore::SequenceNumberIgnore) override;

            virtual FILETIME GetStoreUtcFILETIME() override;

        private:

            class Transaction : public TransactionBase
            {
                DENY_COPY(Transaction);
            public:
                Transaction();
                virtual ~Transaction();

                virtual Common::AsyncOperationSPtr BeginCommit(
                    Common::TimeSpan const timeout,
                    Common::AsyncCallback const & callback,
                    Common::AsyncOperationSPtr const & state);
                virtual Common::ErrorCode EndCommit(
                    Common::AsyncOperationSPtr const &,
                    /* [out] */ ::FABRIC_SEQUENCE_NUMBER & commitSequenceNumber);

                virtual void AcquireLock() {}
                virtual void ReleaseLock() {}

                virtual Common::ErrorCode Commit(
                    ::FABRIC_SEQUENCE_NUMBER & commitSequenceNumber,
                    Common::TimeSpan const timeout = Common::TimeSpan::MaxValue);
                virtual void Rollback();
            };

            class Enumeration : public EnumerationBase
            {
                DENY_COPY(Enumeration);
            public:
                Enumeration();
                virtual ~Enumeration();

                virtual Common::ErrorCode MoveNext();
                virtual Common::ErrorCode CurrentOperationLSN(/* [in][out] */ FABRIC_SEQUENCE_NUMBER & operationLSN);
                virtual Common::ErrorCode CurrentLastModifiedFILETIME(/* [in][out] */ FILETIME & fileTime);
                virtual Common::ErrorCode CurrentLastModifiedOnPrimaryFILETIME(/* [in][out] */ FILETIME & fileTime);
                virtual Common::ErrorCode CurrentType(/* [in][out] */ std::wstring & buffer);
                virtual Common::ErrorCode CurrentKey(/* [in][out] */ std::wstring & buffer);
                virtual Common::ErrorCode CurrentValue(/* [in][out] */ std::vector<std::byte> & buffer);
                virtual Common::ErrorCode CurrentValueSize(/* [in][out] */ size_t & size);
            };
        };
        typedef std::unique_ptr<FauxLocalStore> FauxLocalStoreUPtr;
    }
}
