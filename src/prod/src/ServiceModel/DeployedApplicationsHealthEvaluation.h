// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class DeployedApplicationsHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(DeployedApplicationsHealthEvaluation)

    public:
        DeployedApplicationsHealthEvaluation();

        DeployedApplicationsHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            HealthEvaluationList && unhealthyEvaluations,
            std::uint32_t totalCount,
            unsigned char maxPercentUnhealthyDeployedApplicationsPerService);

        DeployedApplicationsHealthEvaluation(DeployedApplicationsHealthEvaluation && other) = default;
        DeployedApplicationsHealthEvaluation & operator = (DeployedApplicationsHealthEvaluation && other) = default;

        virtual ~DeployedApplicationsHealthEvaluation();

        __declspec(property(get=get_MaxPercentUnhealthyDeployedApplications)) unsigned char MaxPercentUnhealthyDeployedApplications;
        unsigned char get_MaxPercentUnhealthyDeployedApplications() const { return maxPercentUnhealthyDeployedApplications_; }

        __declspec(property(get=get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_06(kind_, description_, unhealthyEvaluations_, maxPercentUnhealthyDeployedApplications_, totalCount_, aggregatedHealthState_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        unsigned char maxPercentUnhealthyDeployedApplications_;
        std::uint32_t totalCount_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "UnhealthyEvaluations", &DeployedApplicationsHealthEvaluation::unhealthyEvaluations_,
            "MaxPercentUnhealthyDeployedApplications", Common::JsonWireMember<&DeployedApplicationsHealthEvaluation::maxPercentUnhealthyDeployedApplications_>{},
            "TotalCount", Common::JsonWireMember<&DeployedApplicationsHealthEvaluation::totalCount_>{}});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( DeployedApplicationsHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_DEPLOYED_APPLICATIONS )
}
