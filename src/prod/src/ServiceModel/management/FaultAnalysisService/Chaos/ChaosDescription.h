//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosDescription
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosDescription)

        public:

            ChaosDescription();
            ChaosDescription(ChaosDescription &&) = default;
            ChaosDescription & operator=(ChaosDescription &&) = default;

            __declspec(property(get = get_ChaosParameters)) std::unique_ptr<ChaosParameters> const & ChaosParametersUPtr;
            std::unique_ptr<ChaosParameters> const & get_ChaosParameters() const { return chaosParametersUPtr_; }

            __declspec(property(get = get_Status)) ChaosStatus::Enum const & Status;
            ChaosStatus::Enum const & get_Status() const { return status_; }

            __declspec(property(get = get_ScheduleStatus)) ChaosScheduleStatus::Enum const & ScheduleStatus;
            ChaosScheduleStatus::Enum const & get_ScheduleStatus() const { return scheduleStatus_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_DESCRIPTION const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_DESCRIPTION &) const;

            FABRIC_FIELDS_03(
                chaosParametersUPtr_,
                status_,
                scheduleStatus_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            std::unique_ptr<ChaosParameters> chaosParametersUPtr_;
            ChaosStatus::Enum status_;
            ChaosScheduleStatus::Enum scheduleStatus_;

        public:
            static constexpr auto json_fields = std::tuple{
                "ChaosParameters", Common::JsonConditionalMember<&ChaosDescription::chaosParametersUPtr_,
                    [](auto const & model) { return model.chaosParametersUPtr_ != nullptr; }>{},
                "Status", Common::JsonWireMember<&ChaosDescription::status_>{},
                "ScheduleStatus", Common::JsonWireMember<&ChaosDescription::scheduleStatus_>{}};
        };
    }
}
