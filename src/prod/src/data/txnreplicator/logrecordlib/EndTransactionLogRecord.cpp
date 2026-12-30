// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "RecordTypes.h"

import std;
import opensf.common.tracing;

using std::wstring;

using namespace ktl;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;
using namespace Data::Utilities;

const std::uint32_t EndTransactionLogRecord::DiskSpaceUsed = sizeof(bool) + sizeof(std::int32_t);
const std::uint32_t EndTransactionLogRecord::SizeOnWireIncrement = sizeof(std::int32_t) + sizeof(bool);

EndTransactionLogRecord::EndTransactionLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : TransactionLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord, invalidTransactionLog)
    , isCommitted_(false)
    , isThisReplicaTransaction_(false)
{
    ASSERT_IFNOT(recordType == LogRecordType::Enum::EndTransaction, "Expected end xact record type, actual: {0}", recordType);
}

EndTransactionLogRecord::EndTransactionLogRecord(
    /* [in] */ TransactionBase & transaction,
    /* [in] */ bool isCommitted,
    /* [in] */ bool isThisReplicaTransaction,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : TransactionLogRecord(LogRecordType::EndTransaction, transaction, invalidPhysicalLogRecord, invalidTransactionLog, &invalidTransactionLog)
    , isCommitted_(isCommitted)
    , isThisReplicaTransaction_(isThisReplicaTransaction)
{
    UpdateApproximateDiskSize();
}

EndTransactionLogRecord::~EndTransactionLogRecord()
{
}

EndTransactionLogRecord::SPtr EndTransactionLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in] */ KAllocator & allocator)
{
    EndTransactionLogRecord* pointer = _new(ENDTXLOGRECORD_TAG, allocator) EndTransactionLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord, 
        invalidTransactionLog);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return EndTransactionLogRecord::SPtr(pointer);
}

EndTransactionLogRecord::SPtr EndTransactionLogRecord::Create(
    /* [in] */ TransactionBase & transaction,
    /* [in] */ bool isCommitted,
    /* [in] */ bool isThisReplicaTransaction,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in] */ KAllocator & allocator)
{
    EndTransactionLogRecord* pointer = _new(ENDTXLOGRECORD_TAG, allocator) EndTransactionLogRecord(
        transaction,
        isCommitted,
        isThisReplicaTransaction,
        invalidPhysicalLogRecord,
        invalidTransactionLog);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return EndTransactionLogRecord::SPtr(pointer);;
}

std::wstring EndTransactionLogRecord::ToString() const
{
    wstring boolean = isCommitted_ ? L"true" : L"false"; 

    std::wstring logRecordString = Constants::CompEndlJSON;

    logRecordString += L"Committed" + Constants::DivisionBoolJSON + boolean;
    logRecordString += Constants::CloseJSON;

    std::wstring logRecordWstring(logRecordString.begin(), logRecordString.end());

    return __super::ToString() + logRecordString;
}

void EndTransactionLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void EndTransactionLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);
    ReadPrivate(binaryReader, isPhysicalRead);
}

void EndTransactionLogRecord::ReadLogical(
    /* [in] */ OperationData const & operationData,
    /* [in][out] */ int & index)
{
    __super::ReadLogical(operationData, index);
    KBuffer::CSPtr buffer = OperationData::IncrementIndexAndGetBuffer(operationData, index);
    BinaryReader reader(*buffer, GetThisAllocator());
    ReadPrivate(reader, false);
}

void EndTransactionLogRecord::ReadPrivate(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    static_cast<void>(isPhysicalRead);

    // Read Metadata size
    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection = 0;
    binaryReader.Read(sizeOfSection);
    std::uint32_t endPosition = startingPosition + sizeOfSection;

    binaryReader.Read(isCommitted_);

    ASSERT_IFNOT(
        endPosition >= binaryReader.Position,
        "Invalid end xact op log record, end position: {0} reader position:{1}",
        endPosition, binaryReader.Position);

    binaryReader.Position = endPosition;

    UpdateApproximateDiskSize();
}

void EndTransactionLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);

    if (replicatedData_ == nullptr)
    {        
        std::uint32_t startingPosition = binaryWriter.Position;
        
        binaryWriter.Position += sizeof(std::uint32_t);
        
        binaryWriter.Write(isCommitted_);

        std::uint32_t endPosition = binaryWriter.Position;
        std::uint32_t sizeOfSection = endPosition - startingPosition;

        binaryWriter.Position = startingPosition;
        binaryWriter.Write(sizeOfSection);
        binaryWriter.Position = endPosition;

        replicatedData_ = binaryWriter.GetBuffer(startingPosition);
    }

    operationData.Append(*replicatedData_);
}

std::uint32_t EndTransactionLogRecord::GetSizeOnWire() const
{
    return __super::GetSizeOnWire() + SizeOnWireIncrement;
}

bool EndTransactionLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    EndTransactionLogRecord const & otherEndTxLogRecord = dynamic_cast<EndTransactionLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return
            isCommitted_ == otherEndTxLogRecord.isCommitted_;
    }

    return false;
}
