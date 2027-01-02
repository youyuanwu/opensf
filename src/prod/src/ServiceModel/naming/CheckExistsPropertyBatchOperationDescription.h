// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class CheckExistsPropertyBatchOperationDescription : public PropertyBatchOperationDescription
    {
        DENY_COPY(CheckExistsPropertyBatchOperationDescription);

    public:
        CheckExistsPropertyBatchOperationDescription()
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_EXISTS)
            , exists_(false)
        {
        }

        CheckExistsPropertyBatchOperationDescription(
            std::wstring const & propertyName,
            bool const & exists)
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_EXISTS, propertyName)
            , exists_(exists)
        {
        }

        virtual ~CheckExistsPropertyBatchOperationDescription() {};

        Common::ErrorCode Verify()
        {
            if (Kind == FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_EXISTS)
            {
                return Common::ErrorCode::Success();
            }
            return Common::ErrorCodeValue::InvalidArgument;
        }
        
        __declspec(property(get=get_Exists)) bool Exists;
        bool get_Exists() const { return exists_; }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        bool exists_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "Exists", &CheckExistsPropertyBatchOperationDescription::exists_});
    };

    using CheckExistsPropertyBatchOperationDescriptionSPtr = std::shared_ptr<CheckExistsPropertyBatchOperationDescription>;

    template<> class PropertyBatchOperationTypeActivator<FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_EXISTS>
    {
    public:
        static PropertyBatchOperationDescriptionSPtr CreateSPtr()
        {
            return std::make_shared<CheckExistsPropertyBatchOperationDescription>();
        }
    };
}
