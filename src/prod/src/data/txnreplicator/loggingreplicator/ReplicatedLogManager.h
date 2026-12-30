// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // Responsible for replicating logical records and inserting into the log in LSN order
        // For physical records, replication is skipped
        //
        class ReplicatedLogManager final
            : public KObject<ReplicatedLogManager>
            , public KShared<ReplicatedLogManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
            , public IReplicatedLogManager
        {
            K_FORCE_SHARED(ReplicatedLogManager);
            K_SHARED_INTERFACE_IMP(IReplicatedLogManager);

        public:

            typedef KDelegate<LogRecordLib::BeginCheckpointLogRecord::SPtr(bool)> AppendCheckpointCallback;
            typedef KDelegate<bool(LogRecordLib::IndexingLogRecord &)> IsGoodLogHeadCandidateCalculator;

            static ReplicatedLogManager::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ LogManager & logManager,
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredrCopiedCheckpointState,
                /* [in][optional] */ LogRecordLib::IndexingLogRecord * const currentHead,
                /* [in] */ RoleContextDrainState & roleContextDrainState,
                /* [in] */ IStateReplicator & stateReplicator,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ KAllocator & allocator);

#ifdef DBG
            // This method is to ensure that the V2 replicator does not pass invalid data to either the V1 or the logger
            // If the user passes in NULL, the V2 replicator does the right conversions
            static void ValidateOperationData(/* [in] */ Utilities::OperationData const & data);
