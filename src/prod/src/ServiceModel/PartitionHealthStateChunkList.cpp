// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/IntegerTypes.h"

import std;
import opensf.common.error;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace std;
using namespace Common;
using namespace ServiceModel;

INITIALIZE_SIZE_ESTIMATION(PartitionHealthStateChunkList)

PartitionHealthStateChunkList::PartitionHealthStateChunkList()
    : HealthStateChunkList()
    , items_()
{
}

PartitionHealthStateChunkList::PartitionHealthStateChunkList(
    uint32 totalCount,
    std::vector<PartitionHealthStateChunk> && items)
    : HealthStateChunkList(totalCount)
    , items_(move(items))
{
}

PartitionHealthStateChunkList::~PartitionHealthStateChunkList()
{
}

ErrorCode PartitionHealthStateChunkList::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_PARTITION_HEALTH_STATE_CHUNK_LIST & publicPartitionHealthStateChunkList) const
{
    publicPartitionHealthStateChunkList.TotalCount = this->TotalCount;
    auto error = PublicApiHelper::ToPublicApiList<PartitionHealthStateChunk, FABRIC_PARTITION_HEALTH_STATE_CHUNK, FABRIC_PARTITION_HEALTH_STATE_CHUNK_LIST>(
        heap,
        items_,
        publicPartitionHealthStateChunkList);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}

Common::ErrorCode PartitionHealthStateChunkList::FromPublicApi(FABRIC_PARTITION_HEALTH_STATE_CHUNK_LIST const * publicPartitionHealthStateChunkList)
{
    if (publicPartitionHealthStateChunkList == nullptr)
    {
        return ErrorCode::Success();
    }

    this->TotalCount = publicPartitionHealthStateChunkList->TotalCount;
    auto error = PublicApiHelper::FromPublicApiList<PartitionHealthStateChunk, FABRIC_PARTITION_HEALTH_STATE_CHUNK_LIST>(publicPartitionHealthStateChunkList, items_);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}
