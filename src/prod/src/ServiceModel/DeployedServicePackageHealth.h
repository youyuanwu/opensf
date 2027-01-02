// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class DeployedServicePackageHealth
        : public EntityHealthBase
    {
        DENY_COPY(DeployedServicePackageHealth)
    public:
        DeployedServicePackageHealth();

        DeployedServicePackageHealth(
            std::wstring const & applicationName,
            std::wstring const & serviceManifestName,
            std::wstring const & servicePackageActivationId,
            std::wstring const & nodeName,
            std::vector<HealthEvent> && events,
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::vector<HealthEvaluation> && unhealthyEvaluations);

        DeployedServicePackageHealth(DeployedServicePackageHealth && other) = default;
        DeployedServicePackageHealth & operator = (DeployedServicePackageHealth && other) = default;

        virtual ~DeployedServicePackageHealth();

        __declspec(property(get=get_ApplicationName)) std::wstring const& ApplicationName;
        std::wstring const& get_ApplicationName() const { return applicationName_; }

        __declspec(property(get=get_ServiceManifestName)) std::wstring const& ServiceManifestName;
        std::wstring const& get_ServiceManifestName() const { return serviceManifestName_; }

        __declspec(property(get = get_ServicePackageActivationId)) std::wstring const & ServicePackageActivationId;
        std::wstring const & get_ServicePackageActivationId() const { return servicePackageActivationId_; }

        __declspec(property(get=get_NodeName)) std::wstring const& NodeName;
        std::wstring const& get_NodeName() const { return nodeName_; }
         
        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH & publicDeployedServicePackageHealth) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH const & publicDeployedServicePackageHealth);

        FABRIC_FIELDS_07(applicationName_, serviceManifestName_, nodeName_, events_, aggregatedHealthState_, unhealthyEvaluations_, servicePackageActivationId_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(applicationName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(nodeName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(serviceManifestName_)
			DYNAMIC_SIZE_ESTIMATION_MEMBER(servicePackageActivationId_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::wstring applicationName_;
        std::wstring serviceManifestName_;
        std::wstring servicePackageActivationId_;
        std::wstring nodeName_;

    public:
        static constexpr auto json_fields = std::tuple_cat(
            std::tuple{
                "ApplicationName", &DeployedServicePackageHealth::applicationName_,
                "ServiceManifestName", &DeployedServicePackageHealth::serviceManifestName_,
                "NodeName", &DeployedServicePackageHealth::nodeName_,
                "ServicePackageActivationId", &DeployedServicePackageHealth::servicePackageActivationId_},
            EntityHealthBase::json_fields);
    };    
}
