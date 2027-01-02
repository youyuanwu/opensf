// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class UpgradeDomainDeltaNodesCheckHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(UpgradeDomainDeltaNodesCheckHealthEvaluation)

    public:
        UpgradeDomainDeltaNodesCheckHealthEvaluation();

        UpgradeDomainDeltaNodesCheckHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::wstring const & upgradeDomainName,
            std::uint32_t baselineErrorCount,
            std::uint32_t baselineTotalCount,
            std::uint32_t totalCount,
            unsigned char maxPercentUpgradeDomainDeltaUnhealthyNodes,
            HealthEvaluationList && unhealthyEvaluations);

        UpgradeDomainDeltaNodesCheckHealthEvaluation(UpgradeDomainDeltaNodesCheckHealthEvaluation && other) = default;
        UpgradeDomainDeltaNodesCheckHealthEvaluation & operator = (UpgradeDomainDeltaNodesCheckHealthEvaluation && other) = default;

        virtual ~UpgradeDomainDeltaNodesCheckHealthEvaluation();

        __declspec(property(get = get_UpgradeDomainName)) std::wstring const & UpgradeDomainName;
        std::wstring const & get_UpgradeDomainName() const { return upgradeDomainName_; }

        __declspec(property(get = get_BaselineErrorCount)) std::uint32_t BaselineErrorCount;
        std::uint32_t get_BaselineErrorCount() const { return baselineErrorCount_; }

        __declspec(property(get = get_BaselineTotalCount)) std::uint32_t BaselineTotalCount;
        std::uint32_t get_BaselineTotalCount() const { return baselineTotalCount_; }

        __declspec(property(get = get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        __declspec(property(get = get_MaxPercentUpgradeDomainDeltaUnhealthyNodes)) unsigned char MaxPercentUpgradeDomainDeltaUnhealthyNodes;
        unsigned char get_MaxPercentUpgradeDomainDeltaUnhealthyNodes() const { return maxPercentUpgradeDomainDeltaUnhealthyNodes_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [in][out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_09(description_, aggregatedHealthState_, upgradeDomainName_, baselineErrorCount_, baselineTotalCount_, totalCount_, maxPercentUpgradeDomainDeltaUnhealthyNodes_, unhealthyEvaluations_, kind_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(upgradeDomainName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::wstring upgradeDomainName_;
        std::uint32_t baselineErrorCount_;
        std::uint32_t baselineTotalCount_;
        std::uint32_t totalCount_;
        unsigned char maxPercentUpgradeDomainDeltaUnhealthyNodes_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "UpgradeDomainName", &UpgradeDomainDeltaNodesCheckHealthEvaluation::upgradeDomainName_,
            "BaselineErrorCount", Common::JsonWireMember<&UpgradeDomainDeltaNodesCheckHealthEvaluation::baselineErrorCount_>{},
            "BaselineTotalCount", Common::JsonWireMember<&UpgradeDomainDeltaNodesCheckHealthEvaluation::baselineTotalCount_>{},
            "TotalCount", Common::JsonWireMember<&UpgradeDomainDeltaNodesCheckHealthEvaluation::totalCount_>{},
            "MaxPercentUpgradeDomainDeltaUnhealthyNodes", Common::JsonWireMember<&UpgradeDomainDeltaNodesCheckHealthEvaluation::maxPercentUpgradeDomainDeltaUnhealthyNodes_>{},
            "UnhealthyEvaluations", &UpgradeDomainDeltaNodesCheckHealthEvaluation::unhealthyEvaluations_});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( UpgradeDomainDeltaNodesCheckHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_UPGRADE_DOMAIN_DELTA_NODES_CHECK )
}

