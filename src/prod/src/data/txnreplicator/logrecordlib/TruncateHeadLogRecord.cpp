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

const std::uint32_t TruncateHeadLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + sizeof(bool);

TruncateHeadLogRecord::TruncateHeadLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ IndexingLogRecord & invalidIndexingLogRecord)
    : LogHeadRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord, invalidIndexingLogRecord)
    , isStable_(false)
    , truncationState_(TruncationState::Invalid)
    , periodicTruncationTimeTicks_(0)
{
    ASSERT_IFNOT(
        recordType == LogRecordType::Enum::TruncateHead, 
        "Invalid truncate head log record in constructor: {0}", recordType);
}

TruncateHeadLogRecord::TruncateHeadLogRecord(
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in] */ std::int64_t lsn,
    /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ bool isStable,
    /* [in] */ std::int64_t periodicTruncationTimeStamp)
    : LogHeadRecord(LogRecordType::Enum::TruncateHead, logHeadRecord, lsn, lastLinkedPhysicalRecord, invalidPhysicalLogRecord)
    , isStable_(isStable)
    , truncationState_(TruncationState::Invalid)
    , periodicTruncationTimeTicks_(periodicTruncationTimeStamp)
{
    UpdateApproximateDiskSize();
}

TruncateHeadLogRecord::~TruncateHeadLogRecord()
{
}

TruncateHeadLogRecord::SPtr TruncateHeadLogRecord::Create(
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in] */ std::int64_t lsn,
    /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ bool isStable,
    /* [in] */ std::int64_t periodicTruncationTimeStamp,
    /* [in] */ KAllocator & allocator)
{
    TruncateHeadLogRecord* pointer = _new(TRUNCATEHEADLOGRECORD_TAG, allocator) TruncateHeadLogRecord(
        logHeadRecord, 
        lsn, 
        lastLinkedPhysicalRecord, 
        invalidPhysicalLogRecord, 
        isStable,
        periodicTruncationTimeStamp);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return TruncateHeadLogRecord::SPtr(pointer);
}

TruncateHeadLogRecord::SPtr TruncateHeadLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ IndexingLogRecord & invalidIndexingLogRecord,
    /* [in] */ KAllocator & allocator)
{
    TruncateHeadLogRecord* pointer = _new(TRUNCATEHEADLOGRECORD_TAG, allocator) TruncateHeadLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord, 
        invalidIndexingLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return TruncateHeadLogRecord::SPtr(pointer);
}

std::wstring TruncateHeadLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}

void TruncateHeadLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void TruncateHeadLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);

    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection = 0;
    binaryReader.Read(sizeOfSection);
    std::uint32_t endPosition = startingPosition + sizeOfSection;

    binaryReader.Read(isStable_);

    // Conditionally read periodicTruncationTimestamp_
    // Ensures compatibility with versions prior to addition of timestamp field
    if (binaryReader.Position < endPosition)
    {
        binaryReader.Read(periodicTruncationTimeTicks_);
    }

    ASSERT_IFNOT(
        endPosition >= binaryReader.Position, 
        "Could not have read more than section size: {0} {1}", endPosition, binaryReader.Position);

    binaryReader.Position = endPosition;

    UpdateApproximateDiskSize();
}

void TruncateHeadLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);
    std::uint32_t startingPosition = binaryWriter.Position;
    
    binaryWriter.Position += sizeof(std::uint32_t);
    binaryWriter.Write(isStable_);
    binaryWriter.Write(periodicTruncationTimeTicks_);

    std::uint32_t endPosition = binaryWriter.Position;
    std::uint32_t sizeOfSection = endPosition - startingPosition;

    binaryWriter.Position = startingPosition;
    binaryWriter.Write(sizeOfSection);
    binaryWriter.Position = endPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(startingPosition);
    operationData.Append(*kBuffer);
}

bool TruncateHeadLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    TruncateHeadLogRecord const & otherTruncateHeadLogRecord = dynamic_cast<TruncateHeadLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return isStable_ == otherTruncateHeadLogRecord.isStable_;
    }

    return false;
}
