// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class PropertyBatchOperationDescription;
    using PropertyBatchOperationDescriptionSPtr = std::shared_ptr<PropertyBatchOperationDescription>;

    class PropertyBatchOperationDescription : public Common::IFabricJsonSerializable
    {
        DENY_COPY(PropertyBatchOperationDescription);

    public:
        PropertyBatchOperationDescription();

        explicit PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND kind);

        PropertyBatchOperationDescription(
            FABRIC_PROPERTY_BATCH_OPERATION_KIND kind,
            std::wstring const & propertyName);

        ~PropertyBatchOperationDescription();

        virtual Common::ErrorCode Verify();

        static PropertyBatchOperationDescriptionSPtr CreateSPtr(FABRIC_PROPERTY_BATCH_OPERATION_KIND kind);
        
        __declspec(property(get=get_Kind)) FABRIC_PROPERTY_BATCH_OPERATION_KIND const & Kind;
        __declspec(property(get=get_PropertyName)) std::wstring const & PropertyName;

        FABRIC_PROPERTY_BATCH_OPERATION_KIND const & get_Kind() const { return kind_; }
        std::wstring const & get_PropertyName() const { return propertyName_; }

        std::wstring && TakePropertyName() { return std::move(propertyName_); }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_base_fields);
        }

        JSON_TYPE_ACTIVATOR_METHOD(PropertyBatchOperationDescription, FABRIC_PROPERTY_BATCH_OPERATION_KIND, kind_, CreateSPtr)

    private:
        FABRIC_PROPERTY_BATCH_OPERATION_KIND kind_;
        std::wstring propertyName_;

    protected:
        static constexpr auto json_base_fields = std::tuple{
            "Kind", Common::JsonWireMember<&PropertyBatchOperationDescription::kind_>{},
            "PropertyName", &PropertyBatchOperationDescription::propertyName_};
    };

    template<FABRIC_PROPERTY_BATCH_OPERATION_KIND>
    class PropertyBatchOperationTypeActivator
    {
    public:
        static PropertyBatchOperationDescriptionSPtr CreateSPtr()
        {
            return std::make_shared<PropertyBatchOperationDescription>();
        }
    };
}
