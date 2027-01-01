#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>
#include "Common/ScopedHeap.h"
#include "Common/Throw.h"
#include "Common/Win32Types.h"

namespace ServiceModel
{
    // For void exporters, report overflow before allocating a truncated SDK array.
    template<class TCount = std::uint32_t>
    TCount CheckedPublicApiCount(std::size_t size)
    {
        if (!std::in_range<TCount>(size))
        {
            THROW_SYSTEM_ERROR(Common::detail::ArithmeticOverflowError(), "Public API list count overflow");
        }
        return static_cast<TCount>(size);
    }

    template<class T, class TPublic>
    void ToPublicApiArray(
        Common::ScopedHeap & heap,
        std::vector<T> const & source,
        Common::Win32ULong & count,
        TPublic *& items)
    {
        auto const size = CheckedPublicApiCount(source.size());
        auto array = heap.AddArray<std::remove_const_t<TPublic>>(size);
        for (std::size_t i = 0; i < size; ++i)
        {
            source[i].ToPublicApi(heap, array[i]);
        }
        count = size;
        items = array.GetRawArray();
    }

    template<class T, class TList>
    void ToPublicApiListWithNullableItems(Common::ScopedHeap & heap, std::vector<T> const & source, TList & list)
    {
        if (source.empty())
        {
            list.Count = 0;
            list.Items = nullptr;
            return;
        }
        ToPublicApiArray(heap, source, list.Count, list.Items);
    }
}
