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
        // Represents a group commit operation. Also generated when a user explicitly requests a barrier (E.g BackupManager)
        //
        class BarrierLogRecord final 
            : public LogicalLogRecord
        {
            K_FORCE_SHARED(BarrierLogRecord)

        public:

            //
            // Used during recovery
            //
            static BarrierLogRecord::SPtr Create(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            static BarrierLogRecord::SPtr Create(
                /* [in] */ std::int64_t lastStableLsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            //
            // Used during initialization of a brand new log by the logmanager
            //
            static BarrierLogRecord::SPtr CreateOneBarrierRecord(
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            virtual std::wstring ToString() const override;
            
            // 
            // Stable Lsn represents the sequence number upto which there is write quorum at the point of replicating this record
            //
            __declspec(property(get = get_LastStableLsn)) std::int64_t LastStableLsn;
            std::int64_t get_LastStableLsn() const
            {
                return lastStableLsn_;
            }

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        protected:

            //
            // Read LogRecord.h base member for more info
            //
            void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            //
            // Read LogRecord.h base member for more info
            //
            void ReadLogical(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in][out] */ int & index) override;

            //
            // Read LogRecord.h base member for more info
            //
            void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

            //
            // Read LogRecord.h base member for more info
            //
            std::uint32_t GetSizeOnWire() const override;

        private:

            BarrierLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            BarrierLogRecord(
                /* [in] */ std::int64_t lastStableLsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            BarrierLogRecord(
                /* [in] */ std::int64_t lsn,
                /* [in] */ std::int64_t lastStableLsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            void ReadPrivate(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead);

            static const std::uint32_t DiskSpaceUsed;
            static const std::uint32_t SizeOnWireIncrement;

            void UpdateApproximateDiskSize();

            std::int64_t lastStableLsn_;

            KBuffer::SPtr replicatedData_;
        };
    }
}
