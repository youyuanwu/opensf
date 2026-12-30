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
            /* [in] */ std::int64_t logicalSequenceNumber,
            /* [in] */ TransactionBase const & transactionBase,
            /* [in] */ ApplyContext::Enum applyContext,
            /* [in][optional] */ Data::Utilities::OperationData const * const metadataPtr,
            /* [in][optional] */ Data::Utilities::OperationData const * const dataPtr,
            /* [out] */ OperationContext::CSPtr & result) noexcept = 0;

        virtual ktl::StatusCode Unlock(/* [in] */ OperationContext const & operationContext) noexcept = 0;

        virtual ktl::StatusCode PrepareCheckpoint(/* [in] */ std::int64_t checkpointLSN) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> PerformCheckpointAsync(
            /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> CompleteCheckpointAsync(
            /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupCheckpointAsync(
            /* [in] */ KString const & backupDirectory,
            /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreCheckpointAsync(
            /* [in] */ KString const & backupDirectory,
            /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept = 0;

        virtual ktl::StatusCode GetCurrentState(
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [out] */ OperationDataStream::SPtr & result) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BeginSettingCurrentStateAsync() noexcept = 0;
        
        /// This API will not get called if copy process gets aborted in the middle.
        virtual ktl::Awaitable<ktl::StatusCode> EndSettingCurrentState() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> SetCurrentStateAsync(
            /* [in] */ std::int64_t stateRecordNumber,
            /* [in] */ Data::Utilities::OperationData const & data) noexcept = 0;

        // This API is required for Restore.
        virtual ktl::Awaitable<void> ChangeRoleAsync(
            /* [in] */ FABRIC_REPLICA_ROLE newRole,
            /* [in] */ ktl::CancellationToken & cancellationToken) = 0;
    };
}
