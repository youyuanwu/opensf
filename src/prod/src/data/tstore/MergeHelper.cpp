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
    void AppendFileId(std::vector<ULONG32>& ids, ULONG32 id)
    {
        try { ids.push_back(id); }
        catch (std::bad_alloc const&) { throw ktl::Exception(STATUS_INSUFFICIENT_RESOURCES); }
    }
}

MergeHelper::MergeHelper()
    : mergePolicy_(MergePolicy::All)
{
    NTSTATUS status = FileCountMergeConfiguration::Create(this->GetThisAllocator(), fileCountMergeConfigurationSPtr_);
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

NTSTATUS
MergeHelper::Create(
    __in KAllocator& allocator,
    __out MergeHelper::SPtr& result)
{
    NTSTATUS status;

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
    __in MetadataTable& mergeTable, 
    __out std::vector<ULONG32>& mergeList)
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

std::vector<ULONG32> MergeHelper::GetMergeList(__in MetadataTable& mergeTable)
{
    std::vector<ULONG32> mergeFileIds;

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

bool MergeHelper::IsFileQualifiedForInvalidEntriesMergePolicy(__in Data::KeyValuePair<ULONG32, FileMetadata::SPtr> item)
{
    FileMetadata::SPtr fileMetadata = item.Value;

    // TODO: Fix the workaround below until item 5861402 is fixed.
    LONG64 numValidEntries = fileMetadata->NumberOfValidEntries;
    if (numValidEntries < 0)
    {
        numValidEntries = 0;
    }

    LONG64 numInvalidEntries = fileMetadata->TotalNumberOfEntries - numValidEntries;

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
        auto percentageOfInvalidEntries = static_cast<ULONG32>((numInvalidEntries * 100.0f) / fileMetadata->TotalNumberOfEntries);

        if (percentageOfInvalidEntries > percentageOfInvalidEntriesPerFile_)
        {
            return true;
        }
    }

    return false;
}

bool MergeHelper::IsFileQualifiedForDeletedEntriesMergePolicy(__in Data::KeyValuePair<ULONG32, FileMetadata::SPtr> item)
{
    FileMetadata::SPtr fileMetadata = item.Value;
    LONG64 numDeletedEntries = fileMetadata->NumberOfDeletedEntries;

    if (numDeletedEntries > 0)
    {
        auto percentageOfDeletedEntries = static_cast<ULONG32>((numDeletedEntries * 100.0f) / fileMetadata->TotalNumberOfEntries);

        if (percentageOfDeletedEntries > percentageOfDeletedEntriesPerFile_)
        {
            return true;
        }
    }

    return false;
}


ktl::Awaitable<bool> MergeHelper::ShouldMergeDueToFileCountPolicy(
    __in MetadataTable& mergeTable, 
    __out std::vector<ULONG32>& filesToBeMerged)
{
    auto count = mergeTable.Table->Count;
    auto threshold = fileCountMergeConfigurationSPtr_->FileCountMergeThreshold;
    // If total number of checkpoint files is below the merge threshold, merge is not required.
    if (count < threshold)
    {
        co_return false;
    }

    std::array<std::vector<ULONG32>, FileCountMergeConfiguration::FileTypeCount> groups;

    auto enumeratorSPtr = mergeTable.Table->GetEnumerator();
    while(enumeratorSPtr->MoveNext())
    {
        auto currentItem = enumeratorSPtr->Current();
        ULONG32 fileId = currentItem.Key;
        FileMetadata::SPtr fileMetadataSPtr = currentItem.Value;

        ULONG64 fileSize = co_await fileMetadataSPtr->GetFileSizeAsync();

        ULONG32 fileType = fileCountMergeConfigurationSPtr_->GetFileType(fileSize);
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

ktl::Awaitable<bool> MergeHelper::ShouldMergeForSizeOnDiskPolicy(__in MetadataTable& mergeTable)
{
    ULONG numberOfDeltaDifferentialStates = 3;
    if (mergeTable.Table->Count < numberOfDeltaDifferentialStates)
    {
        co_return false;
    }

    ULONG64 totalSize = 0;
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

bool MergeHelper::IsMergePolicyEnabled(__in MergePolicy mergePolicy)
{
    ULONG32 tmpMergePolicy = static_cast<ULONG32>(mergePolicy);
    return (static_cast<ULONG32>(CurrentMergePolicy) & tmpMergePolicy) == tmpMergePolicy;
}
