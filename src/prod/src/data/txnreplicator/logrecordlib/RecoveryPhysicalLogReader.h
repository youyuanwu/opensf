// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        //
        // Implementation of the IPhysicalLogReader interface, which is specifically used during recovery
        //
        class RecoveryPhysicalLogReader final 
            : public PhysicalLogReader
        {
            K_FORCE_SHARED(RecoveryPhysicalLogReader)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:

             static RecoveryPhysicalLogReader::SPtr Create(
                ILogManagerReadOnly & logManager,
                KAllocator & allocator);

             __declspec(property(get = get_StartingRecord, put = set_StartingRecord)) LogRecord::SPtr StartingRecord;
             LogRecord::SPtr get_StartingRecord() const
             {
                 ASSERT_IFNOT(!LogRecord::IsInvalid(startingRecord_.RawPtr()), "Invalid starting log record in getter");

                 return startingRecord_;
             }
             void set_StartingRecord(LogRecord & value)
             {
                 ASSERT_IFNOT(LogRecord::IsInvalid(startingRecord_.RawPtr()), "Unexpected valid starting log record in setter");

                 startingRecord_ = &value;
             }

             __declspec(property(get = get_ReadStream)) Data::Log::ILogicalLogReadStream::SPtr ReadStream;
             Data::Log::ILogicalLogReadStream::SPtr get_ReadStream() const
             {
                 return readStream_;
             }

             void Dispose() override;

             ktl::Awaitable<LogRecord::SPtr> GetLastCompletedBeginCheckpointRecord(LogRecord & record);
             
             ktl::Awaitable<BeginCheckpointLogRecord::SPtr> GetLastCompletedBeginCheckpointRecord(EndCheckpointLogRecord & record);

             ktl::Awaitable<PhysicalLogRecord::SPtr> GetLinkedPhysicalRecord(PhysicalLogRecord & record);

             std::uint64_t GetNextLogRecordPosition(std::uint64_t recordPosition);

             ktl::Awaitable<LogRecord::SPtr> GetNextLogRecord(std::uint64_t recordPosition);

             ktl::Awaitable<LogRecord::SPtr> GetPreviousLogRecord(std::uint64_t recordPosition);

             ktl::Awaitable<void> IndexPhysicalRecords(PhysicalLogRecord::SPtr & physicalRecord);

             ktl::Awaitable<PhysicalLogRecord::SPtr> GetPreviousPhysicalRecord(LogRecord & record);

             void MoveStartingRecordPosition(
                 std::int64_t startingLsn,
                 std::uint64_t newStartingRecordPosition);

             ktl::Awaitable<LogRecord::SPtr> SeekToLastRecord();

			 ktl::Awaitable<LogRecord::SPtr> SeekToFirstRecord(std::uint64_t );

        private:

            RecoveryPhysicalLogReader(ILogManagerReadOnly & logManager);

            ktl::Task DisposeReadStream();

            Data::Log::ILogicalLogReadStream::SPtr const readStream_;
            LogRecord::SPtr startingRecord_;
            LogRecord::SPtr endingRecord_;

            InvalidLogRecords::SPtr invalidLogRecords_;
        };
    }
}
