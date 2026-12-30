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
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ TransactionLogRecord & invalidTransactionLog,
                /* [in] */ KAllocator & allocator);

            static EndTransactionLogRecord::SPtr Create(
                /* [in] */ TxnReplicator::TransactionBase & transaction,
                /* [in] */ bool isCommitted,
                /* [in] */ bool isThisReplicaTransaction,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ TransactionLogRecord & invalidTransactionLog,
                /* [in] */ KAllocator & allocator);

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

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        private:
            static const std::uint32_t DiskSpaceUsed;
            static const std::uint32_t SizeOnWireIncrement;

            void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            void ReadLogical(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in][out] */ int & index) override;

            void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

            std::uint32_t GetSizeOnWire() const override;

            EndTransactionLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ TransactionLogRecord & invalidTransactionLog);

            EndTransactionLogRecord(
                /* [in] */ TxnReplicator::TransactionBase & transaction,
                /* [in] */ bool isCommitted,
                /* [in] */ bool isThisReplicaTransaction,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ TransactionLogRecord & invalidTransactionLog);

            void UpdateApproximateDiskSize();

            void ReadPrivate(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead);

            bool const isThisReplicaTransaction_;
            bool isCommitted_;
            KBuffer::SPtr replicatedData_;
        };
    }
}
