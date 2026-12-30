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

const std::uint32_t BeginTransactionOperationLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + sizeof(bool);

BeginTransactionOperationLogRecord::BeginTransactionOperationLogRecord()
    : TransactionLogRecord()
    , isSingleOperationTransaction_(false)
    , metaData_(nullptr)
    , undo_(nullptr)
    , redo_(nullptr)
    , operationContext_(nullptr)
    , recordEpoch_(Epoch::InvalidEpoch())
    , replicatedData_(nullptr)
{
}

BeginTransactionOperationLogRecord::BeginTransactionOperationLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : TransactionLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord, invalidTransactionLog)
    , isSingleOperationTransaction_(false)
    , metaData_(nullptr)
    , undo_(nullptr)
    , redo_(nullptr)
    , operationContext_(nullptr)
    , recordEpoch_(Epoch::InvalidEpoch())
    , replicatedData_(nullptr)
{
    parentTransactionRecord_ = nullptr;

    ASSERT_IFNOT(recordType == LogRecordType::Enum::BeginTransaction, "Expected begin xact log record type, actual: {0}", recordType);
}

BeginTransactionOperationLogRecord::BeginTransactionOperationLogRecord(
    /* [in] */ TransactionBase & transactionBase,
    /* [in] */ bool isSingleOperationTransaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : TransactionLogRecord(LogRecordType::Enum::BeginTransaction, transactionBase, invalidPhysicalLogRecord, invalidTransactionLog, nullptr)
    , isSingleOperationTransaction_(isSingleOperationTransaction)
    , metaData_(metaData)
    , undo_(undo)
    , redo_(redo)
    , operationContext_(operationContext)
    , recordEpoch_(Epoch::InvalidEpoch())
    , replicatedData_(nullptr)
{
    UpdateApproximateDiskSize();
}

BeginTransactionOperationLogRecord::~BeginTransactionOperationLogRecord()
{
}

BeginTransactionOperationLogRecord::SPtr BeginTransactionOperationLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in] */ KAllocator & allocator)
{
    BeginTransactionOperationLogRecord* pointer = _new(BEGINTXLOGRECORD_TAG, allocator) BeginTransactionOperationLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord, 
        invalidTransactionLog);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return BeginTransactionOperationLogRecord::SPtr(pointer);
}

BeginTransactionOperationLogRecord::SPtr BeginTransactionOperationLogRecord::Create(
    /* [in] */ TransactionBase & transactionBase,
    /* [in] */ bool isSingleOperationTransaction,
    /* [in][optional] */ OperationData const * const metaData,
    /* [in][optional] */ OperationData const * const undo,
    /* [in][optional] */ OperationData const * const redo,
    /* [in][optional] */ OperationContext const * const operationContext,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in] */ KAllocator & allocator)
{
    BeginTransactionOperationLogRecord* pointer = _new(BEGINTXLOGRECORD_TAG, allocator) BeginTransactionOperationLogRecord(
        transactionBase,
        isSingleOperationTransaction,
        metaData,
        undo,
        redo,
        operationContext,
        invalidPhysicalLogRecord,
        invalidTransactionLog);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return BeginTransactionOperationLogRecord::SPtr(pointer);
}

std::wstring BeginTransactionOperationLogRecord::ToString() const
{
    wstring boolean = isSingleOperationTransaction_ ?  L"true" : L"false"; 

    std::wstring logRecordString = Constants::CompEndlJSON;

    logRecordString += L"Single Operation Transaction" + 
        Constants::DivisionBoolJSON + boolean;
    logRecordString += Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}

void BeginTransactionOperationLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + __super::CalculateDiskWriteSize(metaData_.RawPtr());
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + __super::CalculateDiskWriteSize(undo_.RawPtr());
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + __super::CalculateDiskWriteSize(redo_.RawPtr());
}

OperationContext::CSPtr BeginTransactionOperationLogRecord::ResetOperationContext()
{
    OperationContext::CSPtr context = operationContext_;
    if (context != nullptr)
    {
        operationContext_ = nullptr;
    }

    return context;
}

void BeginTransactionOperationLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    static_cast<void>(isPhysicalRead);

    // IF THIS METHOD CHANGES, READLOGICAL MUST CHANGE ACCORDINGLY AS WE ARE ADDING MULTIPLE ARRAYSEGMENTS HERE
    __super::Read(binaryReader, isPhysicalRead);

    // Metadata section.
    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection = 0;
    binaryReader.Read(sizeOfSection);
    std::uint32_t endPosition = startingPosition + sizeOfSection;

    // Read single operation optimization flag.
    binaryReader.Read(isSingleOperationTransaction_);

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        endPosition >= binaryReader.Position,
        "Invalid begin xact op log record, end position: {0} reader position:{1}",
        endPosition, binaryReader.Position);

    binaryReader.Position = endPosition;

    metaData_ = OperationData::DeSerialize(binaryReader, GetThisAllocator());
    redo_ = OperationData::DeSerialize(binaryReader, GetThisAllocator());
    undo_ = OperationData::DeSerialize(binaryReader, GetThisAllocator());

    UpdateApproximateDiskSize();
}

void BeginTransactionOperationLogRecord::ReadLogical(
    /* [in] */ OperationData const & operationData,
    /* [in][out] */ int & index)
{
    __super::ReadLogical(operationData, index);

    KBuffer::CSPtr buffer = OperationData::IncrementIndexAndGetBuffer(operationData, index);
    BinaryReader reader(*buffer, GetThisAllocator());

    // Metadata section.
    std::uint32_t startingPosition = reader.Position;
    std::uint32_t sizeOfSection = 0;
    reader.Read(sizeOfSection);
    std::uint32_t endPosition = startingPosition + sizeOfSection;

    // Read metadata fields
    reader.Read(isSingleOperationTransaction_);

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        endPosition >= reader.Position, 
        "Invalid logical begin xact op log record, end position: {0} reader position:{1}",
        endPosition, reader.Position);

    reader.Position = endPosition;

    metaData_ = OperationData::DeSerialize(operationData, index, GetThisAllocator());
    redo_ = OperationData::DeSerialize(operationData, index, GetThisAllocator());
    undo_ = OperationData::DeSerialize(operationData, index, GetThisAllocator());

    UpdateApproximateDiskSize();
}

void BeginTransactionOperationLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);

    if(replicatedData_ == nullptr)
    {
        replicatedData_ = OperationData::Create(GetThisAllocator());
        std::uint32_t startingPosition = binaryWriter.Position;
        
        binaryWriter.Position += sizeof(std::uint32_t);
        
        binaryWriter.Write(isSingleOperationTransaction_);
        
        std::uint32_t endPosition = binaryWriter.Position;
        std::uint32_t sizeOfSection = endPosition - startingPosition;

        binaryWriter.Position = startingPosition;
        binaryWriter.Write(sizeOfSection);
        binaryWriter.Position = endPosition;

        KBuffer::SPtr logMetadata = binaryWriter.GetBuffer(startingPosition);
        replicatedData_->Append(*logMetadata);

        // Write user metadata
        OperationData::Serialize(
            binaryWriter, 
            metaData_.RawPtr(),
            *replicatedData_);

        // Write user redo data
        OperationData::Serialize(
            binaryWriter,
            redo_.RawPtr(),
            *replicatedData_);

        // Write user undo data
        OperationData::Serialize(
            binaryWriter,
            undo_.RawPtr(),
            *replicatedData_);
    }
    
    operationData.Append(*replicatedData_);
}

std::uint32_t BeginTransactionOperationLogRecord::GetSizeOnWire() const
{
    return
        __super::GetSizeOnWire() +
        sizeof(std::int32_t) +
        __super::CalculateWireSize(metaData_.RawPtr()) +
        __super::CalculateWireSize(redo_.RawPtr()) +
        __super::CalculateWireSize(undo_.RawPtr()) +
        sizeof(bool);
}

bool BeginTransactionOperationLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    BeginTransactionOperationLogRecord const & otherBeginTxLogRecord = dynamic_cast<BeginTransactionOperationLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return
            isSingleOperationTransaction_ == otherBeginTxLogRecord.isSingleOperationTransaction_ &&
            metaData_ != nullptr ?
                metaData_->Test_Equals(*otherBeginTxLogRecord.metaData_) :
                (metaData_ == otherBeginTxLogRecord.metaData_) != 0 &&
            redo_ != nullptr ?
                redo_->Test_Equals(*otherBeginTxLogRecord.redo_) :
                (redo_ == otherBeginTxLogRecord.redo_) != 0 &&
            undo_ != nullptr ?
                undo_->Test_Equals(*otherBeginTxLogRecord.undo_) :
                (undo_ == otherBeginTxLogRecord.undo_) != 0;
    }

    return false;
}
