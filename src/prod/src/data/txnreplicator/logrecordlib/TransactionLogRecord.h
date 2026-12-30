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

            void set_IsEnlistedTransaction(/* [in] */ bool value)
            {
                isEnlistedTransaction_ = value;
            }

            __declspec(property(get = get_childTransactionRecord, put = set_childTransactionRecord)) TransactionLogRecord::SPtr ChildTransactionRecord;
            TransactionLogRecord::SPtr get_childTransactionRecord() const
            {
                TransactionLogRecord::SPtr strongRef = childTransactionRecord_->TryGetTarget();
                return strongRef;
            }

            void set_childTransactionRecord(/* [in] */ TransactionLogRecord & value)
            {
                childTransactionRecord_ = value.GetWeakRef();
            }

            __declspec(property(get = get_parentTransactionRecord, put = set_parentTransactionRecord)) TransactionLogRecord::SPtr ParentTransactionRecord;
            TransactionLogRecord::SPtr get_parentTransactionRecord() const
            {
                return parentTransactionRecord_;
            }

            void set_parentTransactionRecord(/* [in][optional] */ TransactionLogRecord * const value)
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

            bool Test_Equals(/* [in] */ LogRecord const & other) const override;

        protected:

            static std::uint32_t CalculateDiskWriteSize(/* [in][optional] */ Utilities::OperationData const * const data);
            static std::uint32_t CalculateWireSize(/* [in][optional] */ Utilities::OperationData const * const data);

            TransactionLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ std::uint64_t recordPosition,
                /* [in] */ std::int64_t lsn,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ TransactionLogRecord & invalidTransactionLog);

            TransactionLogRecord(
                /* [in] */ LogRecordType::Enum recordType,
                /* [in] */ TxnReplicator::TransactionBase & transactionBase,
                /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
                /* [in] */ TransactionLogRecord & invalidTransactionLog,
                /* [in][optional] */ TransactionLogRecord * parentTransactionRecord);

            virtual void Read(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead) override;

            virtual void ReadLogical(
                /* [in] */ Utilities::OperationData const & operationData,
                /* [in][out] */ int & index) override;

            virtual void Write(
                /* [in] */ Utilities::BinaryWriter & binaryWriter,
                /* [in][out] */ Utilities::OperationData & operationData,
                /* [in] */ bool isPhysicalWrite,
                /* [in] */ bool forceRecomputeOffsets) override;

            virtual std::uint32_t GetSizeOnWire() const override;

            TxnReplicator::TransactionBase::SPtr transactionBase_;
            TransactionLogRecord::SPtr parentTransactionRecord_;

        private:

            void ReadPrivate(
                /* [in] */ Utilities::BinaryReader & binaryReader,
                /* [in] */ bool isPhysicalRead);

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
