// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "BackupRecordTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::LoggingReplicator;
using namespace TxnReplicator;
using namespace Data::Utilities;

std::int64_t ReplicatorBackup::InvalidLogSize = -1;
std::int64_t ReplicatorBackup::InvalidDataLossNumber = -1;
std::int64_t ReplicatorBackup::InvalidConfigurationNumber = -1;

#define NumberOfBytesInKB 1024.0
#define NumberOfBytesInMB 1048576.0

ReplicatorBackup ReplicatorBackup::Invalid()
{
    return ReplicatorBackup();
}

std::uint32_t ReplicatorBackup::get_LogCount() const
{
    return logCount_;
}

std::int64_t ReplicatorBackup::get_AccumulatedLogSizeInKB() const
{
    return static_cast<std::int64_t>(ceil(accumulatedLogSize_ / NumberOfBytesInKB));
}

std::int64_t ReplicatorBackup::get_AccumulatedLogSizeInMB() const
{
    return static_cast<std::int64_t>(ceil(accumulatedLogSize_ / NumberOfBytesInMB));
}

FABRIC_EPOCH ReplicatorBackup::get_EpochOfFirstBackedUpLogRecord() const
{
    return epochOfFirstLogicalLogRecord_;
}

FABRIC_SEQUENCE_NUMBER ReplicatorBackup::get_LsnOfFirstLogicalLogRecord() const
{
    return lsnOfFirstLogicalLogRecord_;
}

FABRIC_EPOCH ReplicatorBackup::get_EpochOfHighestBackedUpLogRecord() const
{
    return epochOfHighestBackedUpLogRecord_;
}

FABRIC_SEQUENCE_NUMBER ReplicatorBackup::get_LsnOfHighestBackedUpLogRecord() const
{
    return lsnOfHighestBackedUpLogRecord_;
}

ReplicatorBackup::ReplicatorBackup()
    : logCount_(0)
    , logSize_(InvalidLogSize)
    , accumulatedLogSize_(InvalidLogSize)
    , lsnOfFirstLogicalLogRecord_(FABRIC_INVALID_SEQUENCE_NUMBER)
    , lsnOfHighestBackedUpLogRecord_(FABRIC_INVALID_SEQUENCE_NUMBER)
{
    FABRIC_EPOCH invalidEpoch;
    invalidEpoch.DataLossNumber = InvalidDataLossNumber;;
    invalidEpoch.ConfigurationNumber = InvalidConfigurationNumber;

    epochOfFirstLogicalLogRecord_ = invalidEpoch;
    epochOfHighestBackedUpLogRecord_ = invalidEpoch;
}

ReplicatorBackup::ReplicatorBackup(
    /* [in] */ std::uint32_t logCount,
    /* [in] */ std::int64_t logSize,
    /* [in] */ std::int64_t accumulatedLogSize,
    /* [in] */ FABRIC_EPOCH epochOfFirstLogicalLogRecord,
    /* [in] */ FABRIC_SEQUENCE_NUMBER lsnOfFirstLogicalLogRecord,
    /* [in] */ FABRIC_EPOCH epochOfHighestBackedUpLogRecord,
    /* [in] */ FABRIC_SEQUENCE_NUMBER lsnOfHighestBackedUpLogRecord)
    : logCount_(logCount)
    , logSize_(logSize)
    , accumulatedLogSize_(accumulatedLogSize)
    , epochOfFirstLogicalLogRecord_(epochOfFirstLogicalLogRecord)
    , lsnOfFirstLogicalLogRecord_(lsnOfFirstLogicalLogRecord)
    , epochOfHighestBackedUpLogRecord_(epochOfHighestBackedUpLogRecord)
    , lsnOfHighestBackedUpLogRecord_(lsnOfHighestBackedUpLogRecord)
{
}

ReplicatorBackup & ReplicatorBackup::operator=(
    /* [in] */ ReplicatorBackup const & other)
{
    if (&other == this)
    {
        return *this;
    }

    logCount_ = other.logCount_;
    logSize_ = other.logSize_;
    accumulatedLogSize_ = other.accumulatedLogSize_;

    epochOfFirstLogicalLogRecord_ = other.epochOfFirstLogicalLogRecord_;
    lsnOfFirstLogicalLogRecord_ = other.lsnOfFirstLogicalLogRecord_;
    epochOfHighestBackedUpLogRecord_ = other.epochOfHighestBackedUpLogRecord_;
    lsnOfHighestBackedUpLogRecord_ = other.lsnOfHighestBackedUpLogRecord_;

    return *this;
}
