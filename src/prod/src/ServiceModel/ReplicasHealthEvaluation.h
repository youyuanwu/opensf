// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ReplicasHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(ReplicasHealthEvaluation)

    public:
        ReplicasHealthEvaluation();

        ReplicasHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            HealthEvaluationList && unhealthyEvaluations,
            std::uint32_t totalCount,
            unsigned char maxPercentUnhealthyReplicasPerPartition);

        ReplicasHealthEvaluation(ReplicasHealthEvaluation && other) = default;
        ReplicasHealthEvaluation & operator = (ReplicasHealthEvaluation && other) = default;

        virtual ~ReplicasHealthEvaluation();

        __declspec(property(get=get_MaxPercentUnhealthyReplicasPerPartition)) unsigned char MaxPercentUnhealthyReplicasPerPartition;
        unsigned char get_MaxPercentUnhealthyReplicasPerPartition() const { return maxPercentUnhealthyReplicasPerPartition_; }

        __declspec(property(get=get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_06(kind_, description_, unhealthyEvaluations_, maxPercentUnhealthyReplicasPerPartition_, totalCount_, aggregatedHealthState_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        unsigned char maxPercentUnhealthyReplicasPerPartition_;
        std::uint32_t totalCount_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "UnhealthyEvaluations", &ReplicasHealthEvaluation::unhealthyEvaluations_,
            "MaxPercentUnhealthyReplicasPerPartition", Common::JsonWireMember<&ReplicasHealthEvaluation::maxPercentUnhealthyReplicasPerPartition_>{},
            "TotalCount", Common::JsonWireMember<&ReplicasHealthEvaluation::totalCount_>{}});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( ReplicasHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_REPLICAS )
}
