// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

namespace Data 
{
    namespace TStore
    {
        class MergeHelper : public KObject<MergeHelper>, public KShared<MergeHelper>
        {
            K_FORCE_SHARED(MergeHelper)

        public:
            static ktl::StatusCode
                Create(
                    /* [in] */ KAllocator& Allocator,
                    /* [out] */ MergeHelper::SPtr& Result);

            ktl::Awaitable<bool> ShouldMerge(
                /* [in] */ MetadataTable& mergeTable,
                /* [out] */ std::vector<std::uint32_t>& mergeList);

            //
            // Determine which file ids to merge.
            //
            std::vector<std::uint32_t> GetMergeList(/* [in] */ MetadataTable & mergeTable);

            //
            // Get or set the file count for merge.
            // Exposed for testability only.
            //
            __declspec (property(get = get_mergeFilesCountThreshold, put = set_mergeFilesCountThreshold)) std::uint32_t MergeFilesCountThreshold;
            std::uint32_t get_mergeFilesCountThreshold() const
            {
                return mergeFilesCountThreshold_;
            }
            void set_mergeFilesCountThreshold(/* [in] */ std::uint32_t value)
            {
                mergeFilesCountThreshold_ = value;
            }

            //
            // Get or sets the percentage of invalid entries that will result in merge.
            // Exposed for testability only.
            //
            __declspec (property(get = get_percentageOfInvalidEntriesPerFile, put = set_percentageOfInvalidEntriesPerFile)) std::uint32_t PercentageOfInvalidEntriesPerFile;
            std::uint32_t get_percentageOfInvalidEntriesPerFile() const
            {
                return percentageOfInvalidEntriesPerFile_;
            }
            void set_percentageOfInvalidEntriesPerFile(/* [in] */ std::uint32_t value)
            {
                percentageOfInvalidEntriesPerFile_ = value;
            }

            //
            // Gets or sets the percentage of deleted entries that will result in merge
            //
            __declspec(property(get = get_PercentageOfDeletedEntriesPerFile, put = set_percentageOfDeletedEntriesPerFile)) std::uint32_t PercentageOfDeletedEntriesPerFile;
            std::uint32_t get_percentageOfDeletedEntriesPerFile() const
            {
                return percentageOfDeletedEntriesPerFile_;
            }
            void set_percentageOfDeletedEntriesPerFile(/* [in] */ std::uint32_t value)
            {
                percentageOfDeletedEntriesPerFile_ = value;
            }

            // Exposed for testability only.
            __declspec (property(get = get_FileCountMergeConfiguration, put = set_FileCountMergeConfiguration)) FileCountMergeConfiguration::SPtr FileCountMergeConfigurationSPtr;
            FileCountMergeConfiguration::SPtr get_FileCountMergeConfiguration()
            {
                return fileCountMergeConfigurationSPtr_;
            }

            void set_FileCountMergeConfiguration(/* [in] */ FileCountMergeConfiguration & config)
            {
                fileCountMergeConfigurationSPtr_ = &config;
            }

            // Default is zero.
            std::uint32_t NumberOfInvalidEntries;

            std::uint64_t SizeOnDiskThreshold;

            // Gets the Merge Policy
            __declspec (property(get = get_mergePolicy, put = set_mergePolicy)) MergePolicy CurrentMergePolicy;
            MergePolicy get_mergePolicy() const
            {
                return mergePolicy_;
            }

            void set_mergePolicy(/* [in] */ MergePolicy value)
            {
                mergePolicy_ = value;
            }

        
        private:
            ktl::Awaitable<bool> ShouldMergeDueToFileCountPolicy(
                /* [in] */ MetadataTable& mergeTable,
                /* [out] */ std::vector<std::uint32_t>& filesToBeMerged);

            ktl::Awaitable<bool> ShouldMergeForSizeOnDiskPolicy(/* [in] */ MetadataTable& mergeTable);

            bool IsFileQualifiedForInvalidEntriesMergePolicy(/* [in] */ Data::KeyValuePair<std::uint32_t, FileMetadata::SPtr> item);
            bool IsFileQualifiedForDeletedEntriesMergePolicy(/* [in] */ Data::KeyValuePair<std::uint32_t, FileMetadata::SPtr> item);

            bool IsMergePolicyEnabled(/* [in] */ MergePolicy mergePolicy);

            // Approximate size, 200 MB, of a typical unmerged checkpoint file.
            static const std::int64_t ApproxCheckpointFileSize = 200LL << 20;

            //
            // Default file count threshold for invalid entries merge policy.
            //
            static const std::uint32_t DefaultMergeFilesCountThreshold = 3;

            //
            // Default unutilization threshold for invalid entries merge policy.
            //
            static const std::uint32_t DefaultPercentageOfInvalidEntriesPerFile = 33;

            //
            // Default threshold for percentage of deleted entries for a file to be considered for merge.
            //
            static const std::uint32_t DefaultPercentageOfDeletedEntriesPerFile = 33;

            // Default threshold, ~30 200MB files = 6GB, for total size on disk for Size on Disk Merge Policy to be triggered.
            static const std::int64_t DefaultSizeForSizeOnDiskPolicy = 30 * ApproxCheckpointFileSize;

            // Gets or sets the file count merge configuration.  File count merge configruation.
            FileCountMergeConfiguration::SPtr fileCountMergeConfigurationSPtr_;

            //
            // Invalid Entries Merge Policy Configuration
            //
            std::uint32_t mergeFilesCountThreshold_;
            std::uint32_t percentageOfInvalidEntriesPerFile_;
            std::uint32_t percentageOfDeletedEntriesPerFile_;

            MergePolicy mergePolicy_;

        };
    }
}
