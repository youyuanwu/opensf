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

const std::uint32_t LogicalLogRecord::DiskSpaceUsed = sizeof(std::int32_t);
const std::uint32_t LogicalLogRecord::SizeOnWire = sizeof(std::int32_t) + sizeof(std::int32_t) + sizeof(std::uint32_t) + sizeof(std::int64_t);

LogicalLogRecord::LogicalLogRecord()
    : LogRecord()
    , replicationTask_()
    , replicatedData_()
    , replicatedDataBinaryWriter_(GetThisAllocator())
{
}

LogicalLogRecord::LogicalLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogRecord(recordType, invalidPhysicalLogRecord)
    , replicationTask_()
    , replicatedData_(nullptr)
    , replicatedDataBinaryWriter_(GetThisAllocator())
{
    UpdateApproximateDiskSize(); 
}

LogicalLogRecord::LogicalLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord)
    , replicationTask_()
    , replicatedData_(nullptr)
    , replicatedDataBinaryWriter_(GetThisAllocator())
{
}

LogicalLogRecord::~LogicalLogRecord()
{
    if (replicationTask_)
    {
        ASSERT_IFNOT(
            replicationTask_->IsCompleted,
            "Replication task for LSN {0} is not complete during destruction",
            Lsn);
    }
}

bool LogicalLogRecord::IsAllowedToThrottle(/* [in] */ LogicalLogRecord const & logicalRecord)
{
    LogRecordType::Enum recordType = logicalRecord.RecordType;

    return
        recordType == LogRecordType::Enum::BeginTransaction ||
        recordType == LogRecordType::Enum::Operation;
}

void LogicalLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

std::wstring LogicalLogRecord::ToString() const
{
    return __super::ToString();
}

OperationData::CSPtr LogicalLogRecord::SerializeLogicalData()
{
    OperationData::SPtr operationData = OperationData::Create(GetThisAllocator());
    Write(replicatedDataBinaryWriter_, *operationData, false, false);

    OperationData::CSPtr returnData(operationData.RawPtr());

    return returnData;
}

void LogicalLogRecord::ReleaseSerializedLogicalDataBuffers()
{
    replicatedDataBinaryWriter_.Reset();
}

Awaitable<ktl::StatusCode> LogicalLogRecord::AwaitReplication()
{
    ASSERT_IF(Lsn <= 0, "Invalid Replication Lsn in AwaitReplication")
    ktl::StatusCode status = co_await replicationTask_->AwaitCompletion();

    co_return status;
}

void LogicalLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);
    ReadPrivate(binaryReader, isPhysicalRead);
}

void LogicalLogRecord::ReadLogical(
    /* [in] */ OperationData const & operationData,
    /* [in][out] */ int & index)
{
    __super::ReadLogical(operationData, index);
    
    KBuffer::CSPtr buffer = OperationData::IncrementIndexAndGetBuffer(operationData, index);
    BinaryReader reader(*buffer, GetThisAllocator());
    
    ReadPrivate(reader, false);
}

void LogicalLogRecord::Write(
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

        // Future fields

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

std::uint32_t LogicalLogRecord::GetSizeOnWire() const
{
    return SizeOnWire;
}

void LogicalLogRecord::ReadPrivate(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    static_cast<void>(isPhysicalRead);

    // Read Metadata size
    std::uint32_t logicalStartingPosition = binaryReader.Position;
    std::uint32_t logicalSizeOfSection = 0;
    binaryReader.Read(logicalSizeOfSection);
    std::uint32_t logicalEndPosition = logicalStartingPosition + logicalSizeOfSection;

    // Read Metadata fields (future)

    // Jump to the end of the section ignoring fields that are not understood.
    ASSERT_IFNOT(
        logicalEndPosition >= binaryReader.Position,
        "Invalid logical log record, end position: {0} reader position:{1}",
        logicalEndPosition, binaryReader.Position);

    binaryReader.Position = logicalEndPosition;

    UpdateApproximateDiskSize();
}

bool LogicalLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    return __super::Test_Equals(other);
}
