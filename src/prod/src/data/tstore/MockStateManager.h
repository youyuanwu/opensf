// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#define MOCK_SP_TAG 'tpSM'

namespace TStoreTests
{
    class MockStateManager
        : public KObject<MockStateManager>
        , public KShared<MockStateManager>
    {
        K_FORCE_SHARED(MockStateManager)

    public:
        static SPtr Create(
            /* [in] */ KAllocator & allocator,
            /* [in] */ TxnReplicator::ITransactionalReplicator& replicator,
            /* [in] */ Data::StateManager::IStateProvider2Factory& factory);

        TxnReplicator::Transaction::SPtr CreateTransaction();

        ktl::Awaitable<void> CommitAddAsync(/* [in] */ TxnReplicator::Transaction& txn);
        ktl::Awaitable<void> CommitRemoveAsync(/* [in] */ TxnReplicator::Transaction& txn);

        ktl::Awaitable<void> AddAsync(
            /* [in] */ TxnReplicator::Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ KStringView const & stateProvider,
            /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken);

        ktl::Awaitable<void> RemoveAsync(
            /* [in] */ TxnReplicator::Transaction & transaction,
            /* [in] */ KUriView const & stateProviderName,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken);

        ktl::Awaitable<void> CloseAsync();

    private:

        KString::CSPtr CreateFileString(/* [in] */ KStringView const & name);

        MockStateManager(
            /* [in] */ TxnReplicator::ITransactionalReplicator& replicator,
            /* [in] */ Data::StateManager::IStateProvider2Factory& factory);

        KUriView stateProviderName_ = L"fabric:/TemporaryName";
        Data::Utilities::OperationData const * initializationParameters;
        TxnReplicator::IStateProvider2::SPtr stateProviderSPtr_;
        Data::StateManager::IStateProvider2Factory::SPtr spFactorySPtr_;
        TxnReplicator::ITransactionalReplicator::SPtr replicatorSPtr_;
    };
}
