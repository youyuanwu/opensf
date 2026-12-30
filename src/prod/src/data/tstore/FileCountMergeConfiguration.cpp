// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"

import std;
import opensf.common.tracing;
#define FileCountMergeConfiguration_Tag 'cmCF'

using namespace Data::TStore;

ktl::StatusCode
FileCountMergeConfiguration::Create(/* [in] */ std::uint32_t mergeThreshold, /* [in] */ KAllocator& allocator, /* [out] */ SPtr & result)
{
    ktl::StatusCode status;

    SPtr output = _new(FileCountMergeConfiguration_Tag, allocator) FileCountMergeConfiguration(mergeThreshold);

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

ktl::StatusCode
FileCountMergeConfiguration::Create(/* [in] */ KAllocator& allocator, /* [out] */ SPtr& result)
{
    return FileCountMergeConfiguration::Create(DefaultMergeThreshold, allocator, result);
}

FileCountMergeConfiguration::FileCountMergeConfiguration(/* [in] */ std::uint32_t mergeThreshold) : fileCountMergeThreshold_(mergeThreshold)
{
}

FileCountMergeConfiguration::~FileCountMergeConfiguration()
{
}

std::uint32_t FileCountMergeConfiguration::GetFileType(/* [in] */ std::uint64_t fileSize)
{
    if (fileSize < DefaultVerySmallFileSizeThreshold)
    {
        return 0;
    }

    if (fileSize < DefaultSmallFileSizeThreshold)
    {
        return 1;
    }

    if (fileSize < DefaultMediumFileSizeThreshold)
    {
        return 2;
    }

    if (fileSize < DefaultLargeFileSizeThreshold)
    {
        return 3;
    }

    return 4;
}
