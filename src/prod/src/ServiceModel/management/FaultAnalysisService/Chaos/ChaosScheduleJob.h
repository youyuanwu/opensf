//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosScheduleJob
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosScheduleJob)

        public:

            ChaosScheduleJob();
            ChaosScheduleJob(ChaosScheduleJob &&) = default;
            ChaosScheduleJob & operator = (ChaosScheduleJob && other) = default;

            __declspec(property(get = get_ChaosParameters)) std::wstring const& ChaosParameters;
            std::wstring const& get_ChaosParameters() const { return chaosParametersReferenceKey_; }

            __declspec(property(get = get_ActiveDays)) std::unique_ptr<ChaosScheduleJobActiveDays> const& Days;
            std::unique_ptr<ChaosScheduleJobActiveDays> const& get_ActiveDays() const { return daysUPtr_; }

            __declspec(property(get = get_ActiveTimes)) std::vector<ChaosScheduleTimeRangeUtc> const& Times;
            std::vector<ChaosScheduleTimeRangeUtc> const& get_ActiveTimes() const { return times_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_SCHEDULE_JOB const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_SCHEDULE_JOB &) const;

            FABRIC_FIELDS_03(
                chaosParametersReferenceKey_,
                daysUPtr_,
                times_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            std::wstring chaosParametersReferenceKey_;
            std::unique_ptr<ChaosScheduleJobActiveDays> daysUPtr_;
            std::vector<ChaosScheduleTimeRangeUtc> times_;

        public:
            static constexpr auto json_fields = std::tuple{
                "ChaosParameters", &ChaosScheduleJob::chaosParametersReferenceKey_,
                "Days", Common::JsonConditionalMember<&ChaosScheduleJob::daysUPtr_,
                    [](auto const & model) { return model.daysUPtr_ != nullptr; }>{},
                "Times", &ChaosScheduleJob::times_};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(Management::FaultAnalysisService::ChaosScheduleJob);
