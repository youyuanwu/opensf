// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    class DeployedServicePackageHealthStateChunk
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
    {
        DENY_COPY(DeployedServicePackageHealthStateChunk)

    public:
        DeployedServicePackageHealthStateChunk();

        DeployedServicePackageHealthStateChunk(
            std::wstring const & serviceManifestName,
            std::wstring const & servicePackageActivationId,
            FABRIC_HEALTH_STATE healthState);

        DeployedServicePackageHealthStateChunk(DeployedServicePackageHealthStateChunk && other) = default;
        DeployedServicePackageHealthStateChunk & operator = (DeployedServicePackageHealthStateChunk && other) = default;

        virtual ~DeployedServicePackageHealthStateChunk();

        __declspec(property(get=get_ServiceManifestName)) std::wstring const & ServiceManifestName;
        std::wstring const & get_ServiceManifestName() const { return serviceManifestName_; }

        __declspec(property(get = get_ServicePackageActivationId)) std::wstring const & ServicePackageActivationId;
        std::wstring const & get_ServicePackageActivationId() const { return servicePackageActivationId_; }

        __declspec(property(get=get_HealthState)) FABRIC_HEALTH_STATE HealthState;
        FABRIC_HEALTH_STATE get_HealthState() const { return healthState_; }

        Common::ErrorCode FromPublicApi(FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_CHUNK const & publicDeployedServicePackageHealthStateChunk);

        Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [in][out] */ FABRIC_DEPLOYED_SERVICE_PACKAGE_HEALTH_STATE_CHUNK & publicDeployedServicePackageHealthStateChunk) const;

        void WriteTo(/* [in] */ Common::TextWriter&, Common::FormatOptions const &) const;

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(serviceManifestName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(healthState_)
			DYNAMIC_SIZE_ESTIMATION_MEMBER(servicePackageActivationId_)
        END_DYNAMIC_SIZE_ESTIMATION()

        FABRIC_FIELDS_03(serviceManifestName_, healthState_, servicePackageActivationId_);

    private:
        std::wstring serviceManifestName_;
        std::wstring servicePackageActivationId_;
        FABRIC_HEALTH_STATE healthState_;

    public:
        static constexpr auto json_fields = std::tuple{
            "ServiceManifestName", &DeployedServicePackageHealthStateChunk::serviceManifestName_,
            "HealthState", Common::JsonWireMember<&DeployedServicePackageHealthStateChunk::healthState_>{},
            "ServicePackageActivationId", &DeployedServicePackageHealthStateChunk::servicePackageActivationId_};
    };
}

DEFINE_USER_ARRAY_UTILITY(ServiceModel::DeployedServicePackageHealthStateChunk);

