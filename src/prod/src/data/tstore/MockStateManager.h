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
            KAllocator & allocator,
            TxnReplicator::ITransactionalReplicator& replicator,
            Data::StateManager::IStateProvider2Factory& factory);

        TxnReplicator::Transaction::SPtr CreateTransaction();

        ktl::Awaitable<void> CommitAddAsync(TxnReplicator::Transaction& txn);
        ktl::Awaitable<void> CommitRemoveAsync(TxnReplicator::Transaction& txn);

        ktl::Awaitable<void> AddAsync(
            TxnReplicator::Transaction & transaction,
            KUriView const & stateProviderName,
            KStringView const & stateProvider,
            Data::Utilities::OperationData const * const initializationParameters,
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken);

        ktl::Awaitable<void> RemoveAsync(
            TxnReplicator::Transaction & transaction,
            KUriView const & stateProviderName,
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken);

        ktl::Awaitable<void> CloseAsync();

    private:

        KString::CSPtr CreateFileString(KStringView const & name);

        MockStateManager(
            TxnReplicator::ITransactionalReplicator& replicator,
            Data::StateManager::IStateProvider2Factory& factory);

        KUriView stateProviderName_ = L"fabric:/TemporaryName";
        Data::Utilities::OperationData const * initializationParameters;
        TxnReplicator::IStateProvider2::SPtr stateProviderSPtr_;
        Data::StateManager::IStateProvider2Factory::SPtr spFactorySPtr_;
        TxnReplicator::ITransactionalReplicator::SPtr replicatorSPtr_;
    };
}