#endif

            __declspec(property(get = get_CurrentLogHeadRecord)) LogRecordLib::IndexingLogRecord::SPtr CurrentLogHeadRecord;
            LogRecordLib::IndexingLogRecord::SPtr get_CurrentLogHeadRecord() const
            {
                return currentLogHeadRecord_.Get();
            }

            __declspec(property(get = get_CurrentLogTailEpoch)) TxnReplicator::Epoch CurrentLogTailEpoch;
            TxnReplicator::Epoch get_CurrentLogTailEpoch() const override
            {
                return currentLogTailEpoch_;
            }

            __declspec(property(get = get_CurrentLogTailLsn)) std::int64_t CurrentLogTailLsn;
            std::int64_t get_CurrentLogTailLsn() const override
            {
                return currentLogTailLsn_;
            }

            __declspec(property(get = get_LastCompletedBeginCheckpointRecord)) LogRecordLib::BeginCheckpointLogRecord::SPtr LastCompletedBeginCheckpointRecord;
            LogRecordLib::BeginCheckpointLogRecord::SPtr get_LastCompletedBeginCheckpointRecord() const
            {
                if (LastCompletedEndCheckpointRecord == nullptr)
                {
                    return nullptr;
                }

                return LastCompletedEndCheckpointRecord->LastCompletedBeginCheckpointRecord;
            }

            __declspec(property(get = get_LastCompletedEndCheckpointRecord)) LogRecordLib::EndCheckpointLogRecord::SPtr LastCompletedEndCheckpointRecord;
            LogRecordLib::EndCheckpointLogRecord::SPtr get_LastCompletedEndCheckpointRecord() const override
            {
                return lastCompletedEndCheckpointRecord_.Get();
            }

            __declspec(property(get = get_LastIndexRecord)) LogRecordLib::IndexingLogRecord::SPtr LastIndexRecord;
            LogRecordLib::IndexingLogRecord::SPtr get_LastIndexRecord() const
            {
                return lastIndexRecord_.Get();
            }

            __declspec(property(get = get_LastInformationRecord)) LogRecordLib::InformationLogRecord::SPtr LastInformationRecord;
            LogRecordLib::InformationLogRecord::SPtr get_LastInformationRecord() const override
            {
                return lastInformationRecord_.Get();
            }

            __declspec(property(get = get_LastInProgressCheckpointRecord)) LogRecordLib::BeginCheckpointLogRecord::SPtr LastInProgressCheckpointRecord;
            LogRecordLib::BeginCheckpointLogRecord::SPtr get_LastInProgressCheckpointRecord() const
            {
                return lastInProgressCheckpointRecord_.Get();
            }

            __declspec(property(get = get_LastInProgressTruncateHeadRecord)) LogRecordLib::TruncateHeadLogRecord::SPtr LastInProgressTruncateHeadRecord;
            LogRecordLib::TruncateHeadLogRecord::SPtr get_LastInProgressTruncateHeadRecord() const
            {
                return lastInProgressTruncateHeadRecord_.Get();
            }

            __declspec(property(get = get_LastLinkedPhysicalRecord)) LogRecordLib::PhysicalLogRecord::SPtr LastLinkedPhysicalRecord;
            LogRecordLib::PhysicalLogRecord::SPtr get_LastLinkedPhysicalRecord() const
            {
                return lastLinkedPhysicalRecord_.Get();
            }

            __declspec(property(get = get_InnerLogManager)) LogManager::SPtr InnerLogManager;
            LogManager::SPtr get_InnerLogManager() const
            {
                // Never re-assigned after construction. Safe to read
                return logManager_;
            }

            __declspec(property(get = get_ProgressVectorValue)) LogRecordLib::ProgressVector::SPtr ProgressVectorValue;
            LogRecordLib::ProgressVector::SPtr get_ProgressVectorValue() const override
            {
                LogRecordLib::ProgressVector::SPtr result;

                K_LOCK_BLOCK(progressVectorLock_)
                {
                    result = progressVector_;
                }

                return result;
            }

            __declspec(property(get = get_RoleContextDrainStateValue)) RoleContextDrainState::SPtr RoleContextDrainStateValue;
            RoleContextDrainState::SPtr get_RoleContextDrainStateValue() const
            {
                // Never re-assigned after construction. Safe to read
                return roleContextDrainState_;
            }

            // IStateReplicator::SPtr const stateReplicator_
            __declspec(property(get = get_StateReplicator)) IStateReplicator::SPtr const StateReplicator;
            IStateReplicator::SPtr get_StateReplicator() const
            {
                return stateReplicator_;
            }

            TxnReplicator::Epoch GetEpoch(
                /* [in] */ FABRIC_SEQUENCE_NUMBER LSN) const override;

            LogRecordLib::IndexingLogRecord::CSPtr GetIndexingLogRecordForBackup() const override;

            ktl::StatusCode AppendBarrier(
                /* [in] */ LogRecordLib::BarrierLogRecord & barrierLogRecord,
                /* [in] */ bool isPrimary);

            std::int64_t AppendWithoutReplication(
                /* [in] */ LogRecordLib::LogicalLogRecord & record,
                /* [in][optional] */ TransactionManager * const transactionManager);

            ktl::Awaitable<void> AwaitLsnOrderingTaskOnPrimaryAsync();

            ktl::Awaitable<ktl::StatusCode> AwaitReplication(/* [in] */ LogRecordLib::LogicalLogRecord & logicalRecord);

            void CompleteCheckpoint();

            void EndCheckpoint(/* [in] */ LogRecordLib::BeginCheckpointLogRecord & lastInProgressCheckpointRecord);

            ktl::Awaitable<void> FlushEndCheckpointAsync();

            ktl::Awaitable<void> FlushInformationRecordAsync(
                /* [in] */ LogRecordLib::InformationEvent::Enum type,
                /* [in] */ bool closeLog,
                /* [in] */ KStringView const initiator);

            LogRecordLib::LogRecord::SPtr GetEarliestRecord();

            void Index();

            void Information(/* [in] */ LogRecordLib::InformationEvent::Enum type) override;

            void OnCompletePendingCheckpoint();

            void OnCompletePendingLogHeadTruncation();

            void OnTruncateTailOfLastLinkedPhysicalRecord();

            ktl::StatusCode ReplicateAndLog(
                /* [in] */ LogRecordLib::LogicalLogRecord & record,
                /* [out] */ std::int64_t & bufferedRecordSizeBytes,
                /* [in][optional] */ TransactionManager * const transactionManager) override;

            void Reuse();

            void Reuse(
                /* [in] */ LogRecordLib::ProgressVector & progressVector,
                /* [in][optional] */ LogRecordLib::EndCheckpointLogRecord * const lastCompletedEndCheckpointRecord,
                /* [in][optional] */ LogRecordLib::PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in][optional] */ LogRecordLib::InformationLogRecord * const lastInformationRecord,
                /* [in] */ LogRecordLib::IndexingLogRecord & currentLogHeadRecord,
                /* [in] */ TxnReplicator::Epoch const & tailEpoch,
                /* [in] */ std::int64_t tailLsn);

            void SetCheckpointCallback(/* [in] */ AppendCheckpointCallback const & appendCheckpointCallback);

            void SetTailEpoch(/* [in] */ TxnReplicator::Epoch const & epoch);

            void SetTailLsn(/* [in] */ std::int64_t lsn);

            void InsertBeginCheckpoint(/* [in] */ LogRecordLib::BeginCheckpointLogRecord & record);

            void InsertTruncateHeadCallerHoldsLock(
                /* [in] */ LogRecordLib::TruncateHeadLogRecord & record,
                /* [in] */ LogRecordLib::IndexingLogRecord & headRecord);

            void OnReplicationError(
                /* [in] */ LogRecordLib::LogicalLogRecord const & record,
                /* [in] */ ktl::StatusCode errorCode);

            LogRecordLib::TruncateHeadLogRecord::SPtr TruncateHead(
                /* [in] */ bool isStable,
                /* [in] */ std::int64_t lastPeriodicTruncationTimeStampTicks,
                /* [in] */ IsGoodLogHeadCandidateCalculator & isGoodLogHeadCandidateCalculator);

            void TruncateTail(/* [in] */ std::int64_t tailLsn);

            void UpdateEpochRecord(
                /* [in] */ LogRecordLib::UpdateEpochLogRecord & record);

        private:

            ReplicatedLogManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ LogManager & logManager,
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredrCopiedCheckpointState,
                /* [in][optional] */ LogRecordLib::IndexingLogRecord * const currentHead,
                /* [in] */ RoleContextDrainState & roleContextDrainState,
                /* [in] */ IStateReplicator & stateReplicator,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords);

            void AddCheckpointIfNeededCallerHoldsLock(/* [in] */ bool isPrimary);

            std::int64_t Append(
                /* [in] */ LogRecordLib::LogicalLogRecord & record,
                /* [in][optional] */ TransactionManager * const transactionManager,
                /* [in] */ bool isPrimary);

            void BeginCheckpointCallerHoldsLock(/* [in] */ LogRecordLib::BeginCheckpointLogRecord & record);

            void EndCheckpointCallerHoldsLock(/* [in] */ LogRecordLib::BeginCheckpointLogRecord & lastInProgressCheckpointRecord);

            LogRecordLib::LogRecord::SPtr GetEarliestRecordCallerHoldsLock();

            void InformationCallerHoldsLock(/* [in] */ LogRecordLib::InformationEvent::Enum type);

            std::int64_t InsertBufferedRecordCallerHoldsLock(
                /* [in] */ LogRecordLib::LogicalLogRecord & record,
                /* [in] */ bool isPrimary,
                /* [out] */ std::int32_t & pendingCount);

            std::int64_t LsnOrderingInsertCallerHoldsLock(
                /* [in] */ LogRecordLib::LogicalLogRecord & record,
                /* [in] */ bool isPrimary,
                /* [out] */ ktl::AwaitableCompletionSource<void>::SPtr & lsnOrderingTcsToSignal);

            void OnBarrierBufferedCallerHoldsLock(
                /* [in] */ LogRecordLib::BarrierLogRecord & record,
                /* [in] */ bool isPrimary);

            void OnOperationAcceptance();

            void OnOperationAcceptanceException(); // We are not inside lsnorderinglock_ here

            std::int32_t OnOperationLogInitiationCallerHoldsLock();

            ktl::StatusCode BeginReplicate(/* [in] */ LogRecordLib::LogicalLogRecord & record);

            LogManager::SPtr const logManager_;
            RoleContextDrainState::SPtr const roleContextDrainState_;
            IStateReplicator::SPtr const stateReplicator_;
            RecoveredOrCopiedCheckpointState::SPtr const recoveredOrCopiedCheckpointState_;
            LogRecordLib::InvalidLogRecords::SPtr const invalidLogRecords_;

            mutable std::mutex lsnOrderingLock_;
            KArray<LogRecordLib::LogicalLogRecord::SPtr> lsnOrderingQueue_;
            ktl::AwaitableCompletionSource<void>::SPtr lsnOrderingTcs_;
            Common::atomic_long operationAcceptedCount_;
            AppendCheckpointCallback appendCheckpointCallback_;

            Data::Utilities::ThreadSafeSPtrCache<LogRecordLib::IndexingLogRecord> currentLogHeadRecord_;
            TxnReplicator::Epoch currentLogTailEpoch_;
            volatile std::int64_t currentLogTailLsn_;
            Data::Utilities::ThreadSafeSPtrCache<LogRecordLib::EndCheckpointLogRecord> lastCompletedEndCheckpointRecord_;
            Data::Utilities::ThreadSafeSPtrCache<LogRecordLib::IndexingLogRecord> lastIndexRecord_;
            Data::Utilities::ThreadSafeSPtrCache<LogRecordLib::InformationLogRecord> lastInformationRecord_;
            Data::Utilities::ThreadSafeSPtrCache<LogRecordLib::BeginCheckpointLogRecord> lastInProgressCheckpointRecord_;
            Data::Utilities::ThreadSafeSPtrCache<LogRecordLib::TruncateHeadLogRecord> lastInProgressTruncateHeadRecord_;
            Data::Utilities::ThreadSafeSPtrCache<LogRecordLib::PhysicalLogRecord> lastLinkedPhysicalRecord_;

            // It is possible InitiateCheckpoint method is trying to read progress vector while update epoch is invoked in parallel
            // Hence need to protect it
            mutable std::mutex progressVectorLock_;
            LogRecordLib::ProgressVector::SPtr progressVector_;
        };
    }
}
