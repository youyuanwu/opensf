// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class CompleteCheckPointLogRecord final 
            : public LogHeadRecord
        {
            K_FORCE_SHARED(CompleteCheckPointLogRecord)

        public:
            
            //
            // Used during recovery
            //
            static CompleteCheckPointLogRecord::SPtr Create(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                IndexingLogRecord & invalidIndexingLogRecord,
                KAllocator & allocator);

            static CompleteCheckPointLogRecord::SPtr Create(
                std::int64_t lsn,
                IndexingLogRecord & logHeadRecord,
                PhysicalLogRecord * const lastLinkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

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

            CompleteCheckPointLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                IndexingLogRecord & invalidIndexingLogRecord);

            CompleteCheckPointLogRecord(
                std::int64_t lsn,
                IndexingLogRecord & logHeadRecord,
                PhysicalLogRecord * const lastLinkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();
        };
    }
}
