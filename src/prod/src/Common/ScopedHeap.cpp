// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include <stddef.h>
#include "Common/RwLock.h"

import std;

namespace Common
{
    ScopedHeap::ScopedHeap() = default;
    ScopedHeap::~ScopedHeap() = default;

    void * ScopedHeap::Allocate(size_t size)
    {
        return AllocateAligned(size, alignof(std::max_align_t));
    }

    void * ScopedHeap::AllocateAligned(size_t size, size_t alignment)
    {
        auto take = [size, alignment](ScopedHeapEntry & entry) -> void *
        {
            void * result = entry.heapCurrent;
            if (!std::align(alignment, size, result, entry.sizeRemain)) { return nullptr; }
            entry.heapCurrent = static_cast<std::byte *>(result) + size;
            entry.sizeRemain -= size;
            return result;
        };

        Common::AcquireExclusiveLock acquire(lock_);

        for (auto & entry : scopedHeapList_)
        {
            if (auto result = take(entry)) { return result; }
        }

        auto const padding = alignment - 1;
        if (size > (std::numeric_limits<size_t>::max)() - padding) { throw std::bad_alloc(); }
        auto const allocateSize = std::max(allocateSizeDefault, size + padding);
        auto buffer = std::make_unique<std::byte[]>(allocateSize);
        auto * head = buffer.get();
        scopedHeapList_.push_back({std::move(buffer), head, allocateSize});
        return take(scopedHeapList_.back());
    }

    wchar_t const * ScopedHeap::AddString(std::wstring const & s)
    {
        return AddString(s, false);
    }

    wchar_t const * ScopedHeap::AddString(std::wstring const & s, bool nullIfEmpty)
    {
        if (nullIfEmpty && s.empty())
        {
            return nullptr;
        }
        
        size_t byteCount = (s.size() + 1) * sizeof(wchar_t);
        auto * result = static_cast<wchar_t *>(AllocateAligned(byteCount, alignof(wchar_t)));
        std::memcpy(result, s.c_str(), byteCount);
        
        return result;
    }
}
