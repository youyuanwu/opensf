// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class CheckValuePropertyBatchOperationDescription : public PropertyBatchOperationDescription
    {
        DENY_COPY(CheckValuePropertyBatchOperationDescription);

    public:
        CheckValuePropertyBatchOperationDescription()
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_VALUE)
            , value_()
        {
        }

        CheckValuePropertyBatchOperationDescription(
            std::wstring const & propertyName,
            PropertyValueDescriptionSPtr && value)
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_VALUE, propertyName)
            , value_(std::move(value))
        {
        }

        virtual ~CheckValuePropertyBatchOperationDescription() {};

        Common::ErrorCode Verify()
        {
            if (Kind == FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_VALUE && value_ != nullptr)
            {
                return Common::ErrorCode::Success();
            }
            return Common::ErrorCodeValue::InvalidArgument;
        }
        
        __declspec(property(get=get_Value)) PropertyValueDescriptionSPtr const & Value;
        PropertyValueDescriptionSPtr const & get_Value() const { return value_; }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        PropertyValueDescriptionSPtr value_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "Value", Common::JsonConditionalMember<&CheckValuePropertyBatchOperationDescription::value_,
                [](auto const & model) { return model.value_ != nullptr; }>{}});
    };

    using CheckValuePropertyBatchOperationDescriptionSPtr = std::shared_ptr<CheckValuePropertyBatchOperationDescription>;

    template<> class PropertyBatchOperationTypeActivator<FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_VALUE>
    {
    public:
        static PropertyBatchOperationDescriptionSPtr CreateSPtr()
        {
            return std::make_shared<CheckValuePropertyBatchOperationDescription>();
        }
    };
}
