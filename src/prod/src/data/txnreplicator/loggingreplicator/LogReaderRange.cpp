// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "data/utilities/UtilityBase.h"
#include "data/utilities/PartitionedReplicaId.h"
#include "Common/VariableArgument.h"
#include "../logrecordlib/Constants.h"
#include "../logrecordlib/LogReaderType.h"
#include "LogReaderRange.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LoggingReplicator;
using namespace Data::LogRecordLib;

LogReaderRange const LogReaderRange::DefaultLogReaderRangeValue = LogReaderRange(INT64_MAX, UINT64_MAX, L"Default", LogReaderType::Enum::Default);

LogReaderRange::LogReaderRange()
    : KObject()
    , fullcopyStartingLsn_(INT64_MAX)
    , referenceCount_(1)
    , logReaderType_(LogReaderType::Enum::Default)
    , startingRecordPosition_(UINT64_MAX)
    , readerName_()
{
    bool const result = readerName_.Concat(L"Default");
    ASSERT_IFNOT(
        result,
        "LogReaderRange : Failed to concatenate 'Default'"); // otherwise reader is too long
}

LogReaderRange::LogReaderRange(
    /* [in] */ std::int64_t fullcopyStartingLsn,
    /* [in] */ std::uint64_t startingRecordPosition,
    /* [in] */ KStringView const & readerName,
    /* [in] */ LogReaderType::Enum logReaderType)
    : KObject()
    , fullcopyStartingLsn_(fullcopyStartingLsn)
    , referenceCount_(1)
    , logReaderType_(logReaderType)
    , startingRecordPosition_(startingRecordPosition)
    , readerName_()
{
    bool const result = readerName_.Concat(readerName);

    ASSERT_IFNOT(
        result,
        "LogReaderRange : Failed to concatenate {0}",
        Data::Utilities::ToStringLiteral(readerName)); // otherwise reader is too long
}

LogReaderRange::LogReaderRange(/* [in] */ LogReaderRange && other)
    : fullcopyStartingLsn_(other.fullcopyStartingLsn_)
    , referenceCount_(other.referenceCount_)
    , logReaderType_(other.logReaderType_)
    , startingRecordPosition_(other.startingRecordPosition_)
    , readerName_(std::move(other.readerName_))
{
}

LogReaderRange::LogReaderRange(/* [in] */ LogReaderRange const & other)
    : fullcopyStartingLsn_(other.fullcopyStartingLsn_)
    , referenceCount_(other.referenceCount_)
    , logReaderType_(other.logReaderType_)
    , startingRecordPosition_(other.startingRecordPosition_)
    , readerName_(other.readerName_)
{
}

LogReaderRange & LogReaderRange::operator=(LogReaderRange const & other)
{
    if (this != &other)
    {
        fullcopyStartingLsn_ = other.fullcopyStartingLsn_;
        referenceCount_ = other.referenceCount_;
        logReaderType_ = other.logReaderType_;
        startingRecordPosition_ = other.startingRecordPosition_;
        readerName_ = other.readerName_;
    }

    return *this;
}

LogReaderRange const & LogReaderRange::DefaultLogReaderRange()
{
    return DefaultLogReaderRangeValue;
}

void LogReaderRange::AddRef()
{
    ASSERT_IFNOT(
        startingRecordPosition_ != UINT64_MAX,
        "LogReaderRange::AddRef : startingRecordPosition_ cannot be equal to MAXULONG64");

    ++referenceCount_;
}

int LogReaderRange::Release()
{
    ASSERT_IFNOT(
        startingRecordPosition_ != UINT64_MAX,
        "LogReaderRange::Release : startingRecordPosition_ cannot be equal to MAXULONG64");

    --referenceCount_;

    return referenceCount_;
}
