// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CheckpointTypes.h"
#include "PostMergeMetadataTableInformation.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;

ktl::StatusCode PostMergeMetadataTableInformation::Create(
    std::vector<std::uint32_t> deletedFileIds,
    FileMetadata::SPtr newMergedFileSPtr, // Can be null
    KAllocator & allocator,
    SPtr & result)
{
    ktl::StatusCode status;
    SPtr output = _new(POSTMERGEMETADATAINFO_TAG, allocator) PostMergeMetadataTableInformation(
        std::move(deletedFileIds), std::move(newMergedFileSPtr));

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

PostMergeMetadataTableInformation::PostMergeMetadataTableInformation(
    std::vector<std::uint32_t> deletedFileIds,
    FileMetadata::SPtr newMergedFileSPtr)
    : DeletedFileIds(std::move(deletedFileIds)),
      NewMergedFileSPtr(std::move(newMergedFileSPtr))
{
}

PostMergeMetadataTableInformation::~PostMergeMetadataTableInformation()
{
}
