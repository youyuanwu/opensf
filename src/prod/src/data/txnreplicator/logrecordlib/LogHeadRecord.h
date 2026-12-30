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
        // This log record type has an index back into the current head of the log
        // It is an abstract type and has valid derived objects
        //
        class LogHeadRecord
            : public PhysicalLogRecord
        {
            K_FORCE_SHARED_WITH_INHERITANCE(LogHeadRecord)            

        public:

            _declspec(property(get = get_indexingLogRecord, put = set_indexingLogRecord)) IndexingLogRecord::SPtr HeadRecord;
            IndexingLogRecord::SPtr get_indexingLogRecord() const
            {
                return logHeadRecord_;
            }
            void set_indexingLogRecord(/* [in] */ IndexingLogRecord & head)
            {
                logHeadRecord_ = &head;
            }

            _declspec(property(get = get_currentLogHeadEpoch)) TxnReplicator::Epoch & LogHeadEpoch;
            TxnReplicator::Epoch const & get_currentLogHeadEpoch() const
            {
                return logHeadEpoch_;
            }

            _declspec(property(get = get_currentLogHeadLsn)) std::int64_t LogHeadLsn;
            std::int64_t get_currentLogHeadLsn() const
            {
                return logHeadLsn_;
            }

            _declspec(property(get = get_currentLogHeadPsn)) std::int64_t LogHeadPsn;
            std::int64_t get_currentLogHeadPsn() const
            {
                return logHeadPsn_;
            }

            __declspec(property(get = get_currentLogHeadRecordOffset)) std::uint64_t LogHeadRecordOffset;
            std::uint64_t get_currentLogHeadRecordOffset() const
            {
                return logHeadRecordOffset_;
            }

            __declspec(property(get = get_currentLogHeadRecordPosition)) std::uint64_t LogHeadRecordPosition;
            std::uint64_t get_currentLogHeadRecordPosition() const
            {
                return RecordPosition - logHeadRecordOffset_;
            }

            virtual bool FreePreviousLinksLowerThanPsn(
                /* [in] */ std::int64_t newHeadPsn,
                /* [in] */ InvalidLogRecords & invalidLogRecords) override;

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        protected:

            // 
            // Used during recovery
            //
            LogHeadRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ IndexingLogRecord & invalidIndexingLogRecord);

            LogHeadRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ IndexingLogRecord & logHeadRecord,
                /* [in] */ std::int64_t lsn,
                /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord);

            void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

        private:

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            std::int64_t logHeadLsn_;
            std::int64_t logHeadPsn_;
            std::uint64_t logHeadRecordOffset_;
            TxnReplicator::Epoch logHeadEpoch_;

            // The following fields are not persisted
            IndexingLogRecord::SPtr logHeadRecord_;
        };
    }
}
