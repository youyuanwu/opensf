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

std::uint32_t const ProgressVectorEntry::SerializedByteCount = 40;
ProgressVectorEntry const ProgressVectorEntry::ZeroProgressVectorEntry_ = ProgressVectorEntry(Epoch::ZeroEpoch(), Constants::ZeroLsn, Constants::InvalidReplicaId, Common::DateTime::Now());

std::int64_t ProgressVectorEntry::SizeOfStringInBytes_ = -1;

ProgressVectorEntry::ProgressVectorEntry()
    : KObject()
    , epoch_(Epoch::InvalidEpoch())
    , lsn_(Constants::InvalidLsn)
    , primaryReplicaId_(Constants::InvalidReplicaId)
    , timeStamp_(Common::DateTime::Zero)
{
}

ProgressVectorEntry::ProgressVectorEntry(/* [in] */ ProgressVectorEntry const & other)
    : epoch_(other.epoch_)
    , lsn_(other.lsn_)
    , primaryReplicaId_(other.primaryReplicaId_)
    , timeStamp_(other.timeStamp_)
{
}

ProgressVectorEntry::ProgressVectorEntry(/* [in] */ UpdateEpochLogRecord const & record)
    : ProgressVectorEntry(record.EpochValue, record.Lsn, record.PrimaryReplicaId, record.TimeStamp)
{
}

ProgressVectorEntry::ProgressVectorEntry(
    /* [in] */ Epoch const & epoch,
    /* [in] */ std::int64_t lsn,
    /* [in] */ std::int64_t primaryReplicaId,
    /* [in] */ Common::DateTime timeStamp)
    : KObject()
    , epoch_(epoch)
    , lsn_(lsn)
    , primaryReplicaId_(primaryReplicaId)
    , timeStamp_(timeStamp)
{
}

ProgressVectorEntry const & ProgressVectorEntry::ZeroProgressVectorEntry()
{
    return ZeroProgressVectorEntry_;
}

std::int64_t const ProgressVectorEntry::SizeOfStringInBytes()
{
    if(SizeOfStringInBytes_ == -1)
    {
        SizeOfStringInBytes_ = ZeroProgressVectorEntry().ToString().length() * sizeof(char);
    }

    return SizeOfStringInBytes_;
}

bool ProgressVectorEntry::operator==(/* [in] */ ProgressVectorEntry const & other) const
{
    if(epoch_ == other.epoch_)
    {
        if(lsn_ == other.lsn_)
        {
            return true;
        }
    }

    return false;
}

bool ProgressVectorEntry::operator>(/* [in] */ ProgressVectorEntry const & other) const
{
    if (epoch_.DataLossVersion > other.epoch_.DataLossVersion)
    {
        return true;
    }

    if (epoch_.DataLossVersion < other.epoch_.DataLossVersion)
    {
        return false;
    }

    if (epoch_.ConfigurationVersion > other.epoch_.ConfigurationVersion)
    {
        return true;
    }

    if (epoch_.ConfigurationVersion < other.epoch_.ConfigurationVersion)
    {
        return false;
    }

    return lsn_ > other.lsn_;
}

bool ProgressVectorEntry::operator>=(/* [in] */ ProgressVectorEntry const & other) const
{
    return (*this < other) == false;
}

bool ProgressVectorEntry::operator!=(/* [in] */ ProgressVectorEntry const & other) const
{
    return (*this == other) == false;
}

bool ProgressVectorEntry::operator<(/* [in] */ ProgressVectorEntry const & other) const
{
    if (epoch_.DataLossVersion < other.epoch_.DataLossVersion)
    {
        return true;
    }

    if (epoch_.DataLossVersion > other.epoch_.DataLossVersion)
    {
        return false;
    }

    if (epoch_.ConfigurationVersion < other.epoch_.ConfigurationVersion)
    {
        return true;
    }

    if (epoch_.ConfigurationVersion > other.epoch_.ConfigurationVersion)
    {
        return false;
    }

    return lsn_ < other.lsn_;
}

bool ProgressVectorEntry::operator<=(/* [in] */ ProgressVectorEntry const & other) const
{
    return (*this > other) == false;
}

void ProgressVectorEntry::Read(
    /* [in] */ BinaryReader & binaryReader,
    /* [in] */ bool isPhysicalRead)
{
    static_cast<void>(isPhysicalRead);

    std::int64_t dataLossNumber;
    std::int64_t configurationNumber;
    binaryReader.Read(dataLossNumber);
    binaryReader.Read(configurationNumber);
    epoch_ = Epoch(dataLossNumber, configurationNumber);
    binaryReader.Read(lsn_);
    binaryReader.Read(primaryReplicaId_);
    
    std::int64_t ticks;
    binaryReader.Read(ticks);
    timeStamp_ = Common::DateTime(ticks);
}

void ProgressVectorEntry::Write(/* [in] */ BinaryWriter& binaryWriter)
{
    std::uint32_t startingPos = binaryWriter.Position;

    binaryWriter.Write(epoch_.DataLossVersion);
    binaryWriter.Write(epoch_.ConfigurationVersion);
    binaryWriter.Write(lsn_);
    binaryWriter.Write(primaryReplicaId_);
    binaryWriter.Write(timeStamp_.Ticks);

    ASSERT_IFNOT(
        (binaryWriter.Position - startingPos) == SerializedByteCount,
        "Incorrect progress vector size during serialization: {0}, expected: {1}", 
        (binaryWriter.Position - startingPos),
        SerializedByteCount);
}

bool ProgressVectorEntry::IsDataLossBetween(/* [in] */ ProgressVectorEntry const & other) const
{
    return epoch_.DataLossVersion != other.CurrentEpoch.DataLossVersion;
}

std::wstring ProgressVectorEntry::ToString() const
{
    std::wstring output;
    Common::StringWriter writer(output);
    writer.Write(
        "[({0},{1}), {2}, {3}, {4}]",
        epoch_.DataLossVersion,
        epoch_.ConfigurationVersion,
        lsn_,
        primaryReplicaId_,
        timeStamp_.Ticks);

    writer.Flush();
    return output;
}
