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

INITIALIZE_SIZE_ESTIMATION(ApplicationHealthStateChunkList)

ApplicationHealthStateChunkList::ApplicationHealthStateChunkList()
    : HealthStateChunkList()
    , items_()
{
}

ApplicationHealthStateChunkList::ApplicationHealthStateChunkList(
    uint32 totalCount,
    std::vector<ApplicationHealthStateChunk> && items)
    : HealthStateChunkList(totalCount)
    , items_(move(items))
{
}

ApplicationHealthStateChunkList::~ApplicationHealthStateChunkList()
{
}

ErrorCode ApplicationHealthStateChunkList::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_APPLICATION_HEALTH_STATE_CHUNK_LIST & publicApplicationHealthStateChunkList) const
{
    publicApplicationHealthStateChunkList.TotalCount = this->TotalCount;
    auto error = PublicApiHelper::ToPublicApiList<ApplicationHealthStateChunk, FABRIC_APPLICATION_HEALTH_STATE_CHUNK, FABRIC_APPLICATION_HEALTH_STATE_CHUNK_LIST>(
        heap,
        items_,
        publicApplicationHealthStateChunkList);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}

Common::ErrorCode ApplicationHealthStateChunkList::FromPublicApi(FABRIC_APPLICATION_HEALTH_STATE_CHUNK_LIST const * publicApplicationHealthStateChunkList)
{
    if (publicApplicationHealthStateChunkList == nullptr)
    {
        return ErrorCode::Success();
    }

    this->TotalCount = publicApplicationHealthStateChunkList->TotalCount;
    auto error = PublicApiHelper::FromPublicApiList<ApplicationHealthStateChunk, FABRIC_APPLICATION_HEALTH_STATE_CHUNK_LIST>(publicApplicationHealthStateChunkList, items_);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}
