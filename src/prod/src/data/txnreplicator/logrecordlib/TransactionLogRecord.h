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
        // A base class for all transaction records: BeginTx, EndTx and Operation
        //
        class TransactionLogRecord
            : public LogicalLogRecord
            , public KWeakRefType<TransactionLogRecord>
        {
            friend class InvalidLogRecords;

            K_FORCE_SHARED_WITH_INHERITANCE(TransactionLogRecord)

        public:

            virtual std::wstring ToString() const override;

            __declspec(property(get = get_IsEnlistedTransaction, put = set_IsEnlistedTransaction)) bool IsEnlistedTransaction;
            bool get_IsEnlistedTransaction() const
            {
                return isEnlistedTransaction_;
            }

            void set_IsEnlistedTransaction(bool value)
            {
                isEnlistedTransaction_ = value;
            }

            __declspec(property(get = get_childTransactionRecord, put = set_childTransactionRecord)) TransactionLogRecord::SPtr ChildTransactionRecord;
            TransactionLogRecord::SPtr get_childTransactionRecord() const
            {
                TransactionLogRecord::SPtr strongRef = childTransactionRecord_->TryGetTarget();
                return strongRef;
            }

            void set_childTransactionRecord(TransactionLogRecord & value)
            {
                childTransactionRecord_ = value.GetWeakRef();
            }

            __declspec(property(get = get_parentTransactionRecord, put = set_parentTransactionRecord)) TransactionLogRecord::SPtr ParentTransactionRecord;
            TransactionLogRecord::SPtr get_parentTransactionRecord() const
            {
                return parentTransactionRecord_;
            }

            void set_parentTransactionRecord(TransactionLogRecord * const value)
            {
                parentTransactionRecord_ = value;
            }

            __declspec(property(get = get_parentTransactionRecordOffset)) std::uint64_t ParentTransactionRecordOffset;
            std::uint64_t get_parentTransactionRecordOffset() const
            {
                return parentTransactionRecordOffset_;
            }

            __declspec(property(get = get_TransactionBase)) TxnReplicator::TransactionBase & BaseTransaction;
            TxnReplicator::TransactionBase & get_TransactionBase() const
            {
                return *transactionBase_;
            }

            std::int64_t get_TransactionId() const
            {
                return transactionBase_->get_TransactionId();
            }

            bool Test_Equals(LogRecord const & other) const override;

        protected:

            static std::uint32_t CalculateDiskWriteSize(Utilities::OperationData const * const data);
            static std::uint32_t CalculateWireSize(Utilities::OperationData const * const data);

            TransactionLogRecord(
                LogRecordType::Enum recordType,
                std::uint64_t recordPosition,
                std::int64_t lsn,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog);

            TransactionLogRecord(
                LogRecordType::Enum recordType,
                TxnReplicator::TransactionBase & transactionBase,
                PhysicalLogRecord & invalidPhysicalLogRecord,
                TransactionLogRecord & invalidTransactionLog,
                TransactionLogRecord * parentTransactionRecord);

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

            virtual std::uint32_t GetSizeOnWire() const override;

            TxnReplicator::TransactionBase::SPtr transactionBase_;
            TransactionLogRecord::SPtr parentTransactionRecord_;

        private:

            void ReadPrivate(
                Utilities::BinaryReader & binaryReader,
                bool isPhysicalRead);

            void FreeParentChainProactively();

            static const std::uint32_t DiskSpaceUsed;
            static const std::uint32_t SizeOnWireIncrement;

            void UpdateApproximateDiskSize();

            bool isEnlistedTransaction_;

            // Forward references are always Weak Ref's to avoid circular chains
            KWeakRef<TransactionLogRecord>::SPtr childTransactionRecord_;
            std::uint64_t parentTransactionRecordOffset_;

            KBuffer::SPtr replicatedData_;
        };
    }
}
