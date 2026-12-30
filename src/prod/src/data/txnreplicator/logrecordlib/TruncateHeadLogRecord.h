// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LogRecordLib
    {
        class TruncateHeadLogRecord final 
            : public LogHeadRecord
        {
            K_FORCE_SHARED(TruncateHeadLogRecord)

        public:
            static TruncateHeadLogRecord::SPtr Create(
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ bool isStable,
                /* [in] */ std::int64_t periodicTruncationTimeStamp,
                /* [in] */ KAllocator & allocator);

            static TruncateHeadLogRecord::SPtr Create(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ IndexingLogRecord & invalidIndexingLogRecord,
                /* [in] */ KAllocator & allocator);

            virtual std::wstring ToString() const override;

            __declspec(property(get = get_isStable)) bool IsStable;
            bool get_isStable() const
            {
                return isStable_;
            }

            __declspec(property(get = get_TruncationState, put = set_TruncationState)) TruncationState::Enum TruncationState;
            TruncationState::Enum & get_TruncationState()
            {
                return truncationState_;
            }
            void set_TruncationState(TruncationState::Enum value)
            {
                ASSERT_IFNOT(
                    truncationState_ < value, 
                    "Invalid truncation state transition: {0} to {1}", truncationState_, value);

                truncationState_ = value;
            }

            __declspec(property(get = get_PeriodicTruncationTimeStamp)) std::int64_t PeriodicTruncationTimeStampTicks;
            std::int64_t get_PeriodicTruncationTimeStamp()
            {
                return periodicTruncationTimeTicks_;
            }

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

            TruncateHeadLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ IndexingLogRecord & invalidIndexingLogRecord);

            TruncateHeadLogRecord(
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ bool isStable,
                /* [in] */ std::int64_t periodicTruncationTimeStamp);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            bool isStable_;
            std::int64_t periodicTruncationTimeTicks_;

            // The state is not persisted
            TruncationState::Enum truncationState_;
        };
    }
}
