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
        typedef enum PerfCounterName
        {
            Invalid,
            LogFlushBytes,
            AvgBytesPerFlush,
            AvgFlushLatency,
            AvgSerializationLatency

        } PerfCounterName;

        //
        // PhysicalLogWriter is the component that manages the logical log stream and primarily provides the WAL semantics to the replicator
        // The 2 primary functions are:
        //  1. InsertBufferedRecord(LogRecord) - It inserts a log record to the buffered list of records. It is not thread safe and the upper level must call this 
        //                                       method in the order of appending records in the log.
        //
        //  2. FlushAsync() - Flushes all the records that were inserted into the buffered list. If there is an outstanding flush pending, a new flush is not issued until the previous one completes
        //
        class PhysicalLogWriter final 
            : public Utilities::IDisposable
            , public KObject<PhysicalLogWriter>
            , public KShared<PhysicalLogWriter>
            , public Utilities::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::LR>
        {
            K_FORCE_SHARED(PhysicalLogWriter)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:

            static PhysicalLogWriter::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::Log::ILogicalLog & logicalLogStream,
                /* [in] */ PhysicalLogWriterCallbackManager & callbackManager,
                /* [in] */ std::int32_t maxWriteCacheSizeBytes,
                /* [in] */ bool recomputeOffsets,
                /* [in] */ LogRecordLib::LogRecord & invalidTailRecord,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ KAllocator & allocator);

            static PhysicalLogWriter::SPtr Create(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::Log::ILogicalLog & logicalLogStream,
                /* [in] */ PhysicalLogWriterCallbackManager & callbackManager,
                /* [in] */ std::int32_t maxWriteCacheSizeBytes,
                /* [in] */ bool recomputeOffsets,
                /* [in] */ LogRecordLib::LogRecord & tailRecord,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ ktl::StatusCode closedError,
                /* [in] */ KAllocator & allocator);

            __declspec(property(get = get_CurrentLogTailRecord)) LogRecordLib::LogRecord::SPtr CurrentLogTailRecord;
            LogRecordLib::LogRecord::SPtr get_CurrentLogTailRecord() const
            {
                return currentLogTailRecord_.Get();
            }

            __declspec(property(get = get_CurrentLastPhysicalRecord)) LogRecordLib::PhysicalLogRecord::SPtr CurrentLastPhysicalRecord;
            LogRecordLib::PhysicalLogRecord::SPtr get_CurrentLastPhysicalRecord() const
            {
                ASSERT_IF(
                    LogRecordLib::LogRecord::IsInvalid(lastPhysicalRecord_.RawPtr()),
                    "{0} LogRecord::IsInvalid(lastPhysicalRecord_.RawPtr)",
                    TraceId);

                return lastPhysicalRecord_;
            }

            __declspec(property(get = get_ClosedError)) ktl::StatusCode ClosedError;
            ktl::StatusCode get_ClosedError() const
            {
                return closedError_.load();
            }

            __declspec(property(get = get_CallbackManager)) PhysicalLogWriterCallbackManager::SPtr const & CallbackManager;
            PhysicalLogWriterCallbackManager::SPtr const & get_CallbackManager() const
            {
                return callbackManager_;
            }

            __declspec(property(get = get_BufferedRecordsBytes)) std::int64_t BufferedRecordsBytes;
            std::int64_t get_BufferedRecordsBytes()
            {
                return bufferedRecordsBytes_.load();
            }

            __declspec(property(get = get_PendingFlushRecordsBytes)) std::int64_t PendingFlushRecordsBytes;
            std::int64_t get_PendingFlushRecordsBytes()
            {
                return pendingFlushRecordsBytes_.load();
            }

            __declspec(property(get = get_IsCompletelyFlushed )) bool IsCompletelyFlushed;
            bool get_IsCompletelyFlushed() const
            {
                return (bufferedRecords_ == nullptr && pendingFlushRecords_ == nullptr && flushingRecords_ == nullptr);
            }

            __declspec(property(get = get_ShouldThrottleWrites)) bool ShouldThrottleWrites;
            bool get_ShouldThrottleWrites()
            {
                return PendingFlushRecordsBytes > maxWriteCacheSizeInBytes_;
            }

            __declspec(property(get = get_ResetCallbackManager, put = set_ResetCallbackManager )) bool ResetCallbackManager;
            bool get_ResetCallbackManager() const
            {
                return isCallbackManagerReset_;
            }

            void set_ResetCallbackManager(bool value)
            {
                isCallbackManagerReset_ = value;
            }

            __declspec(property(get = get_IsDisposed)) bool IsDisposed;
            bool get_IsDisposed() const
            {
                return isDisposed_;
            }

            void Dispose() override;

            //
            // Adds the record to the list of buffered records without issuing a write to the disk
            // The input is not a const because the record's previous physical log record and psn are updated in this method
            //
            // Returns the number of bytes that are buffered currently
            //
            std::int64_t InsertBufferedRecord(/* [in] */ LogRecordLib::LogRecord & logRecord);
            
            //
            // Issues a flush for all the buffered records
            //
            ktl::Awaitable<void> FlushAsync(KStringView const initiator);// This is const instead of const & as we call flushasync after a co_await
            
            // 
            // During truncate tail and re-initialization of a new log after full copy, the tail is set using this method
            //
            void SetTailRecord(/* [in] */ LogRecordLib::LogRecord & tailRecord);

            // 
            // The head is truncated to the given position
            //
            ktl::Awaitable<ktl::StatusCode> TruncateLogHeadAsync(/* [in] */ std::uint64_t headRecordPosition);

            // 
            // The tail is truncated to the given position after a false progress during build
            //
            ktl::Awaitable<ktl::StatusCode> TruncateLogTail(/* [in] */ LogRecordLib::LogRecord & newTailRecord);
            
            //
            // used by the group commit logic to ensure it waits until a pending flush is complete before issuing a new group commit
            //
            ktl::AwaitableCompletionSource<void>::SPtr GetFlushCompletionTask();

            //
            // Sets a closed exception, which ensures that further calls to flush or insertbufferedrecord does not accept new writes
            //
            void PrepareToClose();

            //
            // TEST ONLY
            // Aborts all buffered, flushing and pending flush records by setting them to nullptr
            // Used to allow PhysicalLogWriter dispose in LogTruncationManager.ShouldCheckpoint tests
            //
            void Test_ClearRecords();

        private:

            PhysicalLogWriter(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::Log::ILogicalLog & logicalLogStream,
                /* [in] */ PhysicalLogWriterCallbackManager & callbackManager,
                /* [in] */ std::int32_t maxWriteCacheSizeBytes,
                /* [in] */ bool recomputeOffsets,
                /* [in] */ LogRecordLib::LogRecord & invalidTailRecord,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig);

            PhysicalLogWriter(
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::Log::ILogicalLog & logicalLogStream,
                /* [in] */ PhysicalLogWriterCallbackManager & callbackManager,
                /* [in] */ std::int32_t maxWriteCacheSizeBytes,
                /* [in] */ bool recomputeOffsets,
                /* [in] */ LogRecordLib::LogRecord  & tailRecord,
                /* [in] */ TxnReplicator::TRPerformanceCountersSPtr const & perfCounters,
                /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr const & healthClient,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ ktl::StatusCode closedError);

            static void WakeupFlushWaiters(/* [in][optional] */ KSharedArray<ktl::AwaitableCompletionSource<void>::SPtr> const * const waitingTasks);

            static void InitializeCompletedTcs(
                /* [out] */ ktl::AwaitableCompletionSource<void>::SPtr & tcs,
                /* [in] */ KAllocator & allocator);

            ktl::Task FlushTask(/* [in] */ ktl::AwaitableCompletionSource<void> & initiatingTcs);

            void FailedFlushTask(/* [in][out] */ KSharedArray<ktl::AwaitableCompletionSource<void>::SPtr>::SPtr & flushingTasks);

            void ProcessFlushedRecords(/* [in] */ LoggedRecords const & loggedRecords);

            bool ProcessFlushCompletion(
                /* [in] */ LoggedRecords const & flushedRecords,
                /* [in][out] */ KSharedArray<ktl::AwaitableCompletionSource<void>::SPtr> & flushedTasks,
                /* [out] */ KSharedArray<ktl::AwaitableCompletionSource<void>::SPtr>::SPtr & flushingTasks);

            // Invoked after the flush task completes a flush
            void FlushCompleted();
            // Invoked before the flush task issues a flush
            void FlushStarting();

            Utilities::OperationData::CSPtr WriteRecord(
                /* [in][out] */ LogRecordLib::LogRecord & record,
                /* [in] */ std::uint32_t bytesWritten);

            void UpdateWriteStats(
                /* [in] */ Common::Stopwatch watch,
                /* [in] */ std::uint32_t size);

            void UpdatePerfCounter(
                /* [in] */ PerfCounterName counterName,
                /* [in] */ std::int64_t value);
            
            void InitializeMovingAverageKArray();

            bool isDisposed_;

            //
            // Protects the flushing Notification tcs to enable the group commit code to wait on any pending flush before issuing a new group commit
            //
            mutable std::mutex flushNotificationLock_;
            ktl::AwaitableCompletionSource<void>::SPtr completedFlushNotificationTcs_;

            // If this tcs is NULL, it means there is a pending flush going on.
            // If it is assigned to "completedFlushNotificationTcs_" above, it means there is no flush in progress
            // If this tcs is neither of the above, then there is a waiter who requested to be notified while a flush was in progress
            ktl::AwaitableCompletionSource<void>::SPtr flushNotificationTcs_;

            //
            // Protects the flushing logic to ensure that there is a single flush issued to the underlying logger at any point in time
            //
            mutable std::mutex flushLock_;

            Common::atomic_long closedError_;
            Common::atomic_long loggingError_;

            bool isCallbackManagerReset_;

            std::int32_t const maxWriteCacheSizeInBytes_;
            Common::atomic_long bufferedRecordsBytes_;
            Common::atomic_long pendingFlushRecordsBytes_;
            std::uint64_t currentLogTailPosition_;
            std::int64_t currentLogTailPsn_;
            
            // Since this field is accessible outside and can be set by another thread, ensure it is thread safe
            Utilities::ThreadSafeSPtrCache<LogRecordLib::LogRecord> currentLogTailRecord_;

            LogRecordLib::PhysicalLogRecord::SPtr lastPhysicalRecord_;
        
            Data::Log::ILogicalLog::SPtr logicalLogStream_;
            PhysicalLogWriterCallbackManager::SPtr callbackManager_;

            //
            // Records that have been buffered via the InsertBufferedRecord but not flushed yet
            // 
            KSharedArray<LogRecordLib::LogRecord::SPtr>::SPtr bufferedRecords_;

            //
            // Records that are currently being flushed to the log
            // 
            KSharedArray<LogRecordLib::LogRecord::SPtr>::SPtr flushingRecords_;

            //
            // Records that have been buffered and then moved to this list since there is currently a pending flush
            // 
            KSharedArray<LogRecordLib::LogRecord::SPtr>::SPtr pendingFlushRecords_;

            //
            // Tasks that represent the pending calls to FlushAsync()
            // 
            KSharedArray<ktl::AwaitableCompletionSource<void>::SPtr>::SPtr pendingFlushTasks_;

            // a binary writer backed by a memory channel that is used during serialization of log records in the write code path
            Utilities::BinaryWriter recordWriter_;

            TxnReplicator::TRPerformanceCountersSPtr const perfCounters_;

            std::int64_t runningLatencySumMs_;
            std::int64_t writeSpeedBytesPerSecondSum_;
            KArray<std::int64_t> avgRunningLatencyMilliseconds_;
            KArray<std::int64_t> avgWriteSpeedBytesPerSecond_;

            TxnReplicator::IOMonitor::SPtr ioMonitor_;
            TxnReplicator::TRInternalSettingsSPtr const transactionalReplicatorConfig_;

            // Recalculate offsets between log records
            // Used during restore to ensure backwards compatiblity if additional fields are added
            bool const recomputeOffsets_;
        };
    }
}
