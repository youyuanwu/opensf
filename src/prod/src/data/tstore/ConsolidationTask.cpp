// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"
#include "PostMergeMetadataTableInformation.h"
#include "ConsolidationTask.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;

ktl::StatusCode ConsolidationTask::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result)
{
    ktl::StatusCode status;

    SPtr output = _new(CONSOLIDATION_TASK_TAG, allocator) ConsolidationTask();

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ConsolidationTask::ConsolidationTask()
{
}

ConsolidationTask::~ConsolidationTask()
{
}

ktl::Awaitable<PostMergeMetadataTableInformation::SPtr> ConsolidationTask::RunAsync()
{
    PostMergeMetadataTableInformation::SPtr postMergeInfo =  co_await awaitable_;
    co_return postMergeInfo;
}
