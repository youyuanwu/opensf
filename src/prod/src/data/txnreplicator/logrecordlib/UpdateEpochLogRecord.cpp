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

const std::uint32_t UpdateEpochLogRecord::DiskSpaceUsed = sizeof(std::int32_t) + (4 * sizeof(std::int64_t));
const std::uint32_t UpdateEpochLogRecord::SizeOnWireIncrement = sizeof(std::int32_t) + (4 * sizeof(std::int64_t));

UpdateEpochLogRecord::UpdateEpochLogRecord(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogicalLogRecord(recordType, recordPosition, lsn, invalidPhysicalLogRecord)
    , epoch_(Epoch::InvalidEpoch())
    , primaryReplicaId_(Constants::InvalidReplicaId)
    , timeStamp_(Common::DateTime::Zero)
{
    ASSERT_IFNOT(
        recordType == LogRecordType::Enum::UpdateEpoch,
        "Invalid update epoch log record in constructor: {0}", recordType);
}

UpdateEpochLogRecord::UpdateEpochLogRecord(
    /* [in] */ Epoch const & epoch,
    /* [in] */ std::int64_t primaryReplicaId,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogicalLogRecord(LogRecordType::Enum::UpdateEpoch, invalidPhysicalLogRecord)
    , epoch_(epoch)
    , primaryReplicaId_(primaryReplicaId)
    , timeStamp_(Common::DateTime::Now())
{
    UpdateApproximateDiskSize();
}

UpdateEpochLogRecord::UpdateEpochLogRecord(/* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord)
    : LogicalLogRecord(LogRecordType::Enum::UpdateEpoch, invalidPhysicalLogRecord)
    , epoch_(Epoch::ZeroEpoch())
    , primaryReplicaId_(Constants::UniversalReplicaId)
{
    Lsn = Constants::ZeroLsn;
}

UpdateEpochLogRecord::~UpdateEpochLogRecord()
{
}

UpdateEpochLogRecord::SPtr UpdateEpochLogRecord::CreateZeroUpdateEpochLogRecord(
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    UpdateEpochLogRecord * pointer = _new(UPDATEEPOCHLOGRECORD_TAG, allocator)UpdateEpochLogRecord(invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return UpdateEpochLogRecord::SPtr(pointer);
}

std::wstring UpdateEpochLogRecord::ToString() const
{
    std::wstring logRecordString = Constants::CompEndlJSON;

    logRecordString += L"Primary Replica Id" + Constants::DivisionJSON +
        std::to_wstring(primaryReplicaId_) + Constants::Quote;
    logRecordString += Constants::CloseJSON;

    return __super::ToString() + logRecordString;
}

UpdateEpochLogRecord::SPtr UpdateEpochLogRecord::Create(
    /* [in] */ LogRecordType::Enum recordType,
    /* [in] */ std::uint64_t recordPosition,
    /* [in] */ std::int64_t lsn,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    UpdateEpochLogRecord* pointer = _new(UPDATEEPOCHLOGRECORD_TAG, allocator) UpdateEpochLogRecord(
        recordType, 
        recordPosition, 
        lsn, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return UpdateEpochLogRecord::SPtr(pointer);
}

UpdateEpochLogRecord::SPtr UpdateEpochLogRecord::Create(
    /* [in] */ Epoch const & epoch,
    /* [in] */ std::int64_t primaryReplicaId,
    /* [in] */ PhysicalLogRecord & invalidPhysicalLogRecord,
    /* [in] */ KAllocator & allocator)
{
    UpdateEpochLogRecord* pointer = _new(UPDATEEPOCHLOGRECORD_TAG, allocator) UpdateEpochLogRecord(
        epoch, 
        primaryReplicaId, 
        invalidPhysicalLogRecord);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return UpdateEpochLogRecord::SPtr(pointer);
}

void UpdateEpochLogRecord::UpdateApproximateDiskSize()
{
    ApproximateSizeOnDisk = ApproximateSizeOnDisk + DiskSpaceUsed;
}

void UpdateEpochLogRecord::ReadLogical(
    /* [in] */ OperationData const & operationData,
    /* [in] */ int & index)
{
    __super::ReadLogical(operationData, index);
    KBuffer::CSPtr buffer = OperationData::IncrementIndexAndGetBuffer(operationData, index);
    BinaryReader reader(*buffer, GetThisAllocator());
    ReadPrivate(reader, false);
}

void UpdateEpochLogRecord::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    __super::Read(binaryReader, isPhysicalRead);
    ReadPrivate(binaryReader, isPhysicalRead);
}

void UpdateEpochLogRecord::ReadPrivate(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    static_cast<void>(isPhysicalRead);

    std::uint32_t startingPosition = binaryReader.Position;
    std::uint32_t sizeOfSection;
    binaryReader.Read(sizeOfSection);
    std::uint32_t endPosition = startingPosition + sizeOfSection;

    std::int64_t dataLossVersion;
    std::int64_t configurationVersion;
    binaryReader.Read(dataLossVersion);
    binaryReader.Read(configurationVersion);

    epoch_ = Epoch(dataLossVersion, configurationVersion);
    binaryReader.Read(primaryReplicaId_);

    std::int64_t ticks;
    binaryReader.Read(ticks);
    timeStamp_ = Common::DateTime(ticks);
    
    ASSERT_IFNOT(
        endPosition >= binaryReader.Position,
        "Could not have read more than section size: {0} {1}", endPosition, binaryReader.Position);

    binaryReader.Position = endPosition;

    UpdateApproximateDiskSize();
}

void UpdateEpochLogRecord::Write(
    /* [in] */ BinaryWriter & binaryWriter,
    /* [in][out] */ OperationData & operationData,
    /* [in] */ bool isPhysicalWrite,
    /* [in] */ bool forceRecomputeOffsets)
{
    __super::Write(binaryWriter, operationData, isPhysicalWrite, forceRecomputeOffsets);

    std::uint32_t startingPosition = binaryWriter.Position;
    binaryWriter.Position += sizeof(std::uint32_t);

    binaryWriter.Write(epoch_.DataLossVersion);
    binaryWriter.Write(epoch_.ConfigurationVersion);
    binaryWriter.Write(primaryReplicaId_);    
    binaryWriter.Write(timeStamp_.Ticks);

    std::uint32_t endPosition = binaryWriter.Position;
    std::uint32_t sizeOfSection = endPosition - startingPosition;

    binaryWriter.Position = startingPosition;
    binaryWriter.Write(sizeOfSection);
    binaryWriter.Position = endPosition;

    KBuffer::SPtr kBuffer = binaryWriter.GetBuffer(startingPosition);
    operationData.Append(*kBuffer);
}

std::uint32_t UpdateEpochLogRecord::GetSizeOnWire() const
{
    return __super::GetSizeOnWire() + SizeOnWireIncrement;
}

bool UpdateEpochLogRecord::Test_Equals(/* [in] */ LogRecord const & other) const
{
    UpdateEpochLogRecord const & otherUpdateEpochLogRecord = dynamic_cast<UpdateEpochLogRecord const &>(other);

    if (__super::Test_Equals(other))
    {
        return
            epoch_ == otherUpdateEpochLogRecord.epoch_ &&
            primaryReplicaId_ == otherUpdateEpochLogRecord.primaryReplicaId_ &&
            timeStamp_ == otherUpdateEpochLogRecord.timeStamp_;
    }

    return false;
}
