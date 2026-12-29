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

        virtual ktl::StatusCode GetLastStableSequenceNumber(std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode GetLastCommittedSequenceNumber(std::int64_t & lsn) noexcept = 0;

        virtual ktl::StatusCode GetCurrentEpoch(FABRIC_EPOCH & epoch) noexcept = 0;

        virtual ktl::StatusCode RegisterTransactionChangeHandler(
            ITransactionChangeHandler & transactionChangeHandler) noexcept = 0;

        virtual ktl::StatusCode UnRegisterTransactionChangeHandler() noexcept = 0;

        virtual ktl::StatusCode RegisterStateManagerChangeHandler(
            IStateManagerChangeHandler & stateManagerChangeHandler) noexcept = 0;

        virtual ktl::StatusCode UnRegisterStateManagerChangeHandler() noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupAsync(
            IBackupCallbackHandler & backupCallbackHandler,
            BackupInfo & result) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> BackupAsync(
            IBackupCallbackHandler & backupCallbackHandler,
            FABRIC_BACKUP_OPTION backupOption,
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken,
            BackupInfo & result) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            KString const & backupFolder) noexcept = 0;

        virtual ktl::Awaitable<ktl::StatusCode> RestoreAsync(
            KString const & backupFolder,
            FABRIC_RESTORE_POLICY restorePolicy,
            Common::TimeSpan const & timeout,
            ktl::CancellationToken const & cancellationToken) noexcept = 0;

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
            std::int64_t & lastPeriodicCheckpointTimeTicks,
            std::int64_t & lastPeriodicTruncationTimeTicks) noexcept
        {
            static_cast<void>(lastPeriodicCheckpointTimeTicks);
            static_cast<void>(lastPeriodicTruncationTimeTicks);
            CODING_ASSERT("STATUS_NOT_IMPLEMENTED");
        }
    };
}
