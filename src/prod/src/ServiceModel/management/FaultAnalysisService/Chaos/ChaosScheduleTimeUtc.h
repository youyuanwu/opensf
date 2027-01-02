//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosScheduleTimeUtc
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosScheduleTimeUtc)

        public:

            ChaosScheduleTimeUtc();
            ChaosScheduleTimeUtc(ChaosScheduleTimeUtc && other) = default;
            ChaosScheduleTimeUtc & operator = (ChaosScheduleTimeUtc && other) = default;

            __declspec(property(get = get_Hour)) std::uint32_t const & Hour;
            std::uint32_t const & get_Hour() const { return hour_; }

            __declspec(property(get = get_Minute)) std::uint32_t const & Minute;
            std::uint32_t const & get_Minute() const { return minute_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_SCHEDULE_TIME_UTC const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_SCHEDULE_TIME_UTC &) const;

            FABRIC_FIELDS_02(
                hour_,
                minute_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            std::uint32_t hour_;
            std::uint32_t minute_;

        public:
            static constexpr auto json_fields = std::tuple{
                "Hour", Common::JsonWireMember<&ChaosScheduleTimeUtc::hour_>{},
                "Minute", Common::JsonWireMember<&ChaosScheduleTimeUtc::minute_>{}};
        };
    }
}
