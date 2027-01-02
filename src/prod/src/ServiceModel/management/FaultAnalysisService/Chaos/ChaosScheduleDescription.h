// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------
#pragma once

#include <cstdint>
#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosScheduleDescription
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosScheduleDescription)

        public:

            ChaosScheduleDescription();
            ChaosScheduleDescription(ChaosScheduleDescription &&) = default;
            ChaosScheduleDescription & operator = (ChaosScheduleDescription && other) = default;

            __declspec(property(get = get_Version)) std::uint32_t const& Version;
            std::uint32_t const& get_Version() const { return version_; }

            _declspec(property(get = get_Schedule)) std::unique_ptr<ChaosSchedule> const& Schedule;
            std::unique_ptr<ChaosSchedule> const& get_Schedule() const { return scheduleUPtr_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_SCHEDULE_DESCRIPTION const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_SCHEDULE_DESCRIPTION &) const;

            FABRIC_FIELDS_02(
                version_,
                scheduleUPtr_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            std::uint32_t version_;
            std::unique_ptr<ChaosSchedule> scheduleUPtr_;

        public:
            static constexpr auto json_fields = std::tuple{
                "Version", Common::JsonWireMember<&ChaosScheduleDescription::version_>{},
                "Schedule", Common::JsonConditionalMember<&ChaosScheduleDescription::scheduleUPtr_,
                    [](auto const & model) { return model.scheduleUPtr_ != nullptr; }>{}};
        };
    }
}
