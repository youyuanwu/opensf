// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data 
{
    namespace TStore
    {
        //todo: incomplete class, more work required.
        class FileCountMergeConfiguration : public KObject<FileCountMergeConfiguration>, public KShared<FileCountMergeConfiguration>
        {
            K_FORCE_SHARED(FileCountMergeConfiguration)

        public:
            static constexpr std::uint32_t FileTypeCount = 5;
            // 
            // File size threshold for a file to be considered very small: 1 MB
            // 
            static const std::uint64_t DefaultVerySmallFileSizeThreshold = 1024 * 1024;

            //
            // File size threshold for a file to be considered small: 16 MB
            //
            static const std::uint64_t DefaultSmallFileSizeThreshold = DefaultVerySmallFileSizeThreshold * 16;

            //
            // File size threshold for a file to be considered medium: 256 MB
            //
            static const std::uint64_t DefaultMediumFileSizeThreshold = DefaultSmallFileSizeThreshold * 16;

            //
            // File size threshold for a file to be considered large: 4 GB
            //
            static const std::uint64_t DefaultLargeFileSizeThreshold = DefaultMediumFileSizeThreshold * 16;

            static ktl::StatusCode Create(std::uint32_t mergeThreshold, KAllocator& allocator, SPtr& result);
            static ktl::StatusCode Create(KAllocator& allocator, SPtr& result);

            __declspec (property(get = get_fileCountMergeThreshold, put = set_fileCountMergeThreshold)) std::uint32_t FileCountMergeThreshold;
            std::uint32_t get_fileCountMergeThreshold() const
            {
                return fileCountMergeThreshold_;
            }

            void set_fileCountMergeThreshold(std::uint32_t count)
            {
                fileCountMergeThreshold_ = count;
            }

            std::uint32_t GetFileType(std::uint64_t fileSize);

            FileCountMergeConfiguration(std::uint32_t mergeThreshold);

        private:
            static const std::uint32_t DefaultMergeThreshold = 16;
            std::uint32_t fileCountMergeThreshold_;

        };

    }
}
