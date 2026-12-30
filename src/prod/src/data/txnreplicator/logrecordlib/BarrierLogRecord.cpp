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

const std::uint32_t BarrierLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + sizeof(std::int64_t);
const std::uint32_t BarrierLogRecord::SizeOnWireIncrement = sizeof(std::int32_t) + sizeof(std::int64_t);

BarrierLogRecord::BarrierLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogicalLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord)
    , lastStableLsn_(0)
    , replicatedData_(nullptr)
{
    ASSERT_IFNOT(recordType == LogRecordType::Enum::Barrier, "Expected barrier log record type, actual: {0}", recordType);
}

BarrierLogRecord::BarrierLogRecord(
    /* [in] */ std::int64_t lastStableLsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogicalLogRecord(LogRecordType::Enum::Barrier, invalidPhysicalLogRecord)
    , lastStableLsn_(lastStableLsn)
    , replicatedData_(nullptr)
{
    ASSERT_IFNOT(
        lastStableLsn_ != Constants::InvalidLsn,
        "Invalid last stable lsn: {0}",
        lastStableLsn_);

    UpdateApproximateDiskSize();
}

BarrierLogRecord::BarrierLogRecord(
    /* [in] */ std::int64_t lsn,
    /* [in] */ std::int64_t lastStableLsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogicalLogRecord(LogRecordType::Enum::Barrier, invalidPhysicalLogRecord)
    , lastStableLsn_(lastStableLsn)
    , replicatedData_(nullptr)
{
    Lsn = lsn;
    UpdateApproximateDiskSize();
}

BarrierLogRecord::~BarrierLogRecord()
{
}

BarrierLogRecord::SPtr BarrierLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    BarrierLogRecord* pointer = _new(BARRIERLOGRECORD_TAG, allocator) BarrierLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return BarrierLogRecord::SPtr(pointer);
}

BarrierLogRecord::SPtr BarrierLogRecord::Create(
    /* [in] */ std::int64_t lastStableLsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    BarrierLogRecord* pointer = _new(BARRIERLOGRECORD_TAG, allocator) BarrierLogRecord(
        lastStableLsn, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return BarrierLogRecord::SPtr(pointer);
}

BarrierLogRecord::SPtr BarrierLogRecord::CreateOneBarrierRecord(
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    BarrierLogRecord* pointer = _new(BARRIERLOGRECORD_TAG, allocator) BarrierLogRecord(
        Constants::OneLsn, 
        Constants::ZeroLsn, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return BarrierLogRecord::SPtr(pointer);
}

void BarrierLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void BarrierLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);
    ReadPrivate(binaryReader, isPhysicalRead);
}

void BarrierLogRecord::ReadLogical(
    /* [in] */ OperationData const & operationData,
    /* [in][out] */ int & index)
{
    __super::ReadLogical(operationData, index);
    
    KBuffer::CSPtr buffer = OperationData::IncrementIndexAndGetBuffer(operationData, index);
    BinaryReader reader(*buffer, GetThisAllocator());
    
    ReadPrivate(reader, false);
}

void BarrierLogRecord::Write(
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

        binaryWriter.Write(lastStableLsn_);

        // End of metadata.
        std::uint32_t endPosition = binaryWriter.Position;
        std::uint32_t sizeOfSection = endPosition - startingPosition;

        binaryWriter.Position = startingPosition;
        binaryWriter.Write(sizeOfSection);
        binaryWriter.Position = endPosition;

        replicatedData_ = binaryWriter.GetBuffer(startingPosition);
    }

    operationData.Append(*replicatedData_);
}

void BarrierLogRecord::ReadPrivate(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    static_cast<void>(isPhysicalRead);

    // Read Metadata size
    std::uint32_t logicalStartingPosition = binaryReader.Position;
    std::uint32_t logicalSizeOfSection = 0;
    binaryReader.Read(logicalSizeOfSection);
    std::uint32_t logicalEndPosition = logicalStartingPosition + logicalSizeOfSection;

    binaryReader.Read(lastStableLsn_);

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        logicalEndPosition >= binaryReader.Position,
        "Invalid barrier log record, end position: {0} reader position:{1}",
        logicalEndPosition, binaryReader.Position);

    binaryReader.Position = logicalEndPosition;

    UpdateApproximateDiskSize();
}

std::uint32_t BarrierLogRecord::GetSizeOnWire() const
{
    return __super::GetSizeOnWire() + SizeOnWireIncrement;
}

std::wstring BarrierLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CompEndlJSON;

    logRecordString += L"Last Stable LSN" + Constants::DivisionJSON +
        std::to_wstring(lastStableLsn_) + Constants::Quote;
    logRecordString += Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}

bool BarrierLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    BarrierLogRecord const & otherBarrierLogRecord = dynamic_cast<BarrierLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return lastStableLsn_ == otherBarrierLogRecord.lastStableLsn_;
    }

    return false;
}
