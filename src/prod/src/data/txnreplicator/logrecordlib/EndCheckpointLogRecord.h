// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class EndCheckpointLogRecord final 
            : public LogHeadRecord
        {
            K_FORCE_SHARED(EndCheckpointLogRecord)

        public:

            //
            // Used during recovery
            //
            static EndCheckpointLogRecord::SPtr Create(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ IndexingLogRecord & invalidIndexLogRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BeginCheckpointLogRecord & invalidBeginCheckpointLog,
                /* [in] */ KAllocator & allocator);

            static EndCheckpointLogRecord::SPtr Create(
                /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            static EndCheckpointLogRecord::SPtr CreateOneEndCheckpointLogRecord(
                /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            virtual std::wstring ToString() const override;

            __declspec(property(get = get_LastCompletedBeginCheckpointRecord, put = set_LastCompletedBeginCheckpointRecord)) BeginCheckpointLogRecord::SPtr LastCompletedBeginCheckpointRecord;
            BeginCheckpointLogRecord::SPtr get_LastCompletedBeginCheckpointRecord() const
            {
                return lastCompletedBeginCheckpointRecord_;
            }
            void set_LastCompletedBeginCheckpointRecord(BeginCheckpointLogRecord & value)
            {
                lastCompletedBeginCheckpointRecord_ = &value;
            }

            __declspec(property(get = get_LastStableLsn)) std::int64_t LastStableLsn;
            std::int64_t get_LastStableLsn() const
            {
                return lastStableLsn_;
            }

            __declspec(property(get = get_LastCompletedBeginCheckpointRecordOffset)) std::uint64_t LastCompletedBeginCheckpointRecordOffset;
            std::uint64_t get_LastCompletedBeginCheckpointRecordOffset() const
            {
                return lastCompletedBeginCheckpointRecordOffset_;
            }

            bool FreePreviousLinksLowerThanPsn(
                /* [in] */ std::int64_t newHeadpsn,
                /* [in] */ InvalidLogRecords & invalidLogRecords) override;

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        protected:

            void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

        private:

            EndCheckpointLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ IndexingLogRecord & invalidIndexLogRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ BeginCheckpointLogRecord & invalidBeginCheckpointLog);

            EndCheckpointLogRecord(
                /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            EndCheckpointLogRecord(
                /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            std::int64_t lastStableLsn_;
            std::uint64_t lastCompletedBeginCheckpointRecordOffset_;

            // The following fields are not persisted
            BeginCheckpointLogRecord::SPtr lastCompletedBeginCheckpointRecord_;
        };
    }
}
