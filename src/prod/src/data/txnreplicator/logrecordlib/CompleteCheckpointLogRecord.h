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
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ IndexingLogRecord & invalidIndexingLogRecord,
                /* [in] */ KAllocator & allocator);

            static CompleteCheckPointLogRecord::SPtr Create(
                /* [in] */ std::int64_t lsn,
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            virtual std::wstring ToString() const override;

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

            CompleteCheckPointLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ IndexingLogRecord & invalidIndexingLogRecord);

            CompleteCheckPointLogRecord(
                /* [in] */ std::int64_t lsn,
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();
        };
    }
}
