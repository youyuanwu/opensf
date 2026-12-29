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
        // Represents a Begin Transaction Operation log record. It is only applicable for transactions (And not atomic/atomic-redo operations)
        // This log record is created on the first operation of a transaction.
        // If the transaction consists of only 1 operation (followed by a commit), the field "IsSingleOperationTransaction" represents if this is a committed tx.
        //
        class BeginTransactionOperationLogRecord final 
            : public TransactionLogRecord
        {
            friend class InvalidLogRecords;

            K_FORCE_SHARED(BeginTransactionOperationLogRecord)

        public:

            //
            // Used during recovery
            //
            static BeginTransactionOperationLogRecord::SPtr Create(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog,
                KAllocator & allocator);

            static BeginTransactionOperationLogRecord::SPtr Create(
                TxnReplicator::TransactionBase & transactionBase,
                bool isSingleOperationTransaction,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog,
                KAllocator & allocator);

            virtual bool get_IsLatencySensitiveRecord() const override
            {
                return isSingleOperationTransaction_;
            }

            virtual std::wstring ToString() const override;

            //
            // Returns TRUE If the transaction consists of only 1 operation (followed by a commit)
            //
            __declspec(property(get = get_IsSingleOperationTransaction)) bool IsSingleOperationTransaction;
            bool get_IsSingleOperationTransaction() const
            {
                return isSingleOperationTransaction_;
            }

            __declspec(property(put = set_OperationContext)) TxnReplicator::OperationContext::CSPtr OperationContextValue;
            void set_OperationContext(TxnReplicator::OperationContext const & value)
            {
                operationContext_ = &value;
            }

            __declspec(property(get = get_RecordEpoch, put = set_RecordEpoch)) TxnReplicator::Epoch & RecordEpoch;
            TxnReplicator::Epoch const & get_RecordEpoch() const
            {
                return recordEpoch_;
            }

            void set_RecordEpoch(TxnReplicator::Epoch const & value)
            {
                recordEpoch_ = value;
            }

            __declspec(property(get = get_Metadata, put = set_MetaData)) Utilities::OperationData::CSPtr Metadata;
            Utilities::OperationData::CSPtr get_Metadata() const
            {
                return metaData_;
            }
            void set_MetaData(Utilities::OperationData const & value)
            {
                metaData_ = &value;
            }

            __declspec(property(get = get_Undo)) Utilities::OperationData::CSPtr Undo;
            Utilities::OperationData::CSPtr get_Undo() const
            {
                return undo_;
            }

            __declspec(property(get = get_Redo)) Utilities::OperationData::CSPtr Redo;
            Utilities::OperationData::CSPtr get_Redo() const
            {
                return redo_;
            }

            TxnReplicator::OperationContext::CSPtr ResetOperationContext();

            bool Test_Equals(LogRecord const & other) const override;

        private:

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

            BeginTransactionOperationLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog);

            BeginTransactionOperationLogRecord(
                TxnReplicator::TransactionBase & transactionBase,
                bool isSingleOperationTransaction,
                Utilities::OperationData const * const metaData,
                Utilities::OperationData const * const undo,
                Utilities::OperationData const * const redo,
                TxnReplicator::OperationContext const * const operationContext,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog);

            static const std::uint32_t DiskSpaceUsed;

            void UpdateApproximateDiskSize();

            bool isSingleOperationTransaction_;
            Utilities::OperationData::CSPtr metaData_;
            Utilities::OperationData::CSPtr undo_;
            Utilities::OperationData::CSPtr redo_;
            TxnReplicator::OperationContext::CSPtr operationContext_;
            TxnReplicator::Epoch recordEpoch_;
            Utilities::OperationData::SPtr replicatedData_;
        };
    }
}
