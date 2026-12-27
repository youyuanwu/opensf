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
    ScopedHeap::ScopedHeap()
        : scopedHeapList_(), lock_()
    {
    }

    ScopedHeap::~ScopedHeap()
    {
        for (auto & entry : scopedHeapList_)
        {
            delete[] entry.heapHead;
            entry.heapHead = nullptr;
            entry.heapCurrent = nullptr;
            entry.sizeRemain = 0;
        }
    }

    void * ScopedHeap::Allocate(size_t size)
    {
        std::byte * result = nullptr;
        Common::AcquireExclusiveLock acquire(lock_);

        for (auto & entry : scopedHeapList_)
        {
            if (entry.sizeRemain >= size)
            {
                result = entry.heapCurrent;
                entry.heapCurrent += size;
                entry.sizeRemain -= size;

                return result;
            }
        }

        size_t allocateSize = (size > allocateSizeDefault) ? allocateSizeDefault + size : allocateSizeDefault;

        std::byte * buffer = new std::byte[allocateSize]();

        ScopedHeapEntry entry;
        entry.heapHead = buffer;
        entry.heapCurrent = buffer + size;
        entry.sizeRemain = allocateSize - size;
        scopedHeapList_.push_back(entry);

        result = buffer;
        
        return result;
    }

    wchar_t const * ScopedHeap::AddString(std::wstring const & s)
    {
        return AddString(s, false);
    }

    wchar_t const * ScopedHeap::AddString(std::wstring const & s, bool nullIfEmpty)
    {
        wchar_t * result = nullptr;
        if (nullIfEmpty && s.empty())
        {
            return result;
        }
        
        size_t byteCount = (s.size() + 1) * sizeof(wchar_t);
        result = reinterpret_cast<wchar_t*>(Allocate(byteCount));
        if (result != nullptr)
        {
            std::memcpy(result, s.c_str(), byteCount);
        }
        
        return result;
    }
}
