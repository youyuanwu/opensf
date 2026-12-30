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

const std::uint32_t OperationLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + sizeof(bool);

OperationLogRecord::OperationLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : TransactionLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord, invalidTransactionLog)
    , isRedoOnly_(false)
    , metaData_(nullptr)
    , undo_(nullptr)
    , redo_(nullptr)
    , operationContext_(nullptr)
    , replicatedData_(nullptr)
{
    ASSERT_IFNOT(recordType == LogRecordType::Enum::Operation, "Expected operation log record type, actual: {0}", recordType);
}

OperationLogRecord::OperationLogRecord(
    /* [in] */ TransactionBase & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : TransactionLogRecord(LogRecordType::Enum::Operation, transaction, invalidPhysicalLogRecord, invalidTransactionLog, &invalidTransactionLog)
    , isRedoOnly_(false)
    , metaData_(metaData)
    , undo_(undo)
    , redo_(redo)
    , operationContext_(operationContext)
    , replicatedData_(nullptr)
{
    UpdateApproximateDiskSize();
}

OperationLogRecord::OperationLogRecord(
    /* [in] */ TransactionBase & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : TransactionLogRecord(LogRecordType::Enum::Operation, transaction, invalidPhysicalLogRecord, invalidTransactionLog, &invalidTransactionLog)
    , isRedoOnly_(true)
    , metaData_(metaData)
    , undo_(nullptr)
    , redo_(redo)
    , operationContext_(operationContext)
    , replicatedData_(nullptr)
{
    UpdateApproximateDiskSize();
}

OperationLogRecord::~OperationLogRecord()
{
}

OperationLogRecord::SPtr OperationLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in] */ KAllocator & allocator)
{
    OperationLogRecord* pointer = _new(OPERATIONLOGRECORD_TAG, allocator) OperationLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord, 
        invalidTransactionLog);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return OperationLogRecord::SPtr(pointer);
}

OperationLogRecord::SPtr OperationLogRecord::Create(
    /* [in] */ TransactionBase & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in] */ KAllocator & allocator)
{
    OperationLogRecord* pointer = _new(OPERATIONLOGRECORD_TAG, allocator) OperationLogRecord(
        transaction,
        metaData,
        undo,
        redo,
        operationContext,
        invalidPhysicalLogRecord,
        invalidTransactionLog);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return OperationLogRecord::SPtr(pointer);
}

OperationLogRecord::SPtr OperationLogRecord::Create(
    /* [in] */ TransactionBase & transaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in] */ KAllocator & allocator)
{
    OperationLogRecord* pointer = _new(OPERATIONLOGRECORD_TAG, allocator) OperationLogRecord(
        transaction,
        metaData,
        redo,
        operationContext,
        invalidPhysicalLogRecord,
        invalidTransactionLog);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return OperationLogRecord::SPtr(pointer);
}

std::wstring OperationLogRecord::ToString() const
{
    wstring boolean = isRedoOnly_ ? L"true" : L"false"; 

    std::wstring logRecordString = Constants::CompEndlJSON;

    logRecordString += L"Redo Only" + Constants::DivisionBoolJSON + boolean;
    logRecordString += Constants::CloseJSON;;

    return __super::ToString() + logRecordString;
}


void OperationLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + __super::CalculateDiskWriteSize(metaData_.RawPtr());
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + __super::CalculateDiskWriteSize(redo_.RawPtr());

    if (!isRedoOnly_)
    {
        ApproximateSizeOnDisk = ApproximateSizeOnDisk + __super::CalculateDiskWriteSize(undo_.RawPtr());
    }
}

OperationContext::CSPtr OperationLogRecord::ResetOperationContext()
{
    OperationContext::CSPtr context = operationContext_;
    if (context != nullptr)
    {
        operationContext_ = nullptr;
    }

    return context;
}

void OperationLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    // IF THIS METHOD CHANGES, READLOGICAL MUST CHANGE ACCORDINGLY AS WE ARE ADDING MULTIPLE ARRAYSEGMENTS HERE
    // THIS IS TRUE FOR ANY REDO+UNDO TYPE RECORDS
    __super::Read(binaryReader, isPhysicalRead);

    // Read Metadata size
    std::uint32_t logicalStartingPosition = binaryReader.Position;
    std::uint32_t logicalSizeOfSection = 0;
    binaryReader.Read(logicalSizeOfSection);
    std::uint32_t logicalEndPosition = logicalStartingPosition + logicalSizeOfSection;

    binaryReader.Read(isRedoOnly_);

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        logicalEndPosition >= binaryReader.Position,
        "Invalid operation log record, end position: {0} reader position:{1}",
        logicalEndPosition, binaryReader.Position);

    binaryReader.Position = logicalEndPosition;

    if (isRedoOnly_)
    {
        transactionBase_ = AtomicRedoOperation::CreateAtomicRedoOperation(
            transactionBase_->TransactionId,
            false,
            GetThisAllocator()).RawPtr();
    }

    metaData_ = OperationData::DeSerialize(binaryReader, GetThisAllocator());
    redo_ = OperationData::DeSerialize(binaryReader, GetThisAllocator());

    if (!isRedoOnly_)
    {
        undo_ = OperationData::DeSerialize(binaryReader, GetThisAllocator());
    }

    UpdateApproximateDiskSize();
}

