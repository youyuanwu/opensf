// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>
#include "Common/ErrorCode.h"
#include "Common/ScopedHeap.h"
#include "Common/StringUtility.h"
#include "Common/Throw.h"
#include "Common/Win32Types.h"
import opensf.fabrictypes.internal;

namespace ServiceModel
{
    class PublicApiHelper
    {
    public:
        template<class TServiceModel, class TPublicApi, class TPublicApiList>
        static Common::ErrorCode ToPublicApiList(
            /* [in] */ Common::ScopedHeap & heap,
            std::vector<TServiceModel> const & list,
            /* [in][out] */ TPublicApiList & publicList)
        {
            if (!std::in_range<Common::Win32ULong>(list.size()))
            {
                return Common::ErrorCode::FromWin32Error(Common::detail::ArithmeticOverflowError().value());
            }
            auto const count = static_cast<Common::Win32ULong>(list.size());
            auto publicArray = heap.AddArray<TPublicApi>(count);
            for (std::size_t i = 0; i < count; ++i)
            {
                auto error = list[i].ToPublicApi(heap, publicArray[i]);
                if (!error.IsSuccess())
                {
                    return error;
                }
            }

            publicList.Count = count;
            publicList.Items = publicArray.GetRawArray();
            return Common::ErrorCode::Success();
        }

        template<class TServiceModel, class TPublicApiList>
        static Common::ErrorCode FromPublicApiList(
            /* [in] */ TPublicApiList const * publicList,
            /* [in][out] */ std::vector<TServiceModel> & list)
        {
            if (publicList == nullptr)
            {
                return Common::ErrorCode::Success();
            }

            auto publicItems = publicList->Items;
            std::uint32_t listCount = publicList->Count;
            list.clear();
            list.reserve(listCount);
            for (std::uint32_t i = 0; i < listCount; ++i)
            {
                TServiceModel listEntry;
                auto error = listEntry.FromPublicApi(publicItems[i]);
                if (!error.IsSuccess())
                {
                    return error;
                }

                list.push_back(std::move(listEntry));
            }

            return Common::ErrorCode::Success();
        }

        template<class TStringMap>
        static Common::ErrorCode ToPublicApiStringPairList(
            /* [in] */ Common::ScopedHeap & heap,
            /* [in] */ TStringMap const& stringMap,
            /* [out] */ FABRIC_STRING_PAIR_LIST & fabricStringPairList)
        {
            return ToPublicApiStringMap<TStringMap, FABRIC_STRING_PAIR_LIST>(
                heap,
                stringMap,
                fabricStringPairList);
        }


        template<class TStringMap, class TPublicApiList>
        static Common::ErrorCode ToPublicApiStringMap(
            /* [in] */ Common::ScopedHeap & heap,
            /* [in] */ TStringMap const& stringMap,
            /* [out] */ TPublicApiList & fabricStringPairList)
        {
            if (!std::in_range<Common::Win32ULong>(stringMap.size()))
            {
                return Common::ErrorCode::FromWin32Error(Common::detail::ArithmeticOverflowError().value());
            }
            auto const count = static_cast<Common::Win32ULong>(stringMap.size());

            fabricStringPairList.Count = count;
            fabricStringPairList.Items = nullptr;

            if (count > 0)
            {
                auto items = heap.AddArray<FABRIC_STRING_PAIR>(count);

                std::size_t i = 0;
                for (auto const & kvPair : stringMap)
                {
                    items[i].Name = heap.AddString(kvPair.first);
                    items[i].Value = heap.AddString(kvPair.second);

                    ++i;
                }

                fabricStringPairList.Items = items.GetRawArray();
            }

            return Common::ErrorCode::Success();
        }

        template<class TStringMap>
        static Common::ErrorCode FromPublicApiStringPairList(
            /* [in] */ FABRIC_STRING_PAIR_LIST const & fabricStringPairList,
            /* [out] */ TStringMap & stringMap)
        {
            return FromPublicApiStringMap<TStringMap, FABRIC_STRING_PAIR_LIST>(
                fabricStringPairList,
                stringMap);
        }

        template<class TStringMap, class TPublicApiList>
        static Common::ErrorCode FromPublicApiStringMap(
            /* [in] */ TPublicApiList const & fabricStringPairList,
            /* [out] */ TStringMap & stringMap)
        {
            for (std::uint32_t i = 0; i < fabricStringPairList.Count; ++i)
            {
                auto stringPair = fabricStringPairList.Items[i];

                std::wstring key;
                auto error = Common::StringUtility::LpcwstrToWstring2(stringPair.Name, true, key);
                if (!error.IsSuccess())
                {
                    return error;
                }

                std::wstring value;
                error = Common::StringUtility::LpcwstrToWstring2(stringPair.Value, true, value);
                if (!error.IsSuccess())
                {
                    return error;
                }

                stringMap.insert(std::make_pair(key, value));
            }

            return Common::ErrorCode::Success();
        }
    };
}
