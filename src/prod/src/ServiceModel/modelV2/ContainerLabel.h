// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class ContainerLabel
        : public ModelType
        {
        public:
            ContainerLabel() = default;

            DEFAULT_MOVE_ASSIGNMENT(ContainerLabel)
            DEFAULT_MOVE_CONSTRUCTOR(ContainerLabel)
            DEFAULT_COPY_ASSIGNMENT(ContainerLabel)
            DEFAULT_COPY_CONSTRUCTOR(ContainerLabel)

            __declspec(property(get=get_Name, put=put_Name)) std::wstring const & Name;
            std::wstring const & get_Name() const { return name_; }
            void put_Name(std::wstring const & value) { name_ = value; }

            __declspec(property(get=get_Value, put=put_Value)) std::wstring const & Value;
            std::wstring const & get_Value() const { return value_; }
            void put_Value(std::wstring const & value) { value_ = value; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_02(name_, value_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(value_)
            END_DYNAMIC_SIZE_ESTIMATION()

            virtual Common::ErrorCode TryValidate(std::wstring const &traceId) const override
            {
                (void)traceId;
                return Common::ErrorCodeValue::Success;
            }

        protected:
            std::wstring name_;
            std::wstring value_;

        public:
            static constexpr auto json_fields = std::tuple{
                "name", &ContainerLabel::name_,
                "value", &ContainerLabel::value_};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::ContainerLabel);
