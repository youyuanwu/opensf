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

const std::uint32_t CompleteCheckPointLogRecord::DiskSpaceUsed = sizeof(std::int32_t);

CompleteCheckPointLogRecord::CompleteCheckPointLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ IndexingLogRecord & invalidIndexingLogRecord)
    : LogHeadRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord, invalidIndexingLogRecord)
{
}

CompleteCheckPointLogRecord::CompleteCheckPointLogRecord(
    /* [in] */ std::int64_t lsn,
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogHeadRecord(LogRecordType::Enum::CompleteCheckpoint, logHeadRecord, lsn, lastLinkedPhysicalRecord, invalidPhysicalLogRecord)
{
    UpdateApproximateDiskSize();
}

CompleteCheckPointLogRecord::~CompleteCheckPointLogRecord()
{
}

CompleteCheckPointLogRecord::SPtr CompleteCheckPointLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ IndexingLogRecord & invalidIndexingLogRecord,
    /* [in] */ KAllocator & allocator)
{
    CompleteCheckPointLogRecord* pointer = _new(COMPLETECHECKPOINTLOGRECORD_TAG, allocator) CompleteCheckPointLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord, 
        invalidIndexingLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return CompleteCheckPointLogRecord::SPtr(pointer);
}

CompleteCheckPointLogRecord::SPtr CompleteCheckPointLogRecord::Create(
    /* [in] */ std::int64_t lsn,
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    CompleteCheckPointLogRecord* pointer = _new(COMPLETECHECKPOINTLOGRECORD_TAG, allocator) CompleteCheckPointLogRecord(
        lsn, 
        logHeadRecord, 
        lastLinkedPhysicalRecord, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return CompleteCheckPointLogRecord::SPtr(pointer);
}

std::wstring CompleteCheckPointLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}

void CompleteCheckPointLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void CompleteCheckPointLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);

    // Read Metadata size
    std::uint32_t logicalStartingPosition = binaryReader.Position;
    std::uint32_t logicalSizeOfSection = 0;
    binaryReader.Read(logicalSizeOfSection);
    std::uint32_t logicalEndPosition = logicalStartingPosition + logicalSizeOfSection;

    ASSERT_IFNOT(
        logicalEndPosition >= binaryReader.Position,
        "Invalid complete checkpoint log record, logical end position: {0} reader position:{1}", 
        logicalEndPosition, binaryReader.Position);

    binaryReader.Position = logicalEndPosition;

    UpdateApproximateDiskSize();
}

void CompleteCheckPointLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);
    std::uint32_t startingPosition = binaryWriter.Position;

    // Metadata size
    binaryWriter.Position += sizeof(std::uint32_t);

    // Future fields

    // End of Metadata
    std::uint32_t endPosition = binaryWriter.Position;
    std::uint32_t sizeOfSection = endPosition - startingPosition;

    binaryWriter.Position = startingPosition;
    binaryWriter.Write(sizeOfSection);
    binaryWriter.Position = endPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(startingPosition);
    operationData.Append(*kBuffer);
}
