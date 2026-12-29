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
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                IndexingLogRecord & invalidIndexLogRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                BeginCheckpointLogRecord & invalidBeginCheckpointLog,
                KAllocator & allocator);

            static EndCheckpointLogRecord::SPtr Create(
                BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                IndexingLogRecord & logHeadRecord,
                std::int64_t lsn,
                PhysicalLogRecord * const linkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            static EndCheckpointLogRecord::SPtr CreateOneEndCheckpointLogRecord(
                BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                IndexingLogRecord & logHeadRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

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
                std::int64_t newHeadpsn,
                InvalidLogRecords & invalidLogRecords) override;

            bool Test_Equals(LogRecord const & other) const override;

        protected:

            void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead) override;

            void Write(
                Utilities::BinaryWriter & binaryWriter,
                Utilities::OperationData & operationData,
                bool isPhysicalWrite,
                bool forceRecomputeOffsets) override;

        private:

            EndCheckpointLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                IndexingLogRecord & invalidIndexLogRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                BeginCheckpointLogRecord & invalidBeginCheckpointLog);

            EndCheckpointLogRecord(
                BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                IndexingLogRecord & logHeadRecord,
                std::int64_t lsn,
                PhysicalLogRecord * const linkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            EndCheckpointLogRecord(
                BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
                IndexingLogRecord & logHeadRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            std::int64_t lastStableLsn_;
            std::uint64_t lastCompletedBeginCheckpointRecordOffset_;

            // The following fields are not persisted
            BeginCheckpointLogRecord::SPtr lastCompletedBeginCheckpointRecord_;
        };
    }
}
