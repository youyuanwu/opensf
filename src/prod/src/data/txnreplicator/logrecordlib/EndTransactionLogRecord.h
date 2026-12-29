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
        // Represents a commit/abort transaction operation
        //
        class EndTransactionLogRecord final 
            : public TransactionLogRecord
        {
            K_FORCE_SHARED(EndTransactionLogRecord)

        public:

            //
            // Used during recovery
            //
            static EndTransactionLogRecord::SPtr Create(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog,
                KAllocator & allocator);

            static EndTransactionLogRecord::SPtr Create(
                TxnReplicator::TransactionBase & transaction,
                bool isCommitted,
                bool isThisReplicaTransaction,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog,
                KAllocator & allocator);

            virtual bool get_IsLatencySensitiveRecord() const override
            {
                return true;
            }

            virtual std::wstring ToString() const override;

            __declspec(property(get = get_IsCommitted)) bool IsCommitted;
            bool get_IsCommitted() const
            {
                return isCommitted_;
            }

            __declspec(property(get = get_IsThisReplicaTransaction)) bool IsThisReplicaTransaction;
            bool get_IsThisReplicaTransaction() const
            {
                return isThisReplicaTransaction_;
            }

            bool Test_Equals(LogRecord const & other) const override;

        private:
            static const std::uint32_t DiskSpaceUsed;
            static const std::uint32_t SizeOnWireIncrement;

            void Read(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead) override;

            void ReadLogical(
                Utilities::OperationData const & operationData,
                int & index) override;

            void Write(
                Utilities::BinaryWriter & binaryWriter,
                Utilities::OperationData & operationData,
                bool isPhysicalWrite,
                bool forceRecomputeOffsets) override;

            std::uint32_t GetSizeOnWire() const override;

            EndTransactionLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog);

            EndTransactionLogRecord(
                TxnReplicator::TransactionBase & transaction,
                bool isCommitted,
                bool isThisReplicaTransaction,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog);

            void UpdateApproximateDiskSize();

            void ReadPrivate(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead);

            bool const isThisReplicaTransaction_;
            bool isCommitted_;
            KBuffer::SPtr replicatedData_;
        };
    }
}
