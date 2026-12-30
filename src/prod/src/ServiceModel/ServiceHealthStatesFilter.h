// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace ServiceModel
{
    class ServiceHealthStatesFilter
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
        DENY_COPY(ServiceHealthStatesFilter)

    public:
        ServiceHealthStatesFilter();

        explicit ServiceHealthStatesFilter(HealthStateFilterMask healthStateFilter);

        ServiceHealthStatesFilter(ServiceHealthStatesFilter && other) = default;
        ServiceHealthStatesFilter & operator = (ServiceHealthStatesFilter && other) = default;

        ~ServiceHealthStatesFilter();

        __declspec(property(get=get_HealthStateFilter)) HealthStateFilterMask HealthStateFilter;
        HealthStateFilterMask get_HealthStateFilter() const { return healthStateFilter_; }

        bool IsRespected(FABRIC_HEALTH_STATE healthState) const;

        Common::ErrorCode FromPublicApi(FABRIC_SERVICE_HEALTH_STATES_FILTER const & publicServiceHealthStatesFilter);
        
        std::wstring ToString() const;
        static Common::ErrorCode FromString(
            std::wstring const & str,
            /* [out] */ ServiceHealthStatesFilter & filter);

        FABRIC_FIELDS_01(healthStateFilter_);

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY(Constants::HealthStateFilter, healthStateFilter_)
        END_JSON_SERIALIZABLE_PROPERTIES()

    private:
        HealthStateFilterMask healthStateFilter_;
    };
}

