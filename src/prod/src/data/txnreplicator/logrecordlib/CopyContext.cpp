// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "CopyTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::LogRecordLib;
using namespace TxnReplicator;
using namespace Data::Utilities;

CopyContext::CopyContext(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ std::int64_t replicaId,
    /* [in] */ ProgressVector & progressVector,
    /* [in] */ IndexingLogRecord const & logHeadRecord,
    /* [in] */ std::int64_t logTailLsn,
    /* [in] */ std::int64_t latestRecoveredAtomicRedoOperationLsn,
    /* [in] */ KAllocator & allocator)
    : OperationDataStream()
    , PartitionedReplicaTraceComponent(traceId)
    , isDone_(false)
{
    BinaryWriter bw(allocator);

    bw.Write(replicaId);
    progressVector.Write(bw);
    bw.Write(logHeadRecord.CurrentEpoch.DataLossVersion);
    bw.Write(logHeadRecord.CurrentEpoch.ConfigurationVersion);
    bw.Write(logHeadRecord.Lsn);
    bw.Write(logTailLsn);
    bw.Write(latestRecoveredAtomicRedoOperationLsn);

    auto data = OperationData::Create(allocator);
    data->Append(*bw.GetBuffer(0));
    copyData_ = data.RawPtr();
}

CopyContext::~CopyContext()
{
}

CopyContext::SPtr CopyContext::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ std::int64_t replicaId,
    /* [in] */ ProgressVector & progressVector,
    /* [in] */ IndexingLogRecord const & logHeadRecord,
    /* [in] */ std::int64_t logTailLsn,
    /* [in] */ std::int64_t latestRecoveredAtomicRedoOperationLsn,
    /* [in] */ KAllocator & allocator)
{
    CopyContext * pointer = _new(COPYCONTEXT_TAG, allocator) CopyContext(
        traceId, 
        replicaId, 
        progressVector, 
        logHeadRecord, 
        logTailLsn, 
        latestRecoveredAtomicRedoOperationLsn, 
        allocator);
    
    THROW_ON_ALLOCATION_FAILURE(pointer);
    return CopyContext::SPtr(pointer);
}

void CopyContext::Dispose()
{
}

Awaitable<ktl::StatusCode> CopyContext::GetNextAsync(
    /* [in] */ CancellationToken const & cancellationToken,
    /* [out] */ OperationData::CSPtr & result) noexcept
{
    result = (isDone_) ? nullptr : copyData_;
    isDone_ = true;

    co_await suspend_never{};
    co_return STATUS_SUCCESS;
}
