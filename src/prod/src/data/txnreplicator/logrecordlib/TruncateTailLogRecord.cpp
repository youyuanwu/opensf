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

const std::uint32_t TruncateTailLogRecord::DiskSpaceUsed = sizeof(std::int32_t);

TruncateTailLogRecord::TruncateTailLogRecord(
    LogRecordType::Enum recordType,
    std::uint64_t recordPosition,
    std::int64_t lsn,
    PhysicalLogRecord & invalidPhysicalLogRecord)
    : PhysicalLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord)
{
    ASSERT_IFNOT(
        recordType == LogRecordType::Enum::TruncateTail,
        "Invalid truncate tail log record in constructor: {0}", recordType);
}

TruncateTailLogRecord::TruncateTailLogRecord(
    std::int64_t lsn,
    PhysicalLogRecord & lastLinkedPhysicalRecord,
    PhysicalLogRecord & invalidPhysicalLogRecord)
    : PhysicalLogRecord(LogRecordType::Enum::TruncateTail, lsn, &lastLinkedPhysicalRecord, invalidPhysicalLogRecord)
{
    UpdateApproximateDiskSize();
}

TruncateTailLogRecord::~TruncateTailLogRecord()
{
}

TruncateTailLogRecord::SPtr TruncateTailLogRecord::Create(
    LogRecordType::Enum recordType,
    std::uint64_t recordPosition,
    std::int64_t lsn,
    PhysicalLogRecord & invalidPhysicalLogRecord,
    KAllocator & allocator)
{
    TruncateTailLogRecord* pointer = _new(TRUNCATETAILLOGRECORD_TAG, allocator) TruncateTailLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return TruncateTailLogRecord::SPtr(pointer);
}

TruncateTailLogRecord::SPtr TruncateTailLogRecord::Create(
    std::int64_t lsn,
    PhysicalLogRecord & linkedPhysicalRecord,
    PhysicalLogRecord & invalidPhysicalLogRecord,
    KAllocator & allocator)
{
    TruncateTailLogRecord* pointer = _new(TRUNCATETAILLOGRECORD_TAG, allocator) TruncateTailLogRecord(
        lsn, 
        linkedPhysicalRecord, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return TruncateTailLogRecord::SPtr(pointer);
}

void TruncateTailLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void TruncateTailLogRecord::Read(
    BinaryReader & binaryReader,
    bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);

    // Read Metadata size
    std::uint32_t logicalStartingPosition = binaryReader.Position;
    std::uint32_t logicalSizeOfSection = 0;
    binaryReader.Read(logicalSizeOfSection);
    std::uint32_t logicalEndPosition = logicalStartingPosition + logicalSizeOfSection;

    ASSERT_IFNOT(
        logicalEndPosition >= binaryReader.Position,
        "Could not have read more than section size: {0} {1}", logicalEndPosition, binaryReader.Position);

    binaryReader.Position = logicalEndPosition;

    UpdateApproximateDiskSize();
}

void TruncateTailLogRecord::Write(
    BinaryWriter & binaryWriter,
    OperationData & operationData,
    bool isPhysicalWrite,
    bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);
    std::uint32_t logicalStartingPosition = binaryWriter.Position;
    
    binaryWriter.Position += sizeof(std::uint32_t);
    
    std::uint32_t logicalEndPosition = binaryWriter.Position;
    std::uint32_t logicalSizeOfSection = logicalEndPosition - logicalStartingPosition;

    binaryWriter.Position = logicalStartingPosition;
    binaryWriter.Write(logicalSizeOfSection);
    binaryWriter.Position = logicalEndPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(logicalStartingPosition);
    operationData.Append(*kBuffer);
}

bool TruncateTailLogRecord::Test_Equals(LogRecord const & other) const
{
    return __super::Test_Equals(other);
}

std::wstring TruncateTailLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}
