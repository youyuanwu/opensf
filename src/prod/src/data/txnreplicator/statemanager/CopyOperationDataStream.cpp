// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::StateManager;
using namespace ktl;

ktl::StatusCode CopyOperationDataStream::Create(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceType,
    /* [in] */ std::span<SerializableMetadata::CSPtr const> state,
    /* [in] */ FABRIC_REPLICA_ID targetReplicaId,
    /* [in] */ SerializationMode::Enum serailizationMode,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result)
{
    result = _new(NAMED_OPERATION_DATA_STREAM_TAG, allocator) CopyOperationDataStream(traceType, state, targetReplicaId, serailizationMode);

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

ktl::Awaitable<ktl::StatusCode> CopyOperationDataStream::GetNextAsync(
    /* [in] */ CancellationToken const& cancellationToken,
    /* [out] */ Data::Utilities::OperationData::CSPtr & result) noexcept
{
    KShared$ApiEntry();
   
    result = nullptr;
    if (checkpointOperationDataEnumerator_->MoveNext())
    {
        result = checkpointOperationDataEnumerator_->Current();
        currentIndex_++;
    }

    co_return STATUS_SUCCESS;
}

void CopyOperationDataStream::Dispose()
{
}

CopyOperationDataStream::CopyOperationDataStream(
    /* [in] */ Data::Utilities::PartitionedReplicaId const & traceType,
    /* [in] */ std::span<SerializableMetadata::CSPtr const> state,
    /* [in] */ FABRIC_REPLICA_ID targetReplicaId,
    /* [in] */ SerializationMode::Enum serailizationMode)
    : OperationDataStream()
    , PartitionedReplicaTraceComponent(traceType)
    , targetReplicaId_(targetReplicaId)
    , checkpointOperationDataEnumerator_(CheckpointFile::GetCopyData(traceType, state, targetReplicaId, serailizationMode, GetThisAllocator()))
{
}

CopyOperationDataStream::~CopyOperationDataStream()
{
}
