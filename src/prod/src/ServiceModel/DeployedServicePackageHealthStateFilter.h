// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class DeployedServicePackageHealthStateFilter
        : public Serialization::FabricSerializable
    {
        DENY_COPY(DeployedServicePackageHealthStateFilter)

    public:
        DeployedServicePackageHealthStateFilter();

        explicit DeployedServicePackageHealthStateFilter(
            HealthStateFilterMask healthStateFilter);

        DeployedServicePackageHealthStateFilter(DeployedServicePackageHealthStateFilter && other) = default;
        DeployedServicePackageHealthStateFilter & operator = (DeployedServicePackageHealthStateFilter && other) = default;

        virtual ~DeployedServicePackageHealthStateFilter();

        __declspec(property(get=get_HealthStateFilter)) HealthStateFilterMask HealthStateFilter;
        HealthStateFilterMask get_HealthStateFilter() const { return healthStateFilter_; }

        __declspec(property(get=get_ServiceManifestNameFilter, put=set_ServiceManifestNameFilter)) std::wstring const & ServiceManifestNameFilter;
        std::wstring const & get_ServiceManifestNameFilter() const { return serviceManifestNameFilter_; }
        void set_ServiceManifestNameFilter(std::wstring && value) { serviceManifestNameFilter_ = std::move(value); }

        __declspec(property(get = get_ServicePackageActivationIdFilterSPtr)) std::shared_ptr<std::wstring> const & ServicePackageActivationIdFilterSPtr;
		std::shared_ptr<std::wstring> const & get_ServicePackageActivationIdFilterSPtr() const { return servicePackageActivationIdFilterSPtr_; }

        std::wstring ToJsonString() const;
        static Common::ErrorCode FromJsonString(std::wstring const & str, /* [in][out] */ DeployedServicePackageHealthStateFilter & filter);

        bool IsRespected(FABRIC_HEALTH_STATE healthState) const;

		bool IsDefaultFilter() const;

        Common::ErrorCode FromPublicApi(FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER const & publicDeployedServicePackageHealthStateFilter);

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER & publicFilter) const;

        FABRIC_FIELDS_03(healthStateFilter_, serviceManifestNameFilter_, servicePackageActivationIdFilterSPtr_);

    private:
        HealthStateFilterMask healthStateFilter_;
        std::wstring serviceManifestNameFilter_;
        std::shared_ptr<std::wstring> servicePackageActivationIdFilterSPtr_;

    public:
        static constexpr auto json_fields = std::tuple{
            "HealthStateFilter", Common::JsonWireMember<&DeployedServicePackageHealthStateFilter::healthStateFilter_>{},
            "ServiceManifestNameFilter", &DeployedServicePackageHealthStateFilter::serviceManifestNameFilter_,
            "ServicePackageActivationIdFilter", &DeployedServicePackageHealthStateFilter::servicePackageActivationIdFilterSPtr_};
    };

    using DeployedServicePackageHealthStateFilterList = std::vector<DeployedServicePackageHealthStateFilter>;
    using DeployedServicePackageHealthStateFilterListWrapper = HealthStateFilterList<DeployedServicePackageHealthStateFilter, FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER, FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_FILTER_LIST>;
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::DeployedServicePackageHealthStateFilter)
