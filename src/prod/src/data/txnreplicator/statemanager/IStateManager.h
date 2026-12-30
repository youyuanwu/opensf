// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        struct IStateManager
            : public TxnReplicator::IStateProviderMap
            , public ITransactionStateManager
            , public TxnReplicator::IStateProviderManager
        {
            K_SHARED_INTERFACE(IStateManager)
            K_WEAKREF_INTERFACE(IStateManager)

        public: // Life cycle
            virtual void Initialize(
                /* [in] */ TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                /* [in] */ TxnReplicator::ILoggingReplicator & loggingReplicator) = 0;

            virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(
                /* [in] */ bool completeCheckpoint,
                /* [in] */ bool cleanupRestore,
                /* [in] */ ktl::CancellationToken & cancellationToken) = 0;

            virtual ktl::Awaitable<void> ChangeRoleAsync(
                /* [in] */ FABRIC_REPLICA_ROLE newRole,
                /* [in] */ ktl::CancellationToken & cancellationToken) = 0;

            virtual ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken & cancellationToken) = 0;

        public: // Notification APIs
            virtual ktl::StatusCode RegisterStateManagerChangeHandler(
                /* [in] */ TxnReplicator::IStateManagerChangeHandler & stateManagerChangeHandler) noexcept  = 0;

            virtual ktl::StatusCode UnRegisterStateManagerChangeHandler() noexcept = 0;
        };
    }
}
