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
        // Represents an Information Log Record
        // 
        class InformationLogRecord final 
            : public PhysicalLogRecord
        {
            friend class InvalidLogRecords;

            K_FORCE_SHARED(InformationLogRecord)

        public:

            static InformationLogRecord::SPtr Create(
                std::int64_t lsn,
                PhysicalLogRecord * const linkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                InformationEvent::Enum informationEvent,
                KAllocator & allocator);

            static InformationLogRecord::SPtr Create(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                KAllocator & allocator);

            virtual std::wstring ToString() const override;

            _declspec(property(get = get_InformationEvent)) InformationEvent::Enum InformationEvent;
            InformationEvent::Enum get_InformationEvent() const
            {
                return informationEvent_;
            }

            bool Test_Equals(LogRecord const & other) const override;

        protected:

            virtual void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead) override;

            virtual void Write(
                Utilities::BinaryWriter & binaryWriter,
                Utilities::OperationData & operationData,
                bool isPhysicalWrite,
                bool forceRecomputeOffsets) override;

        private:

            InformationLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            InformationLogRecord(
                std::int64_t lsn,
                PhysicalLogRecord * const linkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                InformationEvent::Enum informationEvent);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            InformationEvent::Enum informationEvent_;
        };
    }
}
