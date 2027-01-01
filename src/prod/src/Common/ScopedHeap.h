// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <span>
#include <string>
#include <vector>
#include "Common/macro.h"
#include "Common/ReferencePointer.h"
#include "Common/RwLock.h"

namespace Common
{
    class ScopedHeap
    {
        DENY_COPY(ScopedHeap);

        struct ScopedHeapEntry
        {
            std::unique_ptr<std::byte[]> heapHead;
            std::byte * heapCurrent;
            std::size_t sizeRemain;
        };

    public:
        ScopedHeap();
        ~ScopedHeap();

        template<class TItem>
        ReferencePointer<TItem> AddItem()
        {
            return ReferencePointer<TItem>(static_cast<TItem *>(AllocateAligned(sizeof(TItem), alignof(TItem))));
        }   

        template<class TItem>
        std::span<TItem> AddArray(std::size_t count)
        {
            if (count > (std::numeric_limits<std::size_t>::max)() / sizeof(TItem))
            {
                throw std::bad_array_new_length();
            }
            return {static_cast<TItem *>(AllocateAligned(count * sizeof(TItem), alignof(TItem))), count};
        }

        wchar_t const * AddString(std::wstring const & s);
        wchar_t const * AddString(std::wstring const & s, bool nullIfEmpty);

        void * Allocate(std::size_t size);

    private:
        void * AllocateAligned(std::size_t size, std::size_t alignment);

        Common::RwLock lock_;
        static constexpr std::size_t allocateSizeDefault = 8000;
        std::vector<ScopedHeapEntry> scopedHeapList_;
    };
}
