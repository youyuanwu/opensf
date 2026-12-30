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
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ InformationEvent::Enum informationEvent,
                /* [in] */ KAllocator & allocator);

            static InformationLogRecord::SPtr Create(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            virtual std::wstring ToString() const override;

            _declspec(property(get = get_InformationEvent)) InformationEvent::Enum InformationEvent;
            InformationEvent::Enum get_InformationEvent() const
            {
                return informationEvent_;
            }

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        protected:

            virtual void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            virtual void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

        private:

            InformationLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            InformationLogRecord(
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ InformationEvent::Enum informationEvent);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            InformationEvent::Enum informationEvent_;
        };
    }
}
