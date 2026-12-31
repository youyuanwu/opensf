// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <cstddef>
#include <vector>
#include "Common/ScopedHeap.h"

export module opensf.api.conversion;
import std;

export namespace Api
{
    class ComConversionUtility
    {
    public:
        template <typename ServiceModelType, typename PublicType, typename PublicListType>
        static void ToPublicList(
            /* [in] */ Common::ScopedHeap &heap,
            /* [in] */ std::vector<ServiceModelType> const &list,
            /* [out] */ PublicListType &publicList)
        {
            auto itemCount = list.size();
            publicList.Count = static_cast<decltype(publicList.Count)>(itemCount);

            if (itemCount > 0)
            {
                auto items = heap.AddArray<PublicType>(itemCount);
                for (std::size_t i = 0; i < items.GetCount(); ++i)
                {
                    list[i].ToPublicApi(heap, items[i]);
                }

                publicList.Items = items.GetRawArray();
            }
            else
            {
                publicList.Items = nullptr;
            }
        }
    };
}
