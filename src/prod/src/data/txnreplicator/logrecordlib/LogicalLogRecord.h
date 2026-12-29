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
        // Represents a logical record that is replicated (With the exception that UpdateEpoch is a logical log record that is not replicated)
        //
        class LogicalLogRecord 
            : public LogRecord
        {
            friend class InvalidLogRecords;

            K_FORCE_SHARED_WITH_INHERITANCE(LogicalLogRecord)

        public:

            //
            // Returns true if the record can be throttled or not
            // Some records like commit records are never throttled
            // 
            static bool IsAllowedToThrottle(LogicalLogRecord const & logicalRecord);

            virtual std::wstring ToString() const override;

            __declspec(property(get = get_IsReplicated)) bool IsReplicated;
            bool get_IsReplicated()
            {
                ASSERT_IF(
                    replicationTask_ == nullptr,
                    "Cannot check for replicated flag before starting replication");

                return replicationTask_->IsCompleted;
            }

            __declspec(property(get = get_ReplicationResult)) ktl::StatusCode ReplicationResult;
            ktl::StatusCode get_ReplicationResult()
            {
                ASSERT_IF(
                    replicationTask_ == nullptr,
                    "Cannot check for replication result before starting replication");

                return replicationTask_->CompletionCode;
            }

            __declspec(property(get = get_IsLatencySensitiveRecord)) bool IsLatencySensitiveRecord;
            virtual bool get_IsLatencySensitiveRecord() const
            {
                return false;
            }

            Utilities::OperationData::CSPtr SerializeLogicalData();

            void ReleaseSerializedLogicalDataBuffers();

            // 
            // Used to avoid dynamic cast and fast casting
            //
            LogicalLogRecord * AsLogicalLogRecord() override
            {
                return this;
            }

            // 
            // Used to avoid dynamic cast and fast casting
            //
            PhysicalLogRecord * AsPhysicalLogRecord() override
            {
                return nullptr;
            }

            void SetReplicationTask(TxnReplicator::CompletionTask::SPtr && replicationTask)
            {
                replicationTask_ = std::move(replicationTask);
            }

            ktl::Awaitable<ktl::StatusCode> AwaitReplication();

            bool Test_Equals(LogRecord const & other) const override;

        protected:

            LogicalLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            LogicalLogRecord(
                LogRecordType::Enum recordType,
                PhysicalLogRecord & invalidPhysicalLogRecord);

            virtual void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead) override;

            virtual void ReadLogical(
                Utilities::OperationData const & operationData,
                int & index) override;

            virtual void Write(
                Utilities::BinaryWriter & binaryWriter,
                Utilities::OperationData & operationData,
                bool isPhysicalWrite,
                bool forceRecomputeOffsets) override;

            virtual std::uint32_t GetSizeOnWire() const;

        private:

            void ReadPrivate(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead);

            static const std::uint32_t DiskSpaceUsed;
            static const std::uint32_t SizeOnWire;

            void UpdateApproximateDiskSize();

            TxnReplicator::CompletionTask::SPtr replicationTask_;
            KBuffer::SPtr replicatedData_; // buffers the replicated data that can also be used during the log write and avoids 2 serializations
            Utilities::BinaryWriter replicatedDataBinaryWriter_; // binary writer with the memory backing the replicated data
        };
    }
}
