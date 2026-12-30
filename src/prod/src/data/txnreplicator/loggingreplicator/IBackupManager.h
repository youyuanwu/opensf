// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        struct IBackupManager : IBackupLog
        {
            using SPtr = KSharedPtr<IBackupManager>;
            using CSPtr = KSharedPtr<IBackupManager const>;

            /// <summary>
            /// Return boolean indicating whether LoggingReplicator should delete its persisted state.
            /// </summary>
            /// <returns>Boolean indicating whether LoggingReplicator should delete its persisted state.</returns>
            virtual bool ShouldCleanState() const = 0;

            /// <summary>
            /// Informs backup that cleaning has been completed.
            /// </summary>
            virtual void StateCleaningComplete() = 0;

            virtual bool IsLogUnavailableDueToRestore() const noexcept = 0;

            virtual ktl::Awaitable<TxnReplicator::BackupInfo> BackupAsync(
                /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler) = 0;

            virtual ktl::Awaitable<TxnReplicator::BackupInfo> BackupAsync(
                /* [in] */ TxnReplicator::IBackupCallbackHandler & backupCallbackHandler,
                /* [in] */ FABRIC_BACKUP_OPTION backupOption,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;

            virtual ktl::Awaitable<void> RestoreAsync(
                /* [in] */ KString const & backupFolder) = 0;

            virtual ktl::Awaitable<void> RestoreAsync(
                /* [in] */ KString const & backupFolder,
                /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
                /* [in] */ Common::TimeSpan const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;

            virtual void EnableBackup() noexcept  = 0;
            virtual ktl::Awaitable<void> DisableBackupAndDrainAsync() = 0;

            virtual void EnableRestore() noexcept = 0;
            virtual void DisableRestore() noexcept = 0;

            virtual ktl::StatusCode DeletePersistedState() noexcept = 0;
        };
    }
}
