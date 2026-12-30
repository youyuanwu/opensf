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

const std::uint32_t LogHeadRecord::DiskSpaceUsed = sizeof(std::int32_t) + sizeof(std::uint64_t) + (4 * sizeof(std::int64_t));

LogHeadRecord::LogHeadRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ IndexingLogRecord & invalidIndexingLogRecord)
    : PhysicalLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord)
    , logHeadLsn_(Constants::InvalidLsn)
    , logHeadPsn_(Constants::InvalidPsn)
    , logHeadRecordOffset_(Constants::InvalidPhysicalRecordOffset)
    , logHeadEpoch_(Epoch::InvalidEpoch())
    , logHeadRecord_(&invalidIndexingLogRecord)
{
}

LogHeadRecord::LogHeadRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ IndexingLogRecord & logHeadRecord,
    /* [in] */ std::int64_t lsn,
    /* [in][optional] */ PhysicalLogRecord * const lastLinkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalRecord)
    : PhysicalLogRecord(recordType, lsn, lastLinkedPhysicalRecord, invalidPhysicalRecord)
    , logHeadLsn_(logHeadRecord.Lsn)
    , logHeadPsn_(logHeadRecord.Psn)
    , logHeadRecordOffset_(Constants::InvalidPhysicalRecordOffset)
    , logHeadEpoch_(logHeadRecord.CurrentEpoch)
    , logHeadRecord_(&logHeadRecord)
{
    UpdateApproximateDiskSize();
}

LogHeadRecord::~LogHeadRecord()
{
}

void LogHeadRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void LogHeadRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);

    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection = 0;
    binaryReader.Read(sizeOfSection);

    std::uint32_t endPosition = startingPosition + sizeOfSection;

    // Read signed LONGLONG - Int64 in Managed
    std::int64_t dataLossNumber;
    std::int64_t configurationNumber;
    binaryReader.Read(dataLossNumber);
    binaryReader.Read(configurationNumber);

    logHeadEpoch_ = Epoch(dataLossNumber, configurationNumber);

    binaryReader.Read(logHeadLsn_);
    binaryReader.Read(logHeadPsn_);

    if(isPhysicalRead)
    {
        binaryReader.Read(logHeadRecordOffset_);
    }

    ASSERT_IFNOT(
        endPosition >= binaryReader.Position,
        "Invalid log head record, end position: {0} reader position:{1}",
        endPosition, 
        binaryReader.Position);

    binaryReader.Position = endPosition;

    UpdateApproximateDiskSize();
}

void LogHeadRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);
    std::uint32_t startingPosition = binaryWriter.Position;

    binaryWriter.Position += sizeof(int);

    binaryWriter.Write(logHeadEpoch_.DataLossVersion);
    binaryWriter.Write(logHeadEpoch_.ConfigurationVersion);
    binaryWriter.Write(logHeadLsn_);
    binaryWriter.Write(logHeadPsn_);

    if(isPhysicalWrite)
    {
        if(logHeadRecordOffset_ == Constants::InvalidPhysicalRecordOffset || forceRecomputeOffsets == true)
        {
            ASSERT_IFNOT(
                logHeadRecord_ != nullptr,
                "logHeadRecord_ must not be null");

            ASSERT_IFNOT(
                logHeadRecord_->RecordPosition != Constants::InvalidRecordPosition,
                "logHeadRecord_->RecordPosition must be valid");

            ASSERT_IFNOT(
                RecordPosition != Constants::InvalidRecordPosition,
                "RecordPosition must be valid");

            logHeadRecordOffset_ = RecordPosition - logHeadRecord_->RecordPosition;
        }

        binaryWriter.Write(logHeadRecordOffset_);
    }

    std::uint32_t endPosition = binaryWriter.Position;
    std::uint32_t sizeOfSection = endPosition - startingPosition;

    binaryWriter.Position = startingPosition;
    binaryWriter.Write(sizeOfSection);
    binaryWriter.Position = endPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(startingPosition);
    operationData.Append(*kBuffer);
}

bool LogHeadRecord::FreePreviousLinksLowerThanPsn(
    /* [in] */ std::int64_t newHeadPsn,
    /* [in] */ InvalidLogRecords & invalidLogRecords)
{
    bool ret = __super::FreePreviousLinksLowerThanPsn(
        newHeadPsn,
        invalidLogRecords);

    if (logHeadRecord_ != nullptr &&
        logHeadRecord_->Psn < newHeadPsn)
    {
        ASSERT_IF(
            logHeadRecordOffset_ == Constants::InvalidPhysicalRecordOffset,
            "logHeadRecordOffset_ must be valid");

        logHeadRecord_ = 
            logHeadRecordOffset_ == 0 ?
            nullptr :
            invalidLogRecords.Inv_IndexingLogRecord;
        return true;
    }

    return ret;
}

bool LogHeadRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    LogHeadRecord const & otherLogHeadRecord = dynamic_cast<LogHeadRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return
            logHeadLsn_ == otherLogHeadRecord.logHeadLsn_ &&
            logHeadPsn_ == otherLogHeadRecord.logHeadPsn_ &&
            logHeadRecordOffset_ == otherLogHeadRecord.logHeadRecordOffset_ &&
            logHeadEpoch_ == otherLogHeadRecord.logHeadEpoch_;
    }

    return false;
}
