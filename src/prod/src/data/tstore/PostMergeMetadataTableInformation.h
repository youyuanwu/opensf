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
            static NTSTATUS Create(
                std::vector<ULONG32> deletedFileIds,
                __in FileMetadata::SPtr newMergedFileSPtr, // Can be null
                __in KAllocator & allocator,
                __out SPtr & result);

            std::vector<ULONG32> const DeletedFileIds;
            FileMetadata::SPtr const NewMergedFileSPtr;

        private:
            PostMergeMetadataTableInformation(std::vector<ULONG32> deletedFileIds, FileMetadata::SPtr newMergedFileSPtr);
        };
    }
}
