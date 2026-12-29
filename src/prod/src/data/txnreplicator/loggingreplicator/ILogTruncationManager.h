// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        struct ILogTruncationManager
        {
            K_SHARED_INTERFACE(ILogTruncationManager)

        public:

            __declspec(property(get = get_PeriodicTruncationState)) PeriodicCheckpointTruncationState::Enum PeriodicCheckpointTruncationState;
            virtual PeriodicCheckpointTruncationState::Enum get_PeriodicTruncationState() const = 0;

            virtual ktl::Awaitable<void> BlockSecondaryPumpIfNeeded(std::int64_t lastStableLsn) = 0;

            virtual bool ShouldBlockOperationsOnPrimary() = 0;

            virtual KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> GetOldTransactions(TransactionMap & transactionMap) = 0;

            virtual bool ShouldIndex() = 0;

            virtual bool ShouldCheckpointOnPrimary(
                TransactionMap & transactionMap,
                KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> & abortTxList) = 0;

            virtual bool ShouldCheckpointOnSecondary(TransactionMap & transactionMap) = 0;

            virtual bool ShouldTruncateHead() = 0;
    
            virtual ReplicatedLogManager::IsGoodLogHeadCandidateCalculator GetGoodLogHeadCandidateCalculator() = 0;

            virtual void OnCheckpointCompleted(
                ktl::StatusCode status,
                Data::LogRecordLib::CheckpointState::Enum checkpointState,
                bool isRecoveredCheckpoint) = 0;

            virtual void OnTruncationCompleted() = 0;

            virtual void InitiatePeriodicCheckpoint() = 0;

            virtual void Recover(
                std::int64_t recoveredCheckpointTime,
                std::int64_t recoveredTruncationTime) = 0;
        };
    }
}
