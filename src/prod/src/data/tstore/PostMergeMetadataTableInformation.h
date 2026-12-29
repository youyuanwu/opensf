// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

#define POSTMERGEMETADATAINFO_TAG 'psMI'

namespace Data
{
    namespace TStore
    {
        class PostMergeMetadataTableInformation
            : public KObject<PostMergeMetadataTableInformation>
            , public KShared<PostMergeMetadataTableInformation>
        {
            K_FORCE_SHARED(PostMergeMetadataTableInformation)

        public:
            static ktl::StatusCode Create(
                std::vector<std::uint32_t> deletedFileIds,
                FileMetadata::SPtr newMergedFileSPtr, // Can be null
                KAllocator & allocator,
                SPtr & result);

            std::vector<std::uint32_t> const DeletedFileIds;
            FileMetadata::SPtr const NewMergedFileSPtr;

        private:
            PostMergeMetadataTableInformation(std::vector<std::uint32_t> deletedFileIds, FileMetadata::SPtr newMergedFileSPtr);
        };
    }
}
