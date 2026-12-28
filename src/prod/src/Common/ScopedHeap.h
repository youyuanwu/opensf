// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <string>
#include <vector>
#include "Common/macro.h"
#include "Common/ReferenceArray.h"
#include "Common/ReferencePointer.h"
#include "Common/RwLock.h"

namespace Common
{
    class ScopedHeap
    {
        DENY_COPY(ScopedHeap);

        struct ScopedHeapEntry
        {
            std::byte * heapHead;
            std::byte * heapCurrent;
            std::size_t sizeRemain;
        };

    public:
        ScopedHeap();
        ~ScopedHeap();

        template<class TItem>
        ReferencePointer<TItem> AddItem()
        {
            ReferencePointer<TItem> p(reinterpret_cast<TItem*>(Allocate(sizeof(TItem))));
            return p;
        }   

        template<class TItem>
        ReferenceArray<TItem> AddArray(std::size_t count)
        {
            ReferenceArray<TItem> a(count, reinterpret_cast<TItem*>(Allocate(count * sizeof(TItem))));
            return a;
        }

        wchar_t const * AddString(std::wstring const & s);
        wchar_t const * AddString(std::wstring const & s, bool nullIfEmpty);

        void * Allocate(std::size_t size);

    private:
        Common::RwLock lock_;
        static const std::size_t allocateSizeDefault = 8000;// A size based on our analysis, sync with jefchen, xunlu to change the value
        std::vector<ScopedHeapEntry> scopedHeapList_;
    };
}
