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

const std::uint32_t EndCheckpointLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + sizeof(std::int64_t) + sizeof(std::uint64_t);

EndCheckpointLogRecord::EndCheckpointLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ IndexingLogRecord & invalidIndexLogRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ BeginCheckpointLogRecord & invalidBeginCheckpointLogRecord)
    : LogHeadRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord, invalidIndexLogRecord)
    , lastStableLsn_(Constants::InvalidLsn)
    , lastCompletedBeginCheckpointRecordOffset_(Constants::InvalidPhysicalRecordOffset)
    , lastCompletedBeginCheckpointRecord_(&invalidBeginCheckpointLogRecord)
{
    ASSERT_IFNOT(
        recordType == LogRecordType::Enum::EndCheckpoint, 
        "Expected end checkpoint record type, actual: {0}", 
        recordType);
}

EndCheckpointLogRecord::EndCheckpointLogRecord(
    /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in] */ std::int64_t lsn,
    /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalRecord)
    : LogHeadRecord(LogRecordType::Enum::EndCheckpoint, logHeadRecord, lsn, linkedPhysicalRecord, invalidPhysicalRecord)
    , lastStableLsn_(lastCompletedBeginCheckpointRecord.LastStableLsn)
    , lastCompletedBeginCheckpointRecordOffset_(Constants::InvalidPhysicalRecordOffset)
    , lastCompletedBeginCheckpointRecord_(&lastCompletedBeginCheckpointRecord)
{
    ASSERT_IFNOT(
        lastStableLsn_ >= lastCompletedBeginCheckpointRecord_->LastStableLsn,
        "Invalid last stable lsn: {0}, should be >= last completed begin checkpoint record: {1}", 
        lastStableLsn_, 
        lastCompletedBeginCheckpointRecord_->LastStableLsn);

    UpdateApproximateDiskSize();
}

EndCheckpointLogRecord::EndCheckpointLogRecord(
    /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogHeadRecord(LogRecordType::Enum::EndCheckpoint, logHeadRecord, Constants::OneLsn, nullptr, invalidPhysicalLogRecord)
    , lastStableLsn_(lastCompletedBeginCheckpointRecord.LastStableLsn)
    , lastCompletedBeginCheckpointRecordOffset_(Constants::InvalidPhysicalRecordOffset)
    , lastCompletedBeginCheckpointRecord_(&lastCompletedBeginCheckpointRecord)
{
    UpdateApproximateDiskSize();
}

EndCheckpointLogRecord::~EndCheckpointLogRecord()
{
}

EndCheckpointLogRecord::SPtr EndCheckpointLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ IndexingLogRecord & invalidIndexLogRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ BeginCheckpointLogRecord & invalidBeginCheckpointLogRecord,
    /* [in] */ KAllocator & allocator)
{
    EndCheckpointLogRecord* pointer = _new(ENDCHECKPOINTLOGRECORD_TAG, allocator) EndCheckpointLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidIndexLogRecord, 
        invalidPhysicalLogRecord, 
        invalidBeginCheckpointLogRecord);
    
    THROW_ON_ALLOCATION_FAILURE(pointer);
    return EndCheckpointLogRecord::SPtr(pointer);
}

EndCheckpointLogRecord::SPtr EndCheckpointLogRecord::Create(
    /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in] */ std::int64_t lsn,
    /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalRecord,
    /* [in] */ KAllocator & allocator)
{
    EndCheckpointLogRecord* pointer = _new(ENDCHECKPOINTLOGRECORD_TAG, allocator) EndCheckpointLogRecord(
        lastCompletedBeginCheckpointRecord, 
        logHeadRecord, 
        lsn, 
        linkedPhysicalRecord, 
        invalidPhysicalRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return EndCheckpointLogRecord::SPtr(pointer);
}

EndCheckpointLogRecord::SPtr EndCheckpointLogRecord::CreateOneEndCheckpointLogRecord(
    /* [in] */ BeginCheckpointLogRecord & lastCompletedBeginCheckpointRecord,
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    EndCheckpointLogRecord* pointer = _new(ENDCHECKPOINTLOGRECORD_TAG, allocator) EndCheckpointLogRecord(
        lastCompletedBeginCheckpointRecord, 
        logHeadRecord, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return EndCheckpointLogRecord::SPtr(pointer);
}

std::wstring EndCheckpointLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}

void EndCheckpointLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void EndCheckpointLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);
    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection = 0;
    binaryReader.Read(sizeOfSection);

    std::uint32_t endPosition = startingPosition + sizeOfSection;
    binaryReader.Read(lastStableLsn_);

    if(isPhysicalRead)
    {
        binaryReader.Read(lastCompletedBeginCheckpointRecordOffset_);
    }

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        endPosition >= binaryReader.Position,
        "Invalid end checkpoint log record, end position: {0} reader position:{1}",
        endPosition, 
        binaryReader.Position);

    binaryReader.Position = endPosition;

    UpdateApproximateDiskSize();
}

void EndCheckpointLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);
    std::uint32_t startingPosition = binaryWriter.Position;
    binaryWriter.Position += sizeof(std::uint32_t);
    binaryWriter.Write(lastStableLsn_);
    
    if(isPhysicalWrite)
    {
        if(lastCompletedBeginCheckpointRecordOffset_ == Constants::InvalidPhysicalRecordOffset || forceRecomputeOffsets == true)
        {
            ASSERT_IFNOT(
                lastCompletedBeginCheckpointRecord_ != nullptr || forceRecomputeOffsets == true,
                "EndCheckpointLogRecord::Write : lastCompletedBeginCheckpointRecord_ must not be null. (lastCompletedBeginCheckpointRecord_ != nullptr)={0}, forceRecomputeOffsets={1}",
                lastCompletedBeginCheckpointRecord_ != nullptr,
                forceRecomputeOffsets);

            if (lastCompletedBeginCheckpointRecord_ != nullptr)
            {
                if (lastCompletedBeginCheckpointRecord_->RecordPosition != Constants::InvalidRecordPosition)
                {
                    ASSERT_IFNOT(
                        RecordPosition != Constants::InvalidRecordPosition,
                        "EndCheckpointLogRecord::Write : RecordPosition must be valid");

                    lastCompletedBeginCheckpointRecordOffset_ = RecordPosition - lastCompletedBeginCheckpointRecord_->RecordPosition;
                }
                else
                {
                    lastCompletedBeginCheckpointRecordOffset_ = Constants::InvalidPhysicalRecordOffset;
                }
            }
        }

        binaryWriter.Write(lastCompletedBeginCheckpointRecordOffset_);
    }

    std::uint32_t endPosition = binaryWriter.Position;
    std::uint32_t sizeOfSection = endPosition - startingPosition;
    binaryWriter.Position = startingPosition;
    binaryWriter.Write(sizeOfSection);
    binaryWriter.Position = endPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(startingPosition);
    operationData.Append(*kBuffer);
}

bool EndCheckpointLogRecord::FreePreviousLinksLowerThanPsn(
    /* [in] */ std::int64_t newHeadPsn,
    /* [in] */ InvalidLogRecords & invalidLogRecords)
{
    bool ret = __super::FreePreviousLinksLowerThanPsn(
        newHeadPsn,
        invalidLogRecords);

    if (lastCompletedBeginCheckpointRecord_ != nullptr &&
        lastCompletedBeginCheckpointRecord_->Psn < newHeadPsn)
    {
        ASSERT_IF(
            lastCompletedBeginCheckpointRecordOffset_ == Constants::InvalidPhysicalRecordOffset,
            "EndCheckpointLogRecord::FreePreviousLinksLowerThanPsn : LastCompletedBeginCheckpointRecordOffset must be valid");

        lastCompletedBeginCheckpointRecord_ =
            lastCompletedBeginCheckpointRecordOffset_ == 0 ?
            nullptr :
            invalidLogRecords.Inv_BeginCheckpointLogRecord;

        return true;
    }

    return ret;
}

bool EndCheckpointLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    EndCheckpointLogRecord const & otherEndCheckpointRecord = dynamic_cast<EndCheckpointLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return 
            lastCompletedBeginCheckpointRecordOffset_ == otherEndCheckpointRecord.lastCompletedBeginCheckpointRecordOffset_ && 
            lastStableLsn_ == otherEndCheckpointRecord.lastStableLsn_;
    }

    return false;
}
