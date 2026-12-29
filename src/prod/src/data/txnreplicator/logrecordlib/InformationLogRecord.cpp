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

const std::uint32_t InformationLogRecord::DiskSpaceUsed = 2 * sizeof(std::int32_t);

InformationLogRecord::InformationLogRecord()
    : PhysicalLogRecord()
    , informationEvent_(InformationEvent::Enum::Invalid)
{
}

InformationLogRecord::InformationLogRecord(
    LogRecordType::Enum recordType,
    std::uint64_t recordPosition,
    std::int64_t lsn,
    PhysicalLogRecord & invalidPhysicalLogRecord)
    : PhysicalLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord)
    , informationEvent_(InformationEvent::Enum::Invalid)
{
    ASSERT_IFNOT(recordType == LogRecordType::Information, "Expected information record type, actual: {0}", recordType);
}

InformationLogRecord::InformationLogRecord(
    std::int64_t lsn,
    PhysicalLogRecord * const linkedPhysicalRecord,
    PhysicalLogRecord & invalidPhysicalLogRecord,
    InformationEvent::Enum informationEvent)
    : PhysicalLogRecord(LogRecordType::Enum::Information, lsn, linkedPhysicalRecord, invalidPhysicalLogRecord)
    , informationEvent_(informationEvent)
{
    UpdateApproximateDiskSize();
}

InformationLogRecord::~InformationLogRecord()
{
}

InformationLogRecord::SPtr InformationLogRecord::Create(
    LogRecordType::Enum recordType,
    std::uint64_t recordPosition,
    std::int64_t lsn,
    PhysicalLogRecord & invalidPhysicalLogRecord,
    KAllocator & allocator)
{
    InformationLogRecord* pointer = _new(INFORMATIONLOGRECORD_TAG, allocator) InformationLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return InformationLogRecord::SPtr(pointer);
}

std::wstring InformationLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CompEndlJSON;

    logRecordString += L"Information Event" + Constants::DivisionJSON +
        std::to_wstring(informationEvent_) + Constants::Quote;
    logRecordString += Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}

InformationLogRecord::SPtr InformationLogRecord::Create(
    std::int64_t lsn,
    PhysicalLogRecord * const linkedPhysicalRecord,
    PhysicalLogRecord & invalidPhysicalLogRecord,
    InformationEvent::Enum informationEvent,
    KAllocator & allocator)
{
    InformationLogRecord* pointer = _new(INFORMATIONLOGRECORD_TAG, allocator) InformationLogRecord(
        lsn, 
        linkedPhysicalRecord, 
        invalidPhysicalLogRecord, 
        informationEvent);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return InformationLogRecord::SPtr(pointer);;
}

void InformationLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void InformationLogRecord::Read(
    BinaryReader & binaryReader,
    bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);

    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection = 0;
    binaryReader.Read(sizeOfSection);
    std::uint32_t endPosition = startingPosition + sizeOfSection;

    std::int32_t informationEventInt;
    binaryReader.Read(informationEventInt);
    informationEvent_ = static_cast<InformationEvent::Enum>(informationEventInt);

    ASSERT_IFNOT(
        endPosition >= binaryReader.Position,
        "Invalid information log record, end position: {0} reader position:{1}",
        endPosition, binaryReader.Position);

    binaryReader.Position = endPosition;

    UpdateApproximateDiskSize();
}

void InformationLogRecord::Write(
    BinaryWriter & binaryWriter,
    OperationData & operationData,
    bool isPhysicalWrite,
    bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);

    std::uint32_t startingPosition = binaryWriter.Position;
    binaryWriter.Position += sizeof(std::uint32_t);

    binaryWriter.Write(static_cast<std::int32_t>(informationEvent_));

    std::uint32_t endPosition = binaryWriter.Position;
    std::uint32_t sizeOfSection = endPosition - startingPosition;
    binaryWriter.Position = startingPosition;
    binaryWriter.Write(sizeOfSection);
    binaryWriter.Position = endPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(startingPosition);
    operationData.Append(*kBuffer);
}

bool InformationLogRecord::Test_Equals(LogRecord const & other) const
{
    InformationLogRecord const & otherInformationLogRecord = dynamic_cast<InformationLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return informationEvent_ == otherInformationLogRecord.informationEvent_;
    }

    return false;
}
