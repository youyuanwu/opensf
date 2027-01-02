// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Naming
{
    class CheckSequencePropertyBatchOperationDescription : public PropertyBatchOperationDescription
    {
        DENY_COPY(CheckSequencePropertyBatchOperationDescription);

    public:
        CheckSequencePropertyBatchOperationDescription()
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_SEQUENCE)
            , sequenceNumber_(FABRIC_INVALID_SEQUENCE_NUMBER)
        {
        }

        CheckSequencePropertyBatchOperationDescription(
            std::wstring const & propertyName,
            std::int64_t sequenceNumber)
            : PropertyBatchOperationDescription(FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_SEQUENCE, propertyName)
            , sequenceNumber_(sequenceNumber)
        {
        }

        virtual ~CheckSequencePropertyBatchOperationDescription() {};

        Common::ErrorCode Verify()
        {
            if (Kind == FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_SEQUENCE)
            {
                return Common::ErrorCode::Success();
            }
            return Common::ErrorCodeValue::InvalidArgument;
        }
        
        __declspec(property(get=get_SequenceNumber)) std::int64_t SequenceNumber;
        std::int64_t get_SequenceNumber() const { return sequenceNumber_; }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        std::int64_t sequenceNumber_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "SequenceNumber", Common::JsonWireMember<&CheckSequencePropertyBatchOperationDescription::sequenceNumber_>{}});
    };

    using CheckSequencePropertyBatchOperationDescriptionSPtr = std::shared_ptr<CheckSequencePropertyBatchOperationDescription>;

    template<> class PropertyBatchOperationTypeActivator<FABRIC_PROPERTY_BATCH_OPERATION_KIND_CHECK_SEQUENCE>
    {
    public:
        static PropertyBatchOperationDescriptionSPtr CreateSPtr()
        {
            return std::make_shared<CheckSequencePropertyBatchOperationDescription>();
        }
    };
}
