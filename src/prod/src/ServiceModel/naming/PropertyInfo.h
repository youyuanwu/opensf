// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class PropertyInfo
    {
    public:
        PropertyInfo();

        explicit PropertyInfo(NamePropertyMetadataResult && metadata);

        PropertyInfo(
            PropertyValueDescriptionSPtr value,
            NamePropertyMetadataResult && metadata,
            bool includeValues);

        PropertyInfo(PropertyInfo && other);

        ~PropertyInfo();

        static PropertyInfo Create(NamePropertyResult && nameProperty, bool includeValues);

        __declspec(property(get=get_Name)) std::wstring const & Name;
        __declspec(property(get=get_Value)) PropertyValueDescriptionSPtr const & Value;
        __declspec(property(get=get_IncludeValues)) bool IncludeValues;

        std::wstring const & get_Name() const { return name_; }
        PropertyValueDescriptionSPtr const & get_Value() const { return value_; }
        bool get_IncludeValues() const { return includeValues_; }

    private:
        std::wstring name_;
        PropertyValueDescriptionSPtr value_;
        NamePropertyMetadataResult metadata_;
        bool includeValues_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &PropertyInfo::name_,
            "Value", Common::JsonConditionalMember<&PropertyInfo::value_,
                [](auto const & model) { return model.includeValues_ && model.value_ != nullptr; }>{},
            "Metadata", &PropertyInfo::metadata_};
    };

}
