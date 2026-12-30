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

            virtual ktl::Awaitable<void> BlockSecondaryPumpIfNeeded(/* [in] */ std::int64_t lastStableLsn) = 0;

            virtual bool ShouldBlockOperationsOnPrimary() = 0;

            virtual KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> GetOldTransactions(/* [in] */ TransactionMap & transactionMap) = 0;

            virtual bool ShouldIndex() = 0;

            virtual bool ShouldCheckpointOnPrimary(
                /* [in] */ TransactionMap & transactionMap,
                /* [out] */ KArray<LogRecordLib::BeginTransactionOperationLogRecord::SPtr> & abortTxList) = 0;

            virtual bool ShouldCheckpointOnSecondary(/* [in] */ TransactionMap & transactionMap) = 0;

            virtual bool ShouldTruncateHead() = 0;
    
            virtual ReplicatedLogManager::IsGoodLogHeadCandidateCalculator GetGoodLogHeadCandidateCalculator() = 0;

            virtual void OnCheckpointCompleted(
                /* [in] */ ktl::StatusCode status,
                /* [in] */ Data::LogRecordLib::CheckpointState::Enum checkpointState,
                /* [in] */ bool isRecoveredCheckpoint) = 0;

            virtual void OnTruncationCompleted() = 0;

            virtual void InitiatePeriodicCheckpoint() = 0;

            virtual void Recover(
                /* [in] */ std::int64_t recoveredCheckpointTime,
                /* [in] */ std::int64_t recoveredTruncationTime) = 0;
        };
    }
}
