// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "RecordTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;
using namespace Data::Utilities;

const std::uint32_t TransactionLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + sizeof(std::int32_t) + sizeof(std::int64_t) + sizeof(std::uint64_t);
const std::uint32_t TransactionLogRecord::SizeOnWireIncrement = sizeof(std::int32_t) + sizeof(std::int64_t);

TransactionLogRecord::TransactionLogRecord()
    : LogicalLogRecord()
    , KWeakRefType()
    , transactionBase_(nullptr)
    , childTransactionRecord_(nullptr)
    , parentTransactionRecord_(nullptr)
    , isEnlistedTransaction_(false)
    , parentTransactionRecordOffset_(Constants::InvalidLogicalRecordOffset)
    , replicatedData_()
{
}

TransactionLogRecord::TransactionLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog)
    : LogicalLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord)
    , KWeakRefType()
    , transactionBase_(nullptr)
    , childTransactionRecord_(invalidTransactionLog.GetWeakRef())
    , parentTransactionRecord_(&invalidTransactionLog)
    , isEnlistedTransaction_(false)
    , parentTransactionRecordOffset_(Constants::InvalidLogicalRecordOffset)
    , replicatedData_()
{
    ASSERT_IFNOT(
        invalidTransactionLog.childTransactionRecord_ == nullptr && 
        invalidTransactionLog.parentTransactionRecord_ == nullptr,
        "Invalid parent or child xact log record");
}

TransactionLogRecord::TransactionLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ TransactionBase & transactionBase,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ TransactionLogRecord & invalidTransactionLog,
    /* [in][optional] */ TransactionLogRecord * parentTransactionRecord)
    : LogicalLogRecord(recordType, invalidPhysicalLogRecord)
    , KWeakRefType()
    , transactionBase_(&transactionBase)
    , childTransactionRecord_(invalidTransactionLog.GetWeakRef())
    , parentTransactionRecord_(parentTransactionRecord)
    , isEnlistedTransaction_(false)
    , parentTransactionRecordOffset_(Constants::InvalidLogicalRecordOffset)
    , replicatedData_()
{
    UpdateApproximateDiskSize();
}

TransactionLogRecord::~TransactionLogRecord()
{
    FreeParentChainProactively();
}

std::uint32_t TransactionLogRecord::CalculateDiskWriteSize(/* [in][optional] */ OperationData const * const data)
{
    std::uint32_t size = sizeof(std::int32_t);

    if (data == nullptr)
    {
        return size;
    }

    for (std::uint32_t i = 0; i < data->BufferCount; i++)
    {
        size += sizeof(std::int32_t); // We write the size of the buffer
        size += (*data)[i]->QuerySize();
    }

    return size;
}

std::uint32_t TransactionLogRecord::CalculateWireSize(/* [in][optional] */ OperationData const * const data)
{
    std::uint32_t size = sizeof(std::int32_t);

    if (data == nullptr)
    {
        return size;
    }

    for (std::uint32_t i = 0; i < data->BufferCount; i++)
    {
        size += (*data)[i]->QuerySize();
    }

    return size;
}

void TransactionLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void TransactionLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);
    ReadPrivate(binaryReader, isPhysicalRead);
}

void TransactionLogRecord::ReadLogical(
    /* [in] */ OperationData const & operationData,
    /* [in][out] */ int & index)
{
    __super::ReadLogical(operationData, index);
    
    KBuffer::CSPtr buffer = OperationData::IncrementIndexAndGetBuffer(operationData, index);
    BinaryReader reader(*buffer, GetThisAllocator());
    
    ReadPrivate(reader, false);
}

std::uint32_t TransactionLogRecord::GetSizeOnWire() const
{
    return __super::GetSizeOnWire() + SizeOnWireIncrement;
}

void TransactionLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);

    if (replicatedData_ == nullptr)
    {
        std::uint32_t startingPosition = binaryWriter.Position;

        // Metadata Size
        binaryWriter.Position += sizeof(std::uint32_t);
        
        binaryWriter.Write(transactionBase_->TransactionId);

        // End of metadata.
        std::uint32_t endPosition = binaryWriter.Position;
        std::uint32_t sizeOfSection = endPosition - startingPosition;

        binaryWriter.Position = startingPosition;
        binaryWriter.Write(sizeOfSection);
        binaryWriter.Position = endPosition;

        replicatedData_ = binaryWriter.GetBuffer(startingPosition);
    }

    operationData.Append(*replicatedData_);

    if (isPhysicalWrite)
    {
        // Physical Metadata section
        std::uint32_t physicalStartPosition = binaryWriter.Position;
        binaryWriter.Position += sizeof(std::uint32_t);
        
        if (parentTransactionRecordOffset_ == Constants::InvalidPhysicalRecordOffset || forceRecomputeOffsets == true)
        {
            ASSERT_IFNOT(
                !LogRecord::IsInvalid(parentTransactionRecord_.RawPtr()) || forceRecomputeOffsets == true,
                "Invalid parent xact log record. forceRecomputeOffsets={0}",
                forceRecomputeOffsets);

            if (parentTransactionRecord_ == nullptr)
            {
                parentTransactionRecordOffset_ = 0;
            }
            else
            {
                ASSERT_IFNOT(parentTransactionRecord_->RecordPosition != Constants::InvalidRecordPosition, "Invalid parent xact record position");
                ASSERT_IFNOT(RecordPosition != Constants::InvalidRecordPosition, "Invalid record position");
                
                parentTransactionRecordOffset_ = RecordPosition - parentTransactionRecord_->RecordPosition;
            }
        }

        binaryWriter.Write(parentTransactionRecordOffset_);

        // End Physical Metadata section
        std::uint32_t physicalEndPosition = binaryWriter.Position;
        std::uint32_t physicalSizeOfSection = physicalEndPosition - physicalStartPosition;
        binaryWriter.Position = physicalStartPosition;
        binaryWriter.Write(physicalSizeOfSection);
        binaryWriter.Position = physicalEndPosition;

        KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(physicalStartPosition);
        operationData.Append(*kBuffer);
    }
}

void TransactionLogRecord::ReadPrivate(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    // Read Metadata size
    std::uint32_t logicalStartingPosition = binaryReader.Position;
    std::uint32_t logicalSizeOfSection = 0;
    
    binaryReader.Read(logicalSizeOfSection);
    
    std::uint32_t logicalEndPosition = logicalStartingPosition + logicalSizeOfSection;
    std::int64_t transactionId;
    
    binaryReader.Read(transactionId);
    transactionBase_ = TransactionBase::CreateTransaction(transactionId, false, GetThisAllocator());

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        logicalEndPosition >= binaryReader.Position,
        "Could not have read more than section size: {0} {1}", logicalEndPosition, binaryReader.Position);
    
    binaryReader.Position = logicalEndPosition;

    if (isPhysicalRead)
    {
        // Metadata section
        std::uint32_t physicalStartPosition = binaryReader.Position;
        std::uint32_t physicalSectionSize = 0;
        binaryReader.Read(physicalSectionSize);
        std::uint32_t physicalEndPosition = physicalStartPosition + physicalSectionSize;

        binaryReader.Read(parentTransactionRecordOffset_);
        if (parentTransactionRecordOffset_ == 0)
        {
            parentTransactionRecord_ = nullptr;
        }

        ASSERT_IFNOT(
            physicalEndPosition >= binaryReader.Position, 
            "Could not have read more than section size: {0} {1}", physicalEndPosition, binaryReader.Position);

        binaryReader.Position = physicalEndPosition;
    }

    UpdateApproximateDiskSize();
}

std::wstring TransactionLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CompEndlJSON;

    logRecordString += L"Transaction Id" + Constants::DivisionJSON +
        std::to_wstring(get_TransactionId()) + Constants::Quote;

    return __super::ToString() + logRecordString;
}

void TransactionLogRecord::FreeParentChainProactively()
{
    // To prevent a stack overflow proactively, release the parent references in a loop
    // Using raw pointers to not increment refcount as it is needed for the checks below
    TransactionLogRecord * parent = parentTransactionRecord_.RawPtr();
    TransactionLogRecord * child = parentTransactionRecord_.RawPtr();

    // Step 1- go back all the way to the parent 
    // Stop if parent is INVALID or null
    while (
        parent != nullptr && 
        parent->RecordPosition != Constants::InvalidRecordPosition)
    {
        child = parent;
        parent = parent->ParentTransactionRecord.RawPtr();
    }

    // Step 2 - Free the parent one by one 
    while (parent != parentTransactionRecord_.RawPtr())
    {
        parent = child;
        child = child->ChildTransactionRecord.RawPtr();
        parent->ParentTransactionRecord = nullptr;
    }
}

bool TransactionLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    TransactionLogRecord const & otherTxLogRecord = dynamic_cast<TransactionLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return 
            parentTransactionRecordOffset_ == otherTxLogRecord.parentTransactionRecordOffset_ &&
            transactionBase_->TransactionId == otherTxLogRecord.transactionBase_->TransactionId;
    }

    return false;
}
