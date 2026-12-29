// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LoggingReplicator;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;
using namespace Data::Utilities;

LoggedRecords::LoggedRecords(
    LogRecord & record,
    ktl::StatusCode logError)
    : KShared()
    , KObject()
    , logError_(logError)
    , records_(GetThisAllocator())
{
    THROW_ON_CONSTRUCTOR_FAILURE(records_);
    ktl::StatusCode status = records_.Append(&record);
    THROW_ON_FAILURE(status);
}

LoggedRecords::LoggedRecords(KArray<LogRecord::SPtr> const & records)
    : KShared()
    , KObject()
    , logError_(STATUS_SUCCESS)
    , records_(records)
{
    THROW_ON_CONSTRUCTOR_FAILURE(records_);
}

LoggedRecords::LoggedRecords(
    KArray<LogRecord::SPtr> const & records,
    ktl::StatusCode logError)
    : KShared()
    , KObject()
    , logError_(logError)
    , records_(records)
{
    THROW_ON_CONSTRUCTOR_FAILURE(records_);
}

LoggedRecords::~LoggedRecords()
{
}

LoggedRecords::SPtr LoggedRecords::Create(
    LogRecord & record,
    ktl::StatusCode logError,
    KAllocator & allocator)
{
    LoggedRecords* pointer = _new(LOGGEDRECORDS_TAG, allocator) LoggedRecords(
        record, 
        logError);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return LoggedRecords::SPtr(pointer);
}

LoggedRecords::SPtr LoggedRecords::Create(
    KArray<LogRecord::SPtr> const & records,
    KAllocator & allocator)
{ 
    LoggedRecords* pointer = _new(LOGGEDRECORDS_TAG, allocator) LoggedRecords(records);
    THROW_ON_ALLOCATION_FAILURE(pointer);
    return LoggedRecords::SPtr(pointer);
}

LoggedRecords::CSPtr LoggedRecords::Create(
    KArray<LogRecord::SPtr> const & records,
    ktl::StatusCode logError,
    KAllocator & allocator)
{ 
    LoggedRecords * pointer = _new(LOGGEDRECORDS_TAG, allocator) LoggedRecords(
        records, 
        logError);

    THROW_ON_ALLOCATION_FAILURE(pointer);
    return LoggedRecords::CSPtr(pointer);
}

void LoggedRecords::Add(LoggedRecords const & records)
{
    for (std::uint32_t i = 0; i < records.Count; i++)
    {
        ktl::StatusCode status = records_.Append(records[i]);
        THROW_ON_FAILURE(status);
    }
}

void LoggedRecords::Clear()
{
    records_.Clear();
}
