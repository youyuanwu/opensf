// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        //
        // Class used for linking log records.
        //
        class LogRecordsMap final
            : public KObject<LogRecordsMap>
            , public KShared<LogRecordsMap>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(LogRecordsMap)
            
        public:

            typedef enum Mode
            {
                Recovery,
                Restore,
            }Mode;

            static LogRecordsMap::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ LogRecordLib::IndexingLogRecord & indexingLogRecord,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ KAllocator & allocator);

            static LogRecordsMap::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ std::int64_t startingLogicalSequenceNumber,
                /* [in] */ TransactionMap & transactionMap,
                /* [in] */ TxnReplicator::Epoch const & currentLogTailEpoch,
                /* [in] */ std::int64_t lastStableLsn,
                /* [in] */ LogRecordLib::ProgressVector & progressVector,
                /* [in] */ LogRecordLib::BeginCheckpointLogRecord & recoveredLastCompletedBeginCheckpointRecord,
                /* [in] */ LogRecordLib::EndCheckpointLogRecord & recoveredLastEndCheckpointRecord,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ KAllocator & allocator);

             __declspec(property(get = get_CurrentLogTailEpoch)) TxnReplicator::Epoch CurrentLogTailEpoch;
            TxnReplicator::Epoch get_CurrentLogTailEpoch()
            {
                return currentLogTailEpoch_;
            }

            __declspec(property(get = get_LastCompletedEndCheckpointRecord)) LogRecordLib::EndCheckpointLogRecord::SPtr LastCompletedEndCheckpointRecord;
            LogRecordLib::EndCheckpointLogRecord::SPtr get_LastCompletedEndCheckpointRecord()
            {
                return lastCompletedEndCheckpointRecord_;
            }

             __declspec(property(get = get_LastInProgressCheckpointRecord)) LogRecordLib::BeginCheckpointLogRecord::SPtr LastInProgressCheckpointRecord;
            LogRecordLib::BeginCheckpointLogRecord::SPtr get_LastInProgressCheckpointRecord()
            {
                return lastInProgressCheckpointRecord_;
            }

            __declspec(property(get = get_LastLinkedPhysicalRecord)) LogRecordLib::PhysicalLogRecord::SPtr LastLinkedPhysicalRecord;
            LogRecordLib::PhysicalLogRecord::SPtr get_LastLinkedPhysicalRecord()
            {
                return lastLinkedPhysicalRecord_;
            }

             __declspec(property(get = get_LastPhysicalRecord)) LogRecordLib::PhysicalLogRecord::SPtr LastPhysicalRecord;
            LogRecordLib::PhysicalLogRecord::SPtr get_LastPhysicalRecord()
            {
                return lastPhysicalRecord_;
            }

            __declspec(property(get = get_LastLogicalSequenceNumber)) std::int64_t LastLogicalSequenceNumber;
            std::int64_t get_LastLogicalSequenceNumber()
            {
                return lastLogicalSequenceNumber_;
            }

            __declspec(property(get = get_LastRecoveredAtomicRedoOperationLsn)) std::int64_t LastRecoveredAtomicRedoOperationLsn;
            std::int64_t get_LastRecoveredAtomicRedoOperationLsn()
            {
                return lastRecoveredAtomicRedoOperationLsn_;
            }

            __declspec(property(get = get_LastStableLsn)) std::int64_t LastStableLsn;
            std::int64_t get_LastStableLsn()
            {
                return lastStableLsn_;
            }

            __declspec(property(get = get_ProgressVector)) LogRecordLib::ProgressVector::SPtr ProgressVectorValue;
            LogRecordLib::ProgressVector::SPtr get_ProgressVector()
            {
                return progressVector_;
            }

            __declspec(property(get = get_TransactionMap)) TransactionMap::SPtr TransactionMapValue;
            TransactionMap::SPtr get_TransactionMap()
            {
                return transactionMap_;
            }

            __declspec(property(get = get_LastPeriodicTruncationTime)) std::int64_t LastPeriodicTruncationTimeTicks;
            std::int64_t get_LastPeriodicTruncationTime() const
            {
                return lastPeriodicTruncationTimeTicks_;
            }

            void ProcessLogRecord(/* [in] */ LogRecordLib::LogRecord & logRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::LogRecord & logRecord,
                /* [out] */ bool & isRecoverableRecord);

        private:

            LogRecordsMap(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ LogRecordLib::IndexingLogRecord & indexingLogRecord,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords);

            LogRecordsMap(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ std::int64_t startingLogicalSequenceNumber,
                /* [in] */ TransactionMap & transactionMap,
                /* [in] */ TxnReplicator::Epoch const & currentLogTailEpoch,
                /* [in] */ std::int64_t lastStableLsn,
                /* [in] */ LogRecordLib::ProgressVector & progressVector,
                /* [in] */ LogRecordLib::BeginCheckpointLogRecord & recoveredLastCompletedBeginCheckpointRecord,
                /* [in] */ LogRecordLib::EndCheckpointLogRecord & recoveredLastEndCheckpointRecord,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords);

            void ProcessLogRecord(/* [in] */ LogRecordLib::PhysicalLogRecord & physicalLogRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::BeginTransactionOperationLogRecord & beginTransactionRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::OperationLogRecord & operationLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::EndTransactionLogRecord & endTransactionLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::BarrierLogRecord & barrierLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::BackupLogRecord & backupLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::BeginCheckpointLogRecord & beginCheckpointLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::EndCheckpointLogRecord & endCheckpointLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::CompleteCheckPointLogRecord & completeCheckpointLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::TruncateHeadLogRecord & truncateHeadLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::IndexingLogRecord & indexingLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::InformationLogRecord & informationLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::TruncateTailLogRecord & truncateTailLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            void ProcessLogRecord(
                /* [in] */ LogRecordLib::UpdateEpochLogRecord & updateEpochLogRecord,
                /* [out] */ bool & isRecoverableRecord);

            LogRecordLib::IndexingLogRecord::SPtr const firstIndexingLogRecord_;
            Mode const mode_;
            LogRecordLib::InvalidLogRecords::SPtr const invalidLogRecords_;

            LogRecordLib::BeginCheckpointLogRecord::SPtr recoveredLastCompletedBeginCheckpointRecord_;
            LogRecordLib::EndCheckpointLogRecord::SPtr recoveredLastEndCheckpointRecord_;

            LogRecordLib::EndCheckpointLogRecord::SPtr lastCompletedEndCheckpointRecord_;
            LogRecordLib::BeginCheckpointLogRecord::SPtr lastInProgressCheckpointRecord_;
            LogRecordLib::PhysicalLogRecord::SPtr lastLinkedPhysicalRecord_;
            LogRecordLib::PhysicalLogRecord::SPtr lastPhysicalRecord_;

            std::int64_t lastLogicalSequenceNumber_;
            std::int64_t lastRecoveredAtomicRedoOperationLsn_;
            std::int64_t lastStableLsn_;

            TxnReplicator::Epoch currentLogTailEpoch_;
            LogRecordLib::ProgressVector::SPtr progressVector_;
            TransactionMap::SPtr transactionMap_;

            std::int64_t lastPeriodicTruncationTimeTicks_;
        };
    }
}
