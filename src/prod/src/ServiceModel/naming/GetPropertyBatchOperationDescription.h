// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class GetPropertyBatchOperationDescription : public PropertyBatchOperationDescription
    {
        DENY_COPY(GetPropertyBatchOperationDescription);

    public:
        GetPropertyBatchOperationDescription()
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_GET)
            , includeValue_(false)
        {
        }

        GetPropertyBatchOperationDescription(
            std::wstring const & propertyName,
            bool includeValue)
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_GET, propertyName)
            , includeValue_(includeValue)
        {
        }

        virtual ~GetPropertyBatchOperationDescription() {};

        Common::ErrorCode Verify()
        {
            if (Kind == FABRIC_PROPERTY_BATCH_OPERATION_KIND_GET)
            {
                return Common::ErrorCode::Success();
            }
            return Common::ErrorCodeValue::InvalidArgument;
        }
        
        __declspec(property(get=get_IncludeValue)) bool IncludeValue;
        bool get_IncludeValue() const { return includeValue_; }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        bool includeValue_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "IncludeValue", &GetPropertyBatchOperationDescription::includeValue_});
    };

    using GetPropertyBatchOperationDescriptionSPtr = std::shared_ptr<GetPropertyBatchOperationDescription>;

    template<> class PropertyBatchOperationTypeActivator<FABRIC_PROPERTY_BATCH_OPERATION_KIND_GET>
    {
    public:
        static PropertyBatchOperationDescriptionSPtr CreateSPtr()
        {
            return std::make_shared<GetPropertyBatchOperationDescription>();
        }
    };
}
