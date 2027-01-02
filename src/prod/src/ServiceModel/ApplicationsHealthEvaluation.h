// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ApplicationsHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(ApplicationsHealthEvaluation)

    public:
        ApplicationsHealthEvaluation();

        ApplicationsHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            HealthEvaluationList && unhealthyEvaluations,
            std::uint32_t totalCount,
            unsigned char maxPercentUnhealthyApplications);

        ApplicationsHealthEvaluation(ApplicationsHealthEvaluation && other) = default;
        ApplicationsHealthEvaluation & operator = (ApplicationsHealthEvaluation && other) = default;

        virtual ~ApplicationsHealthEvaluation();
        
        __declspec(property(get=get_MaxPercentUnhealthyApplications)) unsigned char MaxPercentUnhealthyApplications;
        unsigned char get_MaxPercentUnhealthyApplications() const { return maxPercentUnhealthyApplications_; }
        
        __declspec(property(get=get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_06(kind_, description_, unhealthyEvaluations_, maxPercentUnhealthyApplications_, totalCount_, aggregatedHealthState_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        unsigned char maxPercentUnhealthyApplications_;
        std::uint32_t totalCount_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "UnhealthyEvaluations", &ApplicationsHealthEvaluation::unhealthyEvaluations_,
            "MaxPercentUnhealthyApplications", Common::JsonWireMember<&ApplicationsHealthEvaluation::maxPercentUnhealthyApplications_>{},
            "TotalCount", Common::JsonWireMember<&ApplicationsHealthEvaluation::totalCount_>{}});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( ApplicationsHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_APPLICATIONS )
}
