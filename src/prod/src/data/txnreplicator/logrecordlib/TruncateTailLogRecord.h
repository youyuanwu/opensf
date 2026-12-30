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
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            static TruncateTailLogRecord::SPtr Create(
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & linkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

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

            TruncateTailLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            TruncateTailLogRecord(
                /* [in] */ std::int64_t LSN,
                /* [in] */ PhysicalLogRecord & lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();
        };
    }
}
