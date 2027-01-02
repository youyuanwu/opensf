// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class PropertyDescription
    {
    public:
        PropertyDescription()
            : propertyName_()
            , customTypeId_()
            , value_()
        {
        }

        PropertyDescription(
            std::wstring const & propertyName,
            PropertyValueDescriptionSPtr const & value)
            : propertyName_(propertyName)
            , customTypeId_()
            , value_(value)
        {
        }

        PropertyDescription(
            std::wstring const & propertyName,
            PropertyValueDescriptionSPtr const & value,
            std::wstring const & customTypeId)
            : propertyName_(propertyName)
            , customTypeId_(customTypeId)
            , value_(value)
        {
        }

        virtual ~PropertyDescription() {};

        Common::ErrorCode Verify()
        {
            return value_->Verify();
        }
        
        __declspec(property(get=get_PropertyName)) std::wstring const & PropertyName;
        __declspec(property(get=get_CustomTypeId)) std::wstring const & CustomTypeId;
        __declspec(property(get=get_Value)) PropertyValueDescriptionSPtr const & Value;

        std::wstring const & get_PropertyName() const { return propertyName_; }
        std::wstring const & get_CustomTypeId() const { return customTypeId_; }
        PropertyValueDescriptionSPtr const & get_Value() const { return value_; }

    private:
        std::wstring propertyName_;
        std::wstring customTypeId_;
        PropertyValueDescriptionSPtr value_;

    public:
        static constexpr auto json_fields = std::tuple{
            "PropertyName", &PropertyDescription::propertyName_,
            "CustomTypeId", &PropertyDescription::customTypeId_,
            "Value", Common::JsonConditionalMember<&PropertyDescription::value_,
                [](auto const & model) { return model.value_ != nullptr; }>{}};
    };
}
