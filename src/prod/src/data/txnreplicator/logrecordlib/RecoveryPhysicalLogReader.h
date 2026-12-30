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
                /* [in] */ ILogManagerReadOnly & logManager,
                /* [in] */ KAllocator & allocator);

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

             ktl::Awaitable<LogRecord::SPtr> GetLastCompletedBeginCheckpointRecord(/* [in] */ LogRecord & record);
             
             ktl::Awaitable<BeginCheckpointLogRecord::SPtr> GetLastCompletedBeginCheckpointRecord(/* [in][out] */ EndCheckpointLogRecord & record);

             ktl::Awaitable<PhysicalLogRecord::SPtr> GetLinkedPhysicalRecord(/* [in] */ PhysicalLogRecord & record);

             std::uint64_t GetNextLogRecordPosition(/* [in] */ std::uint64_t recordPosition);

             ktl::Awaitable<LogRecord::SPtr> GetNextLogRecord(/* [in] */ std::uint64_t recordPosition);

             ktl::Awaitable<LogRecord::SPtr> GetPreviousLogRecord(/* [in] */ std::uint64_t recordPosition);

             ktl::Awaitable<void> IndexPhysicalRecords(/* [in] */ PhysicalLogRecord::SPtr & physicalRecord);

             ktl::Awaitable<PhysicalLogRecord::SPtr> GetPreviousPhysicalRecord(/* [in] */ LogRecord & record);

             void MoveStartingRecordPosition(
                 /* [in] */ std::int64_t startingLsn,
                 /* [in] */ std::uint64_t newStartingRecordPosition);

             ktl::Awaitable<LogRecord::SPtr> SeekToLastRecord();

			 ktl::Awaitable<LogRecord::SPtr> SeekToFirstRecord(/* [in] */ std::uint64_t );

        private:

            RecoveryPhysicalLogReader(/* [in] */ ILogManagerReadOnly & logManager);

            ktl::Task DisposeReadStream();

            Data::Log::ILogicalLogReadStream::SPtr const readStream_;
            LogRecord::SPtr startingRecord_;
            LogRecord::SPtr endingRecord_;

            InvalidLogRecords::SPtr invalidLogRecords_;
        };
    }
}
