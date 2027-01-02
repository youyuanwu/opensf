// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace ServiceModel
{
    class ApplicationHealthStatesFilter
        : public Serialization::FabricSerializable
    {
        DENY_COPY(ApplicationHealthStatesFilter)

    public:
        ApplicationHealthStatesFilter();

        explicit ApplicationHealthStatesFilter(HealthStateFilterMask healthStateFilter);

        ApplicationHealthStatesFilter(ApplicationHealthStatesFilter && other) = default;
        ApplicationHealthStatesFilter & operator = (ApplicationHealthStatesFilter && other) = default;

        ~ApplicationHealthStatesFilter();

        __declspec(property(get=get_HealthStateFilter)) HealthStateFilterMask HealthStateFilter;
        HealthStateFilterMask get_HealthStateFilter() const { return healthStateFilter_; }

        bool IsRespected(FABRIC_HEALTH_STATE healthState) const;

        Common::ErrorCode FromPublicApi(FABRIC_APPLICATION_HEALTH_STATES_FILTER const & publicApplicationHealthStatesFilter);

        std::wstring ToString() const;
        static Common::ErrorCode FromString(
            std::wstring const & str,
            /* [out] */ ApplicationHealthStatesFilter & filter);

        FABRIC_FIELDS_01(healthStateFilter_);

    private:
        HealthStateFilterMask healthStateFilter_;
    };

    using ApplicationHealthStatesFilterUPtr = std::unique_ptr<ApplicationHealthStatesFilter>;
}

