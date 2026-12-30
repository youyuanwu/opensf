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

INITIALIZE_SIZE_ESTIMATION(DeployedApplicationHealthStateChunkList)

DeployedApplicationHealthStateChunkList::DeployedApplicationHealthStateChunkList()
    : HealthStateChunkList()
    , items_()
{
}

DeployedApplicationHealthStateChunkList::DeployedApplicationHealthStateChunkList(
    uint32 totalCount,
    std::vector<DeployedApplicationHealthStateChunk> && items)
    : HealthStateChunkList(totalCount)
    , items_(move(items))
{
}

DeployedApplicationHealthStateChunkList::~DeployedApplicationHealthStateChunkList()
{
}

ErrorCode DeployedApplicationHealthStateChunkList::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_DEPLOYED_APPLICATION_HEALTH_STATE_CHUNK_LIST & publicDeployedApplicationHealthStateChunkList) const
{
    publicDeployedApplicationHealthStateChunkList.TotalCount = this->TotalCount;
    auto error = PublicApiHelper::ToPublicApiList<DeployedApplicationHealthStateChunk, FABRIC_DEPLOYED_APPLICATION_HEALTH_STATE_CHUNK, FABRIC_DEPLOYED_APPLICATION_HEALTH_STATE_CHUNK_LIST>(
        heap,
        items_,
        publicDeployedApplicationHealthStateChunkList);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}

Common::ErrorCode DeployedApplicationHealthStateChunkList::FromPublicApi(FABRIC_DEPLOYED_APPLICATION_HEALTH_STATE_CHUNK_LIST const * publicDeployedApplicationHealthStateChunkList)
{
    if (publicDeployedApplicationHealthStateChunkList == nullptr)
    {
        return ErrorCode::Success();
    }

    this->TotalCount = publicDeployedApplicationHealthStateChunkList->TotalCount;
    auto error = PublicApiHelper::FromPublicApiList<DeployedApplicationHealthStateChunk, FABRIC_DEPLOYED_APPLICATION_HEALTH_STATE_CHUNK_LIST>(publicDeployedApplicationHealthStateChunkList, items_);
    if (!error.IsSuccess()) { return error; }

    return ErrorCode::Success();
}