void OperationLogRecord::ReadLogical(
    /* [in] */ OperationData const & operationData,
    /* [in][out] */ int & index)
{
    __super::ReadLogical(operationData, index);
    
    KBuffer::CSPtr buffer = OperationData::IncrementIndexAndGetBuffer(operationData, index); 
    BinaryReader reader(*buffer, GetThisAllocator());

    // Read Metadata size
    std::uint32_t logicalStartingPosition = reader.Position;
    std::uint32_t logicalSizeOfSection = 0;
    reader.Read(logicalSizeOfSection);
    std::uint32_t logicalEndPosition = logicalStartingPosition + logicalSizeOfSection;

    reader.Read(isRedoOnly_);

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        logicalEndPosition >= reader.Position,
        "Invalid operation log record, logical end position: {0} reader position:{1}",
        logicalEndPosition, reader.Position);

    reader.Position = logicalEndPosition;

    if (isRedoOnly_)
    {
        transactionBase_ = AtomicRedoOperation::CreateAtomicRedoOperation(
            transactionBase_->TransactionId,
            false,
            GetThisAllocator()).RawPtr();
    }

    metaData_ = OperationData::DeSerialize(operationData, index, GetThisAllocator());
    redo_ = OperationData::DeSerialize(operationData, index, GetThisAllocator());
   
    if (!isRedoOnly_)
    {
        undo_ = OperationData::DeSerialize(operationData, index, GetThisAllocator());
    }

    UpdateApproximateDiskSize();
}

void OperationLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);

    if (replicatedData_ == nullptr)
    {
        OperationData::SPtr localReplicatedData = OperationData::Create(GetThisAllocator());
        std::uint32_t startingPosition = binaryWriter.Position;

        // Metadata Size
        binaryWriter.Position += sizeof(std::uint32_t);

        binaryWriter.Write(isRedoOnly_);

        // End of metadata.
        std::uint32_t endPosition = binaryWriter.Position;
        std::uint32_t sizeOfSection = endPosition - startingPosition;

        binaryWriter.Position = startingPosition;
        binaryWriter.Write(sizeOfSection);
        binaryWriter.Position = endPosition;

        KBuffer::SPtr logMetaData = binaryWriter.GetBuffer(startingPosition);
        localReplicatedData->Append(*logMetaData);

        // Write user metadata
        OperationData::Serialize(
            binaryWriter,
            metaData_.RawPtr(),
            *localReplicatedData);

        // Write user redo data
        OperationData::Serialize(
            binaryWriter,
            redo_.RawPtr(),
            *localReplicatedData);

        if (!isRedoOnly_)
        {
            // Write user undo data
            OperationData::Serialize(
                binaryWriter,
                undo_.RawPtr(),
                *localReplicatedData);
        }

        replicatedData_ = localReplicatedData.RawPtr();
    }

    operationData.Append(*replicatedData_);
}

std::uint32_t OperationLogRecord::GetSizeOnWire() const
{
    std::uint32_t size =
        __super::GetSizeOnWire() +
        sizeof(std::int32_t) +
        __super::CalculateWireSize(metaData_.RawPtr()) +
        __super::CalculateWireSize(redo_.RawPtr()) +
        sizeof(bool);

    if (!isRedoOnly_)
    {
        size += __super::CalculateWireSize(undo_.RawPtr());
    }

    return size;
}

bool OperationLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    OperationLogRecord const & otherOperationLogRecord = dynamic_cast<OperationLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return
            isRedoOnly_ == otherOperationLogRecord.isRedoOnly_ &&
            metaData_ != nullptr ?
                metaData_->Test_Equals(*otherOperationLogRecord.metaData_) :
                (metaData_ == otherOperationLogRecord.metaData_) != 0 &&
            redo_ != nullptr ?
                redo_->Test_Equals(*otherOperationLogRecord.redo_) :
                (redo_ == otherOperationLogRecord.redo_) != 0 &&
            undo_ != nullptr ?
                undo_->Test_Equals(*otherOperationLogRecord.undo_) :
                (undo_ == otherOperationLogRecord.undo_) != 0;
    }

    return false;
}
