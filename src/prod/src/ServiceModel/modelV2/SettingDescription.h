//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class SettingDescription
            : public ModelType
            , public Common::ISizeEstimator
        {
        public:
            SettingDescription() = default;

            bool operator==(SettingDescription const & other) const;
            bool operator!=(SettingDescription const & other) const;

            Common::ErrorCode TryValidate(std::wstring const & traceId) const override;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(Name)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(Value)
            END_DYNAMIC_SIZE_ESTIMATION()

            FABRIC_FIELDS_02(Name, Value);

        public:
            std::wstring Name;
            std::wstring Value;

            static constexpr auto json_fields = std::tuple{
                "name", &SettingDescription::Name,
                "value", &SettingDescription::Value};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::SettingDescription);
