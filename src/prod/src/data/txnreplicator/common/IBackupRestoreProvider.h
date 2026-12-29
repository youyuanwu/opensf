// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct IBackupRestoreProvider
    {
        K_SHARED_INTERFACE(IBackupRestoreProvider);
        K_WEAKREF_INTERFACE(IBackupRestoreProvider);

    public:
        virtual ktl::Awaitable<ktl::StatusCode> CancelTheAbortingOfTransactionsIfNecessaryAsync() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(
            IBackupFolderInfo const * const backupFolderInfoPtr,
            RecoveryInformation & recoveryInformation) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> PerformRecoveryAsync(TxnReplicator::RecoveryInformation const & recoveryInfo) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BecomePrimaryAsync(bool isForRestore) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> CloseAsync() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> PrepareForRestoreAsync() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> PerformUpdateEpochAsync(
            TxnReplicator::Epoch const & epoch,
            FABRIC_SEQUENCE_NUMBER previousEpochLastLsn) noexcept = 0;
    };
}
