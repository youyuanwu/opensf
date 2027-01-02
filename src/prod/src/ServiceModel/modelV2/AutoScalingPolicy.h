//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        class AutoScalingPolicy
            : public ModelType
        {
        public:
            __declspec(property(get=get_AutoScalingPolicyName)) std::wstring const & AutoScalingPolicyName;
            std::wstring & get_AutoScalingPolicyName() { return autoScalingName_; }

            bool operator == (AutoScalingPolicy const & other) const;

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            FABRIC_FIELDS_03(autoScalingName_, autoScalingTrigger_, autoScalingMechanism_);

            BEGIN_DYNAMIC_SIZE_ESTIMATION()
                DYNAMIC_SIZE_ESTIMATION_MEMBER(autoScalingName_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(autoScalingTrigger_)
                DYNAMIC_SIZE_ESTIMATION_MEMBER(autoScalingMechanism_)
            END_DYNAMIC_SIZE_ESTIMATION()

            Common::ErrorCode TryValidate(std::wstring const &traceId) const override;

        private:
            std::wstring autoScalingName_;
            AutoScalingTriggerSPtr autoScalingTrigger_;
            AutoScalingMechanismSPtr autoScalingMechanism_;

        public:
            static constexpr auto json_fields = std::tuple{
                "name", &AutoScalingPolicy::autoScalingName_,
                "trigger", Common::JsonConditionalMember<&AutoScalingPolicy::autoScalingTrigger_,
                    [](auto const & model) { return model.autoScalingTrigger_ != nullptr; }>{},
                "mechanism", Common::JsonConditionalMember<&AutoScalingPolicy::autoScalingMechanism_,
                    [](auto const & model) { return model.autoScalingMechanism_ != nullptr; }>{}};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::ModelV2::AutoScalingPolicy);
