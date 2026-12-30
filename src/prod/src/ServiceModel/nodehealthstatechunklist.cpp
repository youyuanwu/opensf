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

INITIALIZE_SIZE_ESTIMATION(NodeHealthStateChunkList)

NodeHealthStateChunkList::NodeHealthStateChunkList()
    : HealthStateChunkList()
    , items_()
{
}

NodeHealthStateChunkList::NodeHealthStateChunkList(
    uint32 totalCount,
    std::vector<NodeHealthStateChunk> && items)
    : HealthStateChunkList(totalCount)
    , items_(move(items))
{
}

NodeHealthStateChunkList::~NodeHealthStateChunkList()
{
}

ErrorCode NodeHealthStateChunkList::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [in][out] */ FABRIC_NODE_HEALTH_STATE_CHUNK_LIST & publicNodeHealthStateChunkList) const
{
    publicNodeHealthStateChunkList.TotalCount = this->TotalCount;
    auto error = PublicApiHelper::ToPublicApiList<NodeHealthStateChunk, FABRIC_NODE_HEALTH_STATE_CHUNK, FABRIC_NODE_HEALTH_STATE_CHUNK_LIST>(
        heap,
        items_,
        publicNodeHealthStateChunkList);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}

Common::ErrorCode NodeHealthStateChunkList::FromPublicApi(FABRIC_NODE_HEALTH_STATE_CHUNK_LIST const * publicNodeHealthStateChunkList)
{
    if (publicNodeHealthStateChunkList == nullptr)
    {
        return ErrorCode::Success();
    }

    this->TotalCount = publicNodeHealthStateChunkList->TotalCount;
    auto error = PublicApiHelper::FromPublicApiList<NodeHealthStateChunk, FABRIC_NODE_HEALTH_STATE_CHUNK_LIST>(publicNodeHealthStateChunkList, items_);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}
