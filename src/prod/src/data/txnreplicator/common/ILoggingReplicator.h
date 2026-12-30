// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    struct ILoggingReplicator
        : public Data::Utilities::IDisposable
        , public ITransactionManager
        , public IVersionManager
    {
        K_SHARED_INTERFACE(ILoggingReplicator)
        K_WEAKREF_INTERFACE(ILoggingReplicator)

    public:
        typedef KDelegate<ktl::Awaitable<ktl::StatusCode>(FABRIC_REPLICA_ROLE, ktl::CancellationToken)> StateManagerBecomeSecondaryDelegate;

        __declspec(property(get = get_HasPersistedState)) bool HasPersistedState;
        virtual bool get_HasPersistedState() const = 0;

        virtual ktl::Awaitable<ktl::StatusCode> OpenAsync(/* [out] */ RecoveryInformation & recoveryInformation) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> PerformRecoveryAsync(/* [in] */ RecoveryInformation const & recoveryInformation) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> CloseAsync() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BecomeActiveSecondaryAsync(/* [in] */ StateManagerBecomeSecondaryDelegate stateManagerCRDelegate) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BecomeIdleSecondaryAsync() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BecomeNoneAsync() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BecomePrimaryAsync(bool isForRestore) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> DeleteLogAsync() noexcept = 0;

        virtual ktl::StatusCode GetSafeLsnToRemoveStateProvider(/* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual bool IsReadable() noexcept = 0;

        virtual ktl::StatusCode GetLastStableSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode GetLastCommittedSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode GetCurrentEpoch(/* [out] */ FABRIC_EPOCH & epoch) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupAsync(
            /* [in] */ IBackupCallbackHandler & backupCallbackHandler,
            /* [out] */ BackupInfo & backupInfo) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupAsync(
            /* [in] */ IBackupCallbackHandler & backupCallbackHandler,
            /* [in] */ FABRIC_BACKUP_OPTION backupOption,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken,
            /* [out] */ BackupInfo & backupInfo) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            /* [in] */ KString const & backupFolder) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            /* [in] */ KString const & backupFolder,
            /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept = 0;
 
    public: // Notification APIs
        virtual ktl::StatusCode RegisterTransactionChangeHandler(
            /* [in] */ TxnReplicator::ITransactionChangeHandler & transactionChangeHandler) noexcept = 0;

        virtual ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept = 0;

    public: // Test support
        virtual ktl::StatusCode Test_RequestCheckpointAfterNextTransaction() noexcept
        {
            CODING_ASSERT("Test_SetTestHookContext not implemented");
        }

        virtual ktl::StatusCode Test_GetPeriodicCheckpointAndTruncationTimestampTicks(
            /* [out] */ std::int64_t & lastPeriodicCheckpointTimeTicks,
            /* [out] */ std::int64_t & lastPeriodicTruncationTimeTicks) noexcept
        {
            static_cast<void>(lastPeriodicCheckpointTimeTicks);
            static_cast<void>(lastPeriodicTruncationTimeTicks);
            CODING_ASSERT("STATUS_NOT_IMPLEMENTED");
        }
    };
}
