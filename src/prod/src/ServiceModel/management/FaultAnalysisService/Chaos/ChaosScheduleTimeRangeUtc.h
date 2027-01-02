//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosScheduleTimeRangeUtc
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosScheduleTimeRangeUtc)

        public:

            ChaosScheduleTimeRangeUtc();
            ChaosScheduleTimeRangeUtc(ChaosScheduleTimeRangeUtc && other) = default;
            ChaosScheduleTimeRangeUtc & operator = (ChaosScheduleTimeRangeUtc && other) = default;

            __declspec(property(get = get_StartTime)) ChaosScheduleTimeUtc const & StartTime;
            ChaosScheduleTimeUtc const & get_StartTime() const { return startTime_; }

            __declspec(property(get = get_EndTime)) ChaosScheduleTimeUtc const & EndTime;
            ChaosScheduleTimeUtc const & get_EndTime() const { return endTime_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_SCHEDULE_TIME_RANGE_UTC const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_SCHEDULE_TIME_RANGE_UTC &) const;

            FABRIC_FIELDS_02(
                endTime_,
                startTime_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            ChaosScheduleTimeUtc startTime_;
            ChaosScheduleTimeUtc endTime_;

        public:
            static constexpr auto json_fields = std::tuple{
                "StartTime", &ChaosScheduleTimeRangeUtc::startTime_,
                "EndTime", &ChaosScheduleTimeRangeUtc::endTime_};
        };
    }
}

DEFINE_USER_ARRAY_UTILITY(Management::FaultAnalysisService::ChaosScheduleTimeRangeUtc);
