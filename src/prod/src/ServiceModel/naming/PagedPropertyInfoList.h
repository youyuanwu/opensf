// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class PagedPropertyInfoList
    {
        DENY_COPY(PagedPropertyInfoList)

    public:
        PagedPropertyInfoList();

        PagedPropertyInfoList(
            EnumeratePropertiesResult && enumeratePropertiesResult,
            std::wstring && continuationToken,
            bool includeValues);

        __declspec(property(get=get_ContinuationToken)) std::wstring const & ContinuationToken;
        __declspec(property(get=get_IsConsistent)) bool IsConsistent;
        __declspec(property(get=get_Properties)) std::vector<PropertyInfo> const & Properties;

        std::wstring const & get_ContinuationToken() const { return continuationToken_; }
        bool get_IsConsistent() const { return isConsistent_; }
        std::vector<PropertyInfo> const & get_Properties() const { return properties_; }

    private:
        std::wstring continuationToken_;
        bool isConsistent_;
        std::vector<PropertyInfo> properties_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ContinuationToken", &PagedPropertyInfoList::continuationToken_,
            "IsConsistent", &PagedPropertyInfoList::isConsistent_,
            "Properties", &PagedPropertyInfoList::properties_};
    };
}
