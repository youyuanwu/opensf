// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class TruncateTailLogRecord final 
            : public PhysicalLogRecord
        {
            K_FORCE_SHARED(TruncateTailLogRecord)

        public:
            static TruncateTailLogRecord::SPtr Create(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            static TruncateTailLogRecord::SPtr Create(
                std::int64_t lsn,
                PhysicalLogRecord & linkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            bool Test_Equals(LogRecord const & other) const override;

            virtual std::wstring ToString() const override;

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

            TruncateTailLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            TruncateTailLogRecord(
                std::int64_t LSN,
                PhysicalLogRecord & lastLinkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();
        };
    }
}
