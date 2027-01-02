// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class NodesHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(NodesHealthEvaluation)

    public:
        NodesHealthEvaluation();

        NodesHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            HealthEvaluationList && unhealthyEvaluations,
            std::uint32_t totalCount,
            unsigned char maxPercentUnhealthyNodes);

        NodesHealthEvaluation(NodesHealthEvaluation && other) = default;
        NodesHealthEvaluation & operator = (NodesHealthEvaluation && other) = default;

        virtual ~NodesHealthEvaluation();

        __declspec(property(get=get_MaxPercentUnhealthyNodes)) unsigned char MaxPercentUnhealthyNodes;
        unsigned char get_MaxPercentUnhealthyNodes() const { return maxPercentUnhealthyNodes_; }
        
        __declspec(property(get=get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_06(kind_, description_, unhealthyEvaluations_, maxPercentUnhealthyNodes_, totalCount_, aggregatedHealthState_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()
            
    private:
        unsigned char maxPercentUnhealthyNodes_;
        std::uint32_t totalCount_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "UnhealthyEvaluations", &NodesHealthEvaluation::unhealthyEvaluations_,
            "MaxPercentUnhealthyNodes", Common::JsonWireMember<&NodesHealthEvaluation::maxPercentUnhealthyNodes_>{},
            "TotalCount", Common::JsonWireMember<&NodesHealthEvaluation::totalCount_>{}});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( NodesHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_NODES )
}
