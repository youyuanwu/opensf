// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class ServicesHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(ServicesHealthEvaluation)

    public:
        ServicesHealthEvaluation();

        ServicesHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            std::wstring const & serviceTypeName,
            HealthEvaluationList && unhealthyEvaluations,
            std::uint32_t totalCount,
            unsigned char maxPercentUnhealthyServices);

        ServicesHealthEvaluation(ServicesHealthEvaluation && other) = default;
        ServicesHealthEvaluation & operator = (ServicesHealthEvaluation && other) = default;

        virtual ~ServicesHealthEvaluation();

        __declspec(property(get=get_MaxPercentUnhealthyServices)) unsigned char MaxPercentUnhealthyServices;
        unsigned char get_MaxPercentUnhealthyServices() const { return maxPercentUnhealthyServices_; }

         __declspec(property(get=get_ServiceTypeName)) std::wstring const & ServiceTypeName;
        std::wstring const & get_ServiceTypeName() const { return serviceTypeName_; }
        
        __declspec(property(get=get_TotalCount)) std::uint32_t TotalCount;
        std::uint32_t get_TotalCount() const { return totalCount_; }

        virtual void SetDescription() override;

        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_07(kind_, description_, serviceTypeName_, unhealthyEvaluations_, maxPercentUnhealthyServices_, totalCount_, aggregatedHealthState_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(serviceTypeName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::wstring serviceTypeName_;
        unsigned char maxPercentUnhealthyServices_;
        std::uint32_t totalCount_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "ServiceTypeName", &ServicesHealthEvaluation::serviceTypeName_,
            "UnhealthyEvaluations", &ServicesHealthEvaluation::unhealthyEvaluations_,
            "MaxPercentUnhealthyServices", Common::JsonWireMember<&ServicesHealthEvaluation::maxPercentUnhealthyServices_>{},
            "TotalCount", Common::JsonWireMember<&ServicesHealthEvaluation::totalCount_>{}});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( ServicesHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_SERVICES )
}
