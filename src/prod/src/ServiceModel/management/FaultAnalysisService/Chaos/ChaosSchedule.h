// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosSchedule
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
            DENY_COPY(ChaosSchedule)

        public:

            ChaosSchedule();
            ChaosSchedule(ChaosSchedule &&) = default;
            ChaosSchedule & operator = (ChaosSchedule && other) = default;

            __declspec(property(get = get_StartDate)) Common::DateTime const& StartDate;
            Common::DateTime const& get_StartDate() const { return startDate_; }

            __declspec(property(get = get_ExpiryDate)) Common::DateTime const& ExpiryDate;
            Common::DateTime const& get_ExpiryDate() const { return expiryDate_; }

            __declspec(property(get = get_ChaosParametersMap)) std::map<std::wstring, ChaosParameters> const& ChaosParametersMap;
            std::map<std::wstring, ChaosParameters> const& get_ChaosParametersMap() const { return chaosParametersMap_; }

            __declspec(property(get = get_Jobs)) std::vector<ChaosScheduleJob> const & Jobs;
            std::vector<ChaosScheduleJob> const & get_Jobs() const { return jobs_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_SCHEDULE const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_SCHEDULE &) const;

            FABRIC_FIELDS_04(
                startDate_,
                expiryDate_,
                chaosParametersMap_,
                jobs_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            Common::DateTime startDate_;
            Common::DateTime expiryDate_;
            std::map<std::wstring, ChaosParameters> chaosParametersMap_;
            std::vector<ChaosScheduleJob> jobs_;

        public:
            static constexpr auto json_fields = std::tuple{
                "StartDate", Common::JsonWireMember<&ChaosSchedule::startDate_>{},
                "ExpiryDate", Common::JsonWireMember<&ChaosSchedule::expiryDate_>{},
                "ChaosParametersDictionary", Common::JsonWireMember<&ChaosSchedule::chaosParametersMap_>{},
                "Jobs", &ChaosSchedule::jobs_};
        };
    }
}

