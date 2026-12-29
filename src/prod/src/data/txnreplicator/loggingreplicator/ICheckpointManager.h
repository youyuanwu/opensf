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

            virtual ktl::StatusCode ReplicateBarrier(LogRecordLib::BarrierLogRecord::SPtr & result) = 0;

            virtual ktl::Awaitable<void> ApplyCheckpointIfPermittedAsync(
                LogRecordLib::LogRecord & record,
                ktl::StatusCode flushError) = 0;

            virtual void ApplyLogHeadTruncationIfPermitted(
                LogRecordLib::LogRecord & record,
                ktl::StatusCode flushError) = 0;

            virtual LogRecordLib::CopyModeFlag::Enum GetLogRecordsToCopy(
                LogRecordLib::ProgressVector & targetProgressVector,
                TxnReplicator::Epoch const & targetLogHeadEpoch,
                std::int64_t targetLogHeadLsn,
                std::int64_t targetLogTailLsn,
                std::int64_t lastRecoveredAtomicRedoOperationLsn,
                std::int64_t targetReplicaId,
                std::int64_t & sourceStartingLsn,
                std::int64_t & targetStartingLsn,
                Utilities::IAsyncEnumerator<LogRecordLib::LogRecord::SPtr>::SPtr & logRecordsToCopy,
                LogRecordLib::BeginCheckpointLogRecord::SPtr & completedBeginCheckpointRecord) = 0;

            virtual ktl::Awaitable<bool> AcquireBackupAndCopyConsistencyLockAsync(
                KStringView const locker,
                KDuration const & timeout,
                ktl::CancellationToken const & cancellationToken) = 0;
            
            virtual void ReleaseBackupAndCopyConsistencyLock(KStringView const & lockReleaser) = 0;

            virtual ktl::Awaitable<bool> AcquireStateManagerApiLockAsync(
                KStringView const locker,
                KDuration const & timeout,
                ktl::CancellationToken const & cancellationToken) = 0;

            virtual void ReleaseStateManagerApiLock(KStringView const & lockReleaser) = 0;
        };
    }
}
