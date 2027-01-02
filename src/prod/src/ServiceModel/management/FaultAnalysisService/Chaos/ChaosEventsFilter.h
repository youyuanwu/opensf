//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosEventsFilter
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosEventsFilter)

        public:
            ChaosEventsFilter();

            ChaosEventsFilter(
                Common::DateTime const & startTimeUtc,
                Common::DateTime const & endTimeUtc);

            __declspec(property(get = get_StartTimeUtc)) Common::DateTime const & StartTimeUtc;
            Common::DateTime const & get_StartTimeUtc() const { return startTimeUtc_; }

            __declspec(property(get = get_EndTimeUtc)) Common::DateTime const & EndTimeUtc;
            Common::DateTime const & get_EndTimeUtc() const { return endTimeUtc_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_EVENTS_SEGMENT_FILTER const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_EVENTS_SEGMENT_FILTER &) const;

            FABRIC_FIELDS_02(
                startTimeUtc_,
                endTimeUtc_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            Common::DateTime startTimeUtc_;
            Common::DateTime endTimeUtc_;

        public:
            static constexpr auto json_fields = std::tuple{
                "StartTimeUtc", Common::JsonWireMember<&ChaosEventsFilter::startTimeUtc_>{},
                "EndTimeUtc", Common::JsonWireMember<&ChaosEventsFilter::endTimeUtc_>{}};
        };
    }
}
