// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    // Interface: LoggingReplicator -> StateManager.
    // 
    // The interface LoggingReplicator uses to talk to the only State Provider it knowns: StateManager.
    struct IStateProviderManager
    {
        K_SHARED_INTERFACE(IStateProviderManager)
        K_WEAKREF_INTERFACE(IStateProviderManager)

    public:
        virtual  ktl::Awaitable<ktl::StatusCode> ApplyAsync(
            std::int64_t logicalSequenceNumber,
            TransactionBase const & transactionBase,
            ApplyContext::Enum applyContext,
            Data::Utilities::OperationData const * const metadataPtr,
            Data::Utilities::OperationData const * const dataPtr,
            OperationContext::CSPtr & result) noexcept = 0;

        virtual ktl::StatusCode Unlock(OperationContext const & operationContext) noexcept = 0;

        virtual ktl::StatusCode PrepareCheckpoint(std::int64_t checkpointLSN) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
            ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
            ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupCheckpointAsync(
            KString const & backupDirectory,
            ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
            KString const & backupDirectory,
            ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::StatusCode GetCurrentState(
            FABRIC_REPLICA_ID replicaId,
            OperationDataStream::SPtr & result) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BeginSettingCurrentStateAsync() noexcept = 0;
        
        /// This API will not get called if copy process gets aborted in the middle.
        virtual ktl::Awaitable<ktl::StatusCode> EndSettingCurrentState() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> SetCurrentStateAsync(
            std::int64_t stateRecordNumber,
            Data::Utilities::OperationData const & data) noexcept = 0;

        // This API is required for Restore.
        virtual ktl::Awaitable<void> ChangeRoleAsync(
            FABRIC_REPLICA_ROLE newRole,
            ktl::CancellationToken & cancellationToken) = 0;
    };
}
