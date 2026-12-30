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

const std::uint32_t IndexingLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + (2 * sizeof(std::int64_t));

IndexingLogRecord::IndexingLogRecord(
    /* [in] */ Epoch const & currentEpoch,
    /* [in] */ std::int64_t lsn,
    /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : PhysicalLogRecord(LogRecordType::Enum::Indexing, lsn, linkedPhysicalRecord, invalidPhysicalLogRecord)
    , recordEpoch_(currentEpoch)
{
    UpdateApproximateDiskSize();
}

IndexingLogRecord::IndexingLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : PhysicalLogRecord(recordType, lsn, recordPosition, invalidPhysicalLogRecord)
    , recordEpoch_(Epoch::InvalidEpoch())
{
}

IndexingLogRecord::IndexingLogRecord()
    : PhysicalLogRecord()
    , recordEpoch_(Epoch::InvalidEpoch())
{
}

IndexingLogRecord::~IndexingLogRecord()
{
}

IndexingLogRecord::SPtr IndexingLogRecord::Create(
    /* [in] */ Epoch const & currentEpoch,
    /* [in] */ std::int64_t lsn,
    /* [in][optional] */ PhysicalLogRecord * const linkedPhysicalRecord,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    IndexingLogRecord* pointer = _new(INDEXINGLOGRECORD_TAG, allocator) IndexingLogRecord(
        currentEpoch, 
        lsn, 
        linkedPhysicalRecord, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return IndexingLogRecord::SPtr(pointer);
}

IndexingLogRecord::SPtr IndexingLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    IndexingLogRecord* pointer = _new(INDEXINGLOGRECORD_TAG, allocator) IndexingLogRecord(
        recordType, 
        lsn, 
        recordPosition, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return IndexingLogRecord::SPtr(pointer);
}

IndexingLogRecord::SPtr IndexingLogRecord::CreateZeroIndexingLogRecord(
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    IndexingLogRecord* pointer = _new(INDEXINGLOGRECORD_TAG, allocator) IndexingLogRecord(
        Epoch::ZeroEpoch(), 
        Constants::ZeroLsn, 
        nullptr, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return IndexingLogRecord::SPtr(pointer);
}

void IndexingLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void IndexingLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);

    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection = 0;
    binaryReader.Read(sizeOfSection);
    std::uint32_t endPosition = startingPosition + sizeOfSection;

    std::int64_t dataLossVersion;
    std::int64_t configurationVersion;
    binaryReader.Read(dataLossVersion);
    binaryReader.Read(configurationVersion);

    recordEpoch_ = Epoch(dataLossVersion, configurationVersion);

    ASSERT_IFNOT(
        endPosition >= binaryReader.Position,
        "Invalid indexing log record, end position: {0} reader position:{1}",
        endPosition, binaryReader.Position);

    binaryReader.Position = endPosition;

    UpdateApproximateDiskSize();
}

void IndexingLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);

    std::uint32_t startingPosition = binaryWriter.Position;
    binaryWriter.Position += sizeof(std::uint32_t);

    binaryWriter.Write(recordEpoch_.DataLossVersion);
    binaryWriter.Write(recordEpoch_.ConfigurationVersion);

    std::uint32_t endPosition = binaryWriter.Position;
    std::uint32_t sizeOfSection = endPosition - startingPosition;
    binaryWriter.Position = startingPosition;
    binaryWriter.Write(sizeOfSection);
    binaryWriter.Position = endPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(startingPosition);
    operationData.Append(*kBuffer);
}

void IndexingLogRecord::OnTruncateHead(
    /* [in] */ InvalidLogRecords & invalidLogRecords,
    /* [out] */ std::uint32_t & freeLinkCallCount,
    /* [out] */ std::uint32_t & freeLinkCallTrueCount)
{
    freeLinkCallCount = 0;
    freeLinkCallTrueCount = 0;

    // start from the current record (new head) all the way to the latest physical record free-ing previous links if they point to earlier than the new head
    // Without doing so, we slowly start leaking physical links
    // Refer to unit test in Integration.Test.cpp for repro scenario

    PhysicalLogRecord::SPtr currentPhysicalRecord = this;

    do
    {
        freeLinkCallCount += 1;
        if (currentPhysicalRecord->FreePreviousLinksLowerThanPsn(Psn, invalidLogRecords))
        {
            freeLinkCallTrueCount += 1;
        }

        currentPhysicalRecord = currentPhysicalRecord->NextPhysicalRecord;
    
        // We reached the end of the chain
        if (currentPhysicalRecord->Psn == Constants::InvalidPsn)
        {
            break;
        }

    } while (true);
}

bool IndexingLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    IndexingLogRecord const & otherIndexingLogRecord = dynamic_cast<IndexingLogRecord const &>(other);    

    if (__super::Test_Equals(other))
    {
        return recordEpoch_ == otherIndexingLogRecord.recordEpoch_;
    }

    return false;
}

std::wstring IndexingLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}