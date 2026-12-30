// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        struct ICheckpointManager
        {
            K_SHARED_INTERFACE(ICheckpointManager);
            K_WEAKREF_INTERFACE(ICheckpointManager);

        public:
            __declspec(property(get = get_LastStableLsn)) FABRIC_SEQUENCE_NUMBER LastStableLsn;
            virtual FABRIC_SEQUENCE_NUMBER get_LastStableLsn() const = 0;

            virtual ktl::StatusCode ReplicateBarrier(/* [out] */ LogRecordLib::BarrierLogRecord::SPtr & result) = 0;

            virtual ktl::Awaitable<void> ApplyCheckpointIfPermittedAsync(
                /* [in] */ LogRecordLib::LogRecord & record,
                /* [in] */ ktl::StatusCode flushError) = 0;

            virtual void ApplyLogHeadTruncationIfPermitted(
                /* [in] */ LogRecordLib::LogRecord & record,
                /* [in] */ ktl::StatusCode flushError) = 0;

            virtual LogRecordLib::CopyModeFlag::Enum GetLogRecordsToCopy(
                /* [in] */ LogRecordLib::ProgressVector & targetProgressVector,
                /* [in] */ TxnReplicator::Epoch const & targetLogHeadEpoch,
                /* [in] */ std::int64_t targetLogHeadLsn,
                /* [in] */ std::int64_t targetLogTailLsn,
                /* [in] */ std::int64_t lastRecoveredAtomicRedoOperationLsn,
                /* [in] */ std::int64_t targetReplicaId,
                /* [out] */ std::int64_t & sourceStartingLsn,
                /* [out] */ std::int64_t & targetStartingLsn,
                /* [out] */ Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr & logRecordsToCopy,
                /* [out] */ LogRecordLib::BeginCheckpointLogRecord::SPtr & completedBeginCheckpointRecord) = 0;

            virtual ktl::Awaitable<bool> AcquireBackupAndCopyConsistencyLockAsync(
                /* [in] */ KStringView const locker,
                /* [in] */ KDuration const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;
            
            virtual void ReleaseBackupAndCopyConsistencyLock(/* [in] */ KStringView const & lockReleaser) = 0;

            virtual ktl::Awaitable<bool> AcquireStateManagerApiLockAsync(
                /* [in] */ KStringView const locker,
                /* [in] */ KDuration const & timeout,
                /* [in] */ ktl::CancellationToken const & cancellationToken) = 0;

            virtual void ReleaseStateManagerApiLock(/* [in] */ KStringView const & lockReleaser) = 0;
        };
    }
}
