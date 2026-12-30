// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CopyTypes.h"

import std;
import opensf.common.tracing;
#define MERGEHELPER_TAG 'rpHM'

using namespace Data::TStore;

namespace
{
    void AppendFileId(std::vector<std::uint32_t>& ids, std::uint32_t id)
    {
        try { ids.push_back(id); }
        catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
    }
}

MergeHelper::MergeHelper()
    : mergePolicy_(MergePolicy::All)
{
    ktl::StatusCode status = FileCountMergeConfiguration::Create(this->GetThisAllocator(), fileCountMergeConfigurationSPtr_);
    Diagnostics::Validate(status);
    
    mergeFilesCountThreshold_ = DefaultMergeFilesCountThreshold;
    percentageOfInvalidEntriesPerFile_ = DefaultPercentageOfInvalidEntriesPerFile;
    percentageOfDeletedEntriesPerFile_ = DefaultPercentageOfDeletedEntriesPerFile;

    // File count merge policy
    NumberOfInvalidEntries = 0;

    // Size on disk merge policy
    SizeOnDiskThreshold = DefaultSizeForSizeOnDiskPolicy;
}

MergeHelper::~MergeHelper()
{
}

ktl::StatusCode
MergeHelper::Create(
    /* [in] */ KAllocator& allocator,
    /* [out] */ MergeHelper::SPtr& result)
{
    ktl::StatusCode status;

    SPtr output = _new(MERGEHELPER_TAG, allocator) MergeHelper();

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

ktl::Awaitable<bool> MergeHelper::ShouldMerge(
    /* [in] */ MetadataTable& mergeTable,
    /* [out] */ std::vector<std::uint32_t>& mergeList)
{
    mergeList.clear();
    if (mergeTable.Table->Count < MergeFilesCountThreshold)
    {
        co_return false;
    }

    if (IsMergePolicyEnabled(MergePolicy::FileCount))
    {
        bool hasVal = co_await ShouldMergeDueToFileCountPolicy(mergeTable, mergeList);

        if (hasVal)
        {
            co_return true;
        }
    }

    if (IsMergePolicyEnabled(MergePolicy::InvalidEntries) || IsMergePolicyEnabled(MergePolicy::DeletedEntries))
    {
        auto candidates = GetMergeList(mergeTable);
        if (candidates.size() >= MergeFilesCountThreshold)
        {
            mergeList = std::move(candidates);
            co_return true;
        }
    }

    if (IsMergePolicyEnabled(MergePolicy::SizeOnDisk))
    {
        bool shouldMerge = co_await ShouldMergeForSizeOnDiskPolicy(mergeTable);

        if (shouldMerge)
        {
            auto mergeTableEnumerator = mergeTable.Table->GetEnumerator();
            while (mergeTableEnumerator->MoveNext())
            {
                auto item = mergeTableEnumerator->Current();
                AppendFileId(mergeList, item.Key);
            }
            co_return true;
        }
    }

    co_return false;
}

std::vector<std::uint32_t> MergeHelper::GetMergeList(/* [in] */ MetadataTable& mergeTable)
{
    std::vector<std::uint32_t> mergeFileIds;

    bool invalidEntriesEnabled = IsMergePolicyEnabled(MergePolicy::InvalidEntries);
    bool deletedEntriesEnabled = IsMergePolicyEnabled(MergePolicy::DeletedEntries);

    auto mergeTableEnumerator = mergeTable.Table->GetEnumerator();
    while (mergeTableEnumerator->MoveNext())
    {
        auto item = mergeTableEnumerator->Current();
        if ((invalidEntriesEnabled && IsFileQualifiedForInvalidEntriesMergePolicy(item)) ||
            (deletedEntriesEnabled && IsFileQualifiedForDeletedEntriesMergePolicy(item)))
        {
            AppendFileId(mergeFileIds, item.Key);
        }
    }

    return mergeFileIds;
}

bool MergeHelper::IsFileQualifiedForInvalidEntriesMergePolicy(/* [in] */ Data::KeyValuePair<std::uint32_t, FileMetadata::SPtr> item)
{
    FileMetadata::SPtr fileMetadata = item.Value;

    // TODO: Fix the workaround below until item 5861402 is fixed.
    std::int64_t numValidEntries = fileMetadata->NumberOfValidEntries;
    if (numValidEntries < 0)
    {
        numValidEntries = 0;
    }

    std::int64_t numInvalidEntries = fileMetadata->TotalNumberOfEntries - numValidEntries;

    if (NumberOfInvalidEntries > 0)
    {
        if (numInvalidEntries >= NumberOfInvalidEntries)
        {
            return true;
        }
    }
    else
    {
        // Calculate percentage of invalid entries
        auto percentageOfInvalidEntries = static_cast<std::uint32_t>((numInvalidEntries * 100.0f) / fileMetadata->TotalNumberOfEntries);

        if (percentageOfInvalidEntries > percentageOfInvalidEntriesPerFile_)
        {
            return true;
        }
    }

    return false;
}

bool MergeHelper::IsFileQualifiedForDeletedEntriesMergePolicy(/* [in] */ Data::KeyValuePair<std::uint32_t, FileMetadata::SPtr> item)
{
    FileMetadata::SPtr fileMetadata = item.Value;
    std::int64_t numDeletedEntries = fileMetadata->NumberOfDeletedEntries;

    if (numDeletedEntries > 0)
    {
        auto percentageOfDeletedEntries = static_cast<std::uint32_t>((numDeletedEntries * 100.0f) / fileMetadata->TotalNumberOfEntries);

        if (percentageOfDeletedEntries > percentageOfDeletedEntriesPerFile_)
        {
            return true;
        }
    }

    return false;
}


ktl::Awaitable<bool> MergeHelper::ShouldMergeDueToFileCountPolicy(
    /* [in] */ MetadataTable& mergeTable,
    /* [out] */ std::vector<std::uint32_t>& filesToBeMerged)
{
    auto count = mergeTable.Table->Count;
    auto threshold = fileCountMergeConfigurationSPtr_->FileCountMergeThreshold;
    // If total number of checkpoint files is below the merge threshold, merge is not required.
    if (count < threshold)
    {
        co_return false;
    }

    std::array<std::vector<std::uint32_t>, FileCountMergeConfiguration::FileTypeCount> groups;

    auto enumeratorSPtr = mergeTable.Table->GetEnumerator();
    while(enumeratorSPtr->MoveNext())
    {
        auto currentItem = enumeratorSPtr->Current();
        std::uint32_t fileId = currentItem.Key;
        FileMetadata::SPtr fileMetadataSPtr = currentItem.Value;

        std::uint64_t fileSize = co_await fileMetadataSPtr->GetFileSizeAsync();

        std::uint32_t fileType = fileCountMergeConfigurationSPtr_->GetFileType(fileSize);
        KInvariant(fileType < groups.size());
        auto& fileIds = groups[fileType];
        AppendFileId(fileIds, fileId);
        if (fileIds.size() == fileCountMergeConfigurationSPtr_->FileCountMergeThreshold)
        {
            filesToBeMerged = std::move(fileIds);
            co_return true;
        }
    }

    co_return false;
}

ktl::Awaitable<bool> MergeHelper::ShouldMergeForSizeOnDiskPolicy(/* [in] */ MetadataTable& mergeTable)
{
    std::uint32_t numberOfDeltaDifferentialStates = 3;
    if (mergeTable.Table->Count < numberOfDeltaDifferentialStates)
    {
        co_return false;
    }

    std::uint64_t totalSize = 0;
    bool hasInvalidOrDeletedEntry = false;

    auto mergeTableEnumerator = mergeTable.Table->GetEnumerator();
    while (mergeTableEnumerator->MoveNext())
    {
        auto fileMetadata = mergeTableEnumerator->Current().Value;
        totalSize += co_await fileMetadata->GetFileSizeAsync();
        hasInvalidOrDeletedEntry |=
            (fileMetadata->NumberOfValidEntries != fileMetadata->TotalNumberOfEntries) ||
            (fileMetadata->NumberOfDeletedEntries > 0);
    }

    co_return (totalSize >= SizeOnDiskThreshold) && hasInvalidOrDeletedEntry;
}

bool MergeHelper::IsMergePolicyEnabled(/* [in] */ MergePolicy mergePolicy)
{
    std::uint32_t tmpMergePolicy = static_cast<std::uint32_t>(mergePolicy);
    return (static_cast<std::uint32_t>(CurrentMergePolicy) & tmpMergePolicy) == tmpMergePolicy;
}
