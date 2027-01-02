// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Naming
{
    class PagedPropertyInfoList : public Common::IFabricJsonSerializable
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

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ServiceModel::Constants::ContinuationToken, continuationToken_);
            fields.Field(ServiceModel::Constants::IsConsistent, isConsistent_);
            fields.Field(ServiceModel::Constants::Properties, properties_);
        }

    private:
        std::wstring continuationToken_;
        bool isConsistent_;
        std::vector<PropertyInfo> properties_;
    };
}
