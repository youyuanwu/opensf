#pragma once

#include <cstddef>
#include <map>
#include <string>
#include "ServiceModel/PublicApiList.h"

import opensf.fabrictypes;

namespace ServiceModel
{
    inline FABRIC_APPLICATION_PARAMETER_LIST * ToPublicApplicationParameters(
        Common::ScopedHeap & heap,
        std::map<std::wstring, std::wstring> const & parameters)
    {
        auto const count = CheckedPublicApiCount(parameters.size());
        auto list = heap.AddItem<FABRIC_APPLICATION_PARAMETER_LIST>();
        auto items = heap.AddArray<FABRIC_APPLICATION_PARAMETER>(count);
        std::size_t i = 0;
        for (auto const & [name, value] : parameters)
        {
            items[i].Name = heap.AddString(name);
            items[i].Value = heap.AddString(value);
            ++i;
        }
        list->Count = count;
        list->Items = items.GetRawArray();
        return list.GetRawPointer();
    }
}
