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
        // The only log record type that can be the head of the log
        //
        class IndexingLogRecord final 
            : public PhysicalLogRecord
        {
            friend class InvalidLogRecords;

            K_FORCE_SHARED(IndexingLogRecord)

        public:

            static IndexingLogRecord::SPtr Create(
                /* [in] */ TxnReplicator::Epoch const & currentEpoch,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalRecord,
                /* [in] */ KAllocator & allocator);
            
            //
            // Used during recovery
            //
            static IndexingLogRecord::SPtr Create(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            //
            // Used when creating a new log by the logmanager
            //
            static IndexingLogRecord::SPtr CreateZeroIndexingLogRecord(
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ KAllocator & allocator);

            _declspec(property(get = get_CurrentEpoch)) TxnReplicator::Epoch & CurrentEpoch;
            TxnReplicator::Epoch const & get_CurrentEpoch() const
            {
                return recordEpoch_;
            }
            
            //
            // Invoked when this indexing record is chosen as the new head 
            // Returns the number of physical links we jumped ahead to free previous backward references and how many actually free'd links older than the head
            //
            // This also implies we cannot have backward references from logical records to other records
            // If this requirement comes up, we must be able to nagivate through the logical records 1 by 1 to free the links
            //
            void OnTruncateHead(
                /* [in] */ InvalidLogRecords & invalidLogRecords,
                /* [out] */ std::uint32_t & freeLinkCallCount,
                /* [out] */ std::uint32_t & freeLinkCallTrueCount);

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

            virtual std::wstring ToString() const override;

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

            IndexingLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            IndexingLogRecord(
                /* [in] */ TxnReplicator::Epoch const & currentEpoch,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            TxnReplicator::Epoch recordEpoch_;
        };
    }
}
