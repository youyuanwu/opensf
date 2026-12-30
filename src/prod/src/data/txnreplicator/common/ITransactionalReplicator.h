// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TestHooks { class TestHookContext; }

namespace TxnReplicator
{
    struct ITransactionalReplicator :
        public IStateProviderMap,
        public ITransactionManager,
        public IVersionManager
    {
        K_SHARED_INTERFACE(ITransactionalReplicator)
        K_WEAKREF_INTERFACE(ITransactionalReplicator)

    public:
        __declspec(property(get = get_IsReadable)) bool IsReadable;
        virtual bool get_IsReadable() const = 0;

        __declspec(property(get = get_StatefulPartition)) Data::Utilities::IStatefulPartition::SPtr StatefulPartition;
        virtual Data::Utilities::IStatefulPartition::SPtr get_StatefulPartition() const = 0;

        __declspec(property(get = get_HasPersistedState)) bool HasPeristedState;
        virtual bool get_HasPersistedState() const = 0;

        virtual ktl::StatusCode GetLastStableSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode GetLastCommittedSequenceNumber(/* [out] */ std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode GetCurrentEpoch(/* [out] */ FABRIC_EPOCH & epoch) noexcept = 0;

        virtual ktl::StatusCode RegisterTransactionChangeHandler(
            /* [in] */ ITransactionChangeHandler & transactionChangeHandler) noexcept = 0;

        virtual ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept = 0;

        virtual ktl::StatusCode RegisterStateManagerChangeHandler(
            /* [in] */ IStateManagerChangeHandler & stateManagerChangeHandler) noexcept = 0;

        virtual ktl::StatusCode UnRegisterStateManagerChangeHandler() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupAsync(
            /* [in] */ IBackupCallbackHandler & backupCallbackHandler,
            /* [out] */ BackupInfo & result) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupAsync(
            /* [in] */ IBackupCallbackHandler & backupCallbackHandler,
            /* [in] */ FABRIC_BACKUP_OPTION backupOption,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken,
            /* [out] */ BackupInfo & result) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            /* [in] */ KString const & backupFolder) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            /* [in] */ KString const & backupFolder,
            /* [in] */ FABRIC_RESTORE_POLICY restorePolicy,
            /* [in] */ Common::TimeSpan const & timeout,
            /* [in] */ ktl::CancellationToken const & cancellationToken) noexcept = 0;

    public: // Test Support
        virtual ktl::StatusCode Test_RequestCheckpointAfterNextTransaction() noexcept
        {
            CODING_ASSERT("Test_RequestCheckpointAfterNextTransaction not implemented");
        }

        virtual void Test_SetTestHookContext(TestHooks::TestHookContext const &)
        {
            CODING_ASSERT("Test_SetTestHookContext not implemented");
        }

        virtual TestHooks::TestHookContext const & Test_GetTestHookContext()
        {
            CODING_ASSERT("Test_GetTestHookContext not implemented");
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
