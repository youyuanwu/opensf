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
                TxnReplicator::ITransactionalReplicator & transactionalReplicator,
                TxnReplicator::ILoggingReplicator & loggingReplicator) = 0;

            virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(
                bool completeCheckpoint,
                bool cleanupRestore,
                ktl::CancellationToken & cancellationToken) = 0;

            virtual ktl::Awaitable<void> ChangeRoleAsync(
                FABRIC_REPLICA_ROLE newRole,
                ktl::CancellationToken & cancellationToken) = 0;

            virtual ktl::Awaitable<ktl::StatusCode> CloseAsync(ktl::CancellationToken & cancellationToken) = 0;

        public: // Notification APIs
            virtual ktl::StatusCode RegisterStateManagerChangeHandler(
                TxnReplicator::IStateManagerChangeHandler & stateManagerChangeHandler) noexcept  = 0;

            virtual ktl::StatusCode UnRegisterStateManagerChangeHandler() noexcept = 0;
        };
    }
}
