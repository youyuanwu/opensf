// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class UDNodesHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(UDNodesHealthEvaluation)

    public:
        UDNodesHealthEvaluation();

        UDNodesHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::wstring const & upgradeDomainName,
            HealthEvaluationList && unhealthyEvaluations,
            std::uint32_t totalCount,
            unsigned char maxPercentUnhealthyNodes);

        UDNodesHealthEvaluation(UDNodesHealthEvaluation && other) = default;
        UDNodesHealthEvaluation & operator = (UDNodesHealthEvaluation && other) = default;

        __declspec(property(get=get_MaxPercentUnhealthyNodes)) unsigned char MaxPercentUnhealthyNodes;
        unsigned char get_MaxPercentUnhealthyNodes() const { return maxPercentUnhealthyNodes_; }

         __declspec(property(get=get_UpgradeDomainName)) std::wstring const & UpgradeDomainName;
        std::wstring const & get_UpgradeDomainName() const { return upgradeDomainName_; }
        
        __declspec(property(get=get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_07(kind_, description_, upgradeDomainName_, unhealthyEvaluations_, maxPercentUnhealthyNodes_, totalCount_, aggregatedHealthState_);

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
        unsigned char maxPercentUnhealthyNodes_;
        std::uint32_t totalCount_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "UpgradeDomainName", &UDNodesHealthEvaluation::upgradeDomainName_,
            "UnhealthyEvaluations", &UDNodesHealthEvaluation::unhealthyEvaluations_,
            "MaxPercentUnhealthyNodes", Common::JsonWireMember<&UDNodesHealthEvaluation::maxPercentUnhealthyNodes_>{},
            "TotalCount", Common::JsonWireMember<&UDNodesHealthEvaluation::totalCount_>{}});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( UDNodesHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_UPGRADE_DOMAIN_NODES )
}
