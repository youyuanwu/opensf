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
        // Recovery Manager is used during recovery to read the log and restore
        // the in memory state of the replicator to the same state as what it would have been
        // before the replica going down
        //
        class RecoveryManager final
            : public KObject<RecoveryManager>
            , public KShared<RecoveryManager>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(RecoveryManager)
            
        public:

            static RecoveryManager::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ LogManager & logManager,
                /* [in] */ PhysicalLogWriterCallbackManager & callbackManager,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords,
                /* [in] */ KAllocator & allocator);

            __declspec(property(get = get_RecoveryError)) ktl::StatusCode RecoveryError;
            ktl::StatusCode get_RecoveryError()
            {
                return recoveryError_;
            }

            __declspec(property(get = get_RecoveredLsn)) std::int64_t RecoveredLsn;
            std::int64_t get_RecoveredLsn()
            {
                return recoveredLsn_;
            }

            __declspec(property(get = get_LastRecoveredAtomicRedoOperationLsn)) std::int64_t LastRecoveredAtomicRedoOperationLsn;
            std::int64_t get_LastRecoveredAtomicRedoOperationLsn()
            {
                return lastRecoveredAtomicRedoOperationLsn_;
            }

            __declspec(property(get = get_IsRemovingStateAfterOpen)) bool IsRemovingStateAfterOpen;
            bool get_IsRemovingStateAfterOpen()
            {
                return isRemovingStateAfterOpen_;
            }

            __declspec(property(get = get_RecoveredLastEndCheckpointRecord)) LogRecordLib::EndCheckpointLogRecord::SPtr RecoveredLastEndCheckpointRecord;
            LogRecordLib::EndCheckpointLogRecord::SPtr get_RecoveredLastEndCheckpointRecord()
            {
                return recoveredLastEndCheckpointRecord_;
            }

            __declspec(property(get = get_RecoveryLogsReader)) LogRecordLib::RecoveryPhysicalLogReader::SPtr RecoveryLogsReader;
            LogRecordLib::RecoveryPhysicalLogReader::SPtr get_RecoveryLogsReader()
            {
                return recoveryLogReader_;
            }
    
            ktl::Awaitable<TxnReplicator::RecoveryInformation> OpenAsync(
                /* [in] */ bool shouldLocalStateBeRemoved,
                /* [in] */ LogRecordLib::RecoveryPhysicalLogReader & recoveryReader,
                /* [in] */ bool isRestoring);

            ktl::Awaitable<ktl::StatusCode> PerformRecoveryAsync(
                /* [in] */ RecoveredOrCopiedCheckpointState & recoveredOrCopiedCheckpointState,
                /* [in] */ OperationProcessor & operationProcessor,
                /* [in] */ CheckpointManager & checkpointManager,
                /* [in] */ TransactionManager & transactionManager,
                /* [in] */ LogRecordsDispatcher & logRecordsDispatcher,
                /* [in] */ ReplicatedLogManager & replicatedLogManager,
                /* [in] */ std::int64_t readAheadSize,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & config);

            void OnTailTruncation(/* [in] */ std::int64_t newTailLsn);

            void Reuse();

            void DisposeRecoveryReadStreamIfNeeded();

        private:

            RecoveryManager(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ LogManager & logManager,
                /* [in] */ PhysicalLogWriterCallbackManager & callbackManager,
                /* [in] */ LogRecordLib::InvalidLogRecords & invalidLogRecords);

            LogManager::SPtr const logManager_;
            LogRecordLib::InvalidLogRecords::SPtr const invalidLogRecords_;

            ktl::StatusCode recoveryError_;
            bool logCompleteCheckpointAfterRecovery_;
            PhysicalLogWriterCallbackManager::SPtr callbackManager_;
            std::int64_t recoveredLsn_;
            bool isRemovingStateAfterOpen_;
            std::int64_t lastRecoveredAtomicRedoOperationLsn_;

            LogRecordLib::LogRecord::SPtr tailRecordAtStart_;
            LogRecordLib::EndCheckpointLogRecord::SPtr recoveredLastEndCheckpointRecord_;
            LogRecordLib::RecoveryPhysicalLogReader::SPtr recoveryLogReader_;
        };
    }
}
