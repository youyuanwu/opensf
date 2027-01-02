// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class DeltaNodesCheckHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(DeltaNodesCheckHealthEvaluation)

    public:
        DeltaNodesCheckHealthEvaluation();

        DeltaNodesCheckHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::uint32_t baselineErrorCount,
            std::uint32_t baselineTotalCount,
            std::uint32_t totalCount,
            unsigned char maxPercentDeltaUnhealthyNodes,
            HealthEvaluationList && unhealthyEvaluations);

        DeltaNodesCheckHealthEvaluation(DeltaNodesCheckHealthEvaluation && other) = default;
        DeltaNodesCheckHealthEvaluation & operator = (DeltaNodesCheckHealthEvaluation && other) = default;

        virtual ~DeltaNodesCheckHealthEvaluation();

        __declspec(property(get = get_BaselineErrorCount)) std::uint32_t BaselineErrorCount;
        std::uint32_t get_BaselineErrorCount() const { return baselineErrorCount_; }

        __declspec(property(get = get_BaselineTotalCount)) std::uint32_t BaselineTotalCount;
        std::uint32_t get_BaselineTotalCount() const { return baselineTotalCount_; }

        __declspec(property(get = get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        __declspec(property(get = get_MaxPercentDeltaUnhealthyNodes)) unsigned char MaxPercentDeltaUnhealthyNodes;
        unsigned char get_MaxPercentDeltaUnhealthyNodes() const { return maxPercentDeltaUnhealthyNodes_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [in][out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_08(kind_, description_, aggregatedHealthState_, baselineErrorCount_, baselineTotalCount_, totalCount_, maxPercentDeltaUnhealthyNodes_, unhealthyEvaluations_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()
    private:
        std::uint32_t baselineErrorCount_;
        std::uint32_t baselineTotalCount_;
        std::uint32_t totalCount_;
        unsigned char maxPercentDeltaUnhealthyNodes_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "BaselineErrorCount", Common::JsonWireMember<&DeltaNodesCheckHealthEvaluation::baselineErrorCount_>{},
            "BaselineTotalCount", Common::JsonWireMember<&DeltaNodesCheckHealthEvaluation::baselineTotalCount_>{},
            "TotalCount", Common::JsonWireMember<&DeltaNodesCheckHealthEvaluation::totalCount_>{},
            "MaxPercentDeltaUnhealthyNodes", Common::JsonWireMember<&DeltaNodesCheckHealthEvaluation::maxPercentDeltaUnhealthyNodes_>{},
            "UnhealthyEvaluations", &DeltaNodesCheckHealthEvaluation::unhealthyEvaluations_});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( DeltaNodesCheckHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_DELTA_NODES_CHECK )
}

