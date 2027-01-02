//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosScheduleJobActiveDays
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosScheduleJobActiveDays)

        public:

            ChaosScheduleJobActiveDays();
            ChaosScheduleJobActiveDays(ChaosScheduleJobActiveDays &&) = default;
            ChaosScheduleJobActiveDays & operator = (ChaosScheduleJobActiveDays && other) = default;

            __declspec(property(get = get_Sunday)) bool const& Sunday;
            bool const& get_Sunday() const { return sunday_; }

            __declspec(property(get = get_Monday)) bool const& Monday;
            bool const& get_Monday() const { return monday_; }

            __declspec(property(get = get_Tuesday)) bool const& Tuesday;
            bool const& get_Tuesday() const { return tuesday_; }

            __declspec(property(get = get_Wednesday)) bool const& Wednesday;
            bool const& get_Wednesday() const { return wednesday_; }

            __declspec(property(get = get_Thursday)) bool const& Thursday;
            bool const& get_Thursday() const { return thursday_; }

            __declspec(property(get = get_Friday)) bool const& Friday;
            bool const& get_Friday() const { return friday_; }

            __declspec(property(get = get_Saturday)) bool const& Saturday;
            bool const& get_Saturday() const { return saturday_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_SCHEDULE_JOB_ACTIVE_DAYS const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_SCHEDULE_JOB_ACTIVE_DAYS &) const;

            FABRIC_FIELDS_07(
                sunday_,
                monday_,
                tuesday_,
                wednesday_,
                thursday_,
                friday_,
                saturday_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            bool sunday_;
            bool monday_;
            bool tuesday_;
            bool wednesday_;
            bool thursday_;
            bool friday_;
            bool saturday_;

        public:
            static constexpr auto json_fields = std::tuple{
                "Sunday", &ChaosScheduleJobActiveDays::sunday_,
                "Monday", &ChaosScheduleJobActiveDays::monday_,
                "Tuesday", &ChaosScheduleJobActiveDays::tuesday_,
                "Wednesday", &ChaosScheduleJobActiveDays::wednesday_,
                "Thursday", &ChaosScheduleJobActiveDays::thursday_,
                "Friday", &ChaosScheduleJobActiveDays::friday_,
                "Saturday", &ChaosScheduleJobActiveDays::saturday_};
        };
    }
}
