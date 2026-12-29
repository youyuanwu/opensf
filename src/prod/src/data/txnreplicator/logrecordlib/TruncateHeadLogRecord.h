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
                IndexingLogRecord & logHeadRecord,
                std::int64_t lsn,
                PhysicalLogRecord * const lastLinkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                bool isStable,
                std::int64_t periodicTruncationTimeStamp,
                KAllocator & allocator);

            static TruncateHeadLogRecord::SPtr Create(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                IndexingLogRecord & invalidIndexingLogRecord,
                KAllocator & allocator);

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

            TruncateHeadLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                IndexingLogRecord & invalidIndexingLogRecord);

            TruncateHeadLogRecord(
                IndexingLogRecord & logHeadRecord,
                std::int64_t lsn,
                PhysicalLogRecord * const lastLinkedPhysicalRecord,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                bool isStable,
                std::int64_t periodicTruncationTimeStamp);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            bool isStable_;
            std::int64_t periodicTruncationTimeTicks_;

            // The state is not persisted
            TruncationState::Enum truncationState_;
        };
    }
}
