// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CopyTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;

NTSTATUS KeySizeEstimator::Create(
    __in KAllocator & allocator,
    __out SPtr & result)
{
    NTSTATUS status;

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

void KeySizeEstimator::SetInitialEstimate(__in LONG64 estimate)
{
    initialEstimate_ = estimate;
}

void KeySizeEstimator::AddKeySize(__in LONG64 totalSize, __in LONG64 count)
{
    initialEstimate_ = -1;
    totalSize_ += totalSize;
    numKeys_ += count;
}

LONG64 KeySizeEstimator::GetEstimatedKeySize()
{
    auto initial = initialEstimate_.load();
    if (initial != -1) return initial;

    auto count = numKeys_.load();
    return count > 0 ? totalSize_.load() / count : 0;
}