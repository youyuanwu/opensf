// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/RwLock.h"

import std;
import opensf.store.diagnostics;

using namespace Common;
using namespace Store;

const std::size_t CopyStatistics::PartialCopyIndex = 0;
const std::size_t CopyStatistics::FullCopyIndex = 1;
const std::size_t CopyStatistics::FileStreamCopyIndex = 2;
const std::size_t CopyStatistics::FileStreamRebuildCopyIndex = 3;
const std::size_t CopyStatistics::FalseProgressIndex = 4;
const std::size_t CopyStatistics::StaleSecondaryIndex = 5;

CopyStatistics::CopyStatistics()
    : stats_()
    , statsLock_()
{
    stats_.resize(6);
    stats_[PartialCopyIndex] = 0;
    stats_[FullCopyIndex] = 0;
    stats_[FileStreamCopyIndex] = 0;
    stats_[FileStreamRebuildCopyIndex] = 0;
    stats_[FalseProgressIndex] = 0;
    stats_[StaleSecondaryIndex] = 0;
}

std::uint64_t CopyStatistics::OnPartialCopy()
{
    return IncrementCount(PartialCopyIndex);
}

std::uint64_t CopyStatistics::OnFullCopy()
{
    return IncrementCount(FullCopyIndex);
}

std::uint64_t CopyStatistics::OnFileStreamFullCopy()
{
    return IncrementCount(FileStreamCopyIndex);
}

std::uint64_t CopyStatistics::OnFileStreamRebuildFullCopy()
{
    return IncrementCount(FileStreamRebuildCopyIndex);
}

std::uint64_t CopyStatistics::OnFalseProgress()
{
    return IncrementCount(FalseProgressIndex);
}

std::uint64_t CopyStatistics::OnStaleSecondary()
{
    return IncrementCount(StaleSecondaryIndex);
}

std::uint64_t CopyStatistics::GetPartialCopyCount()
{
    return GetCount(PartialCopyIndex);
}

std::uint64_t CopyStatistics::GetFullCopyCount()
{
    return GetCount(FullCopyIndex);
}

std::uint64_t CopyStatistics::GetFileStreamFullCopyCount()
{
    return GetCount(FileStreamCopyIndex);
}

std::uint64_t CopyStatistics::GetFileStreamRebuildFullCopyCount()
{
    return GetCount(FileStreamRebuildCopyIndex);
}

std::uint64_t CopyStatistics::GetFalseProgressCount()
{
    return GetCount(FalseProgressIndex);
}

std::uint64_t CopyStatistics::GetStaleSecondaryCount()
{
    return GetCount(StaleSecondaryIndex);
}

std::uint64_t CopyStatistics::IncrementCount(std::size_t index)
{
    AcquireWriteLock lock(statsLock_);

    return ++stats_[index];
}

std::uint64_t CopyStatistics::GetCount(std::size_t index)
{
    AcquireReadLock lock(statsLock_);

    return stats_[index];
}
