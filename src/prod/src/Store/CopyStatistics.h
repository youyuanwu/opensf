// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Store
{
    class CopyStatistics
    {
    private:
        static const size_t PartialCopyIndex;
        static const size_t FullCopyIndex;
        static const size_t FileStreamCopyIndex;
        static const size_t FileStreamRebuildCopyIndex;
        static const size_t FalseProgressIndex;
        static const size_t StaleSecondaryIndex;

    public:
        CopyStatistics();

        std::uint64_t OnPartialCopy();
        std::uint64_t OnFullCopy();
        std::uint64_t OnFileStreamFullCopy();
        std::uint64_t OnFileStreamRebuildFullCopy();
        std::uint64_t OnFalseProgress();
        std::uint64_t OnStaleSecondary();

        std::uint64_t GetPartialCopyCount();
        std::uint64_t GetFullCopyCount();
        std::uint64_t GetFileStreamFullCopyCount();
        std::uint64_t GetFileStreamRebuildFullCopyCount();
        std::uint64_t GetFalseProgressCount();
        std::uint64_t GetStaleSecondaryCount();

    private:
        std::uint64_t IncrementCount(size_t index);
        std::uint64_t GetCount(size_t index);

        std::vector<std::uint64_t> stats_;
        Common::RwLock statsLock_;
    };
}
