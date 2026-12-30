// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CopyTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;

ktl::StatusCode KeySizeEstimator::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result)
{
    ktl::StatusCode status;

    SPtr output = _new(KEY_SIZE_ESTIMATOR_TAG, allocator) KeySizeEstimator();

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

KeySizeEstimator::KeySizeEstimator() = default;

KeySizeEstimator::~KeySizeEstimator()
{
}

void KeySizeEstimator::SetInitialEstimate(/* [in] */ std::int64_t estimate)
{
    initialEstimate_ = estimate;
}

void KeySizeEstimator::AddKeySize(/* [in] */ std::int64_t totalSize, /* [in] */ std::int64_t count)
{
    initialEstimate_ = -1;
    totalSize_ += totalSize;
    numKeys_ += count;
}

std::int64_t KeySizeEstimator::GetEstimatedKeySize()
{
    auto initial = initialEstimate_.load();
    if (initial != -1) return initial;

    auto count = numKeys_.load();
    return count > 0 ? totalSize_.load() / count : 0;
}