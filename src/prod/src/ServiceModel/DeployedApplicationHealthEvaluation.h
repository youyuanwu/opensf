// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <tuple>

namespace ServiceModel
{
    class DeployedApplicationHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(DeployedApplicationHealthEvaluation)

    public:
        DeployedApplicationHealthEvaluation();

        DeployedApplicationHealthEvaluation(
            std::wstring const & applicationName,
            std::wstring const & nodeName,
            FABRIC_HEALTH_STATE aggregatedHealthState,
            HealthEvaluationList && evaluations);

        DeployedApplicationHealthEvaluation(DeployedApplicationHealthEvaluation && other) = default;
        DeployedApplicationHealthEvaluation & operator = (DeployedApplicationHealthEvaluation && other) = default;

        virtual ~DeployedApplicationHealthEvaluation();

        __declspec(property(get=get_ApplicationName)) std::wstring const& ApplicationName;
        std::wstring const& get_ApplicationName() const { return applicationName_; }

        __declspec(property(get=get_NodeName)) std::wstring const & NodeName;
        std::wstring const & get_NodeName() const { return nodeName_; }
    
        virtual void SetDescription() override;
    
        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_06(kind_, description_, unhealthyEvaluations_, aggregatedHealthState_, applicationName_, nodeName_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(nodeName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(applicationName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::wstring nodeName_;
        std::wstring applicationName_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "Name", &DeployedApplicationHealthEvaluation::applicationName_,
            "NodeName", &DeployedApplicationHealthEvaluation::nodeName_,
            "UnhealthyEvaluations", &DeployedApplicationHealthEvaluation::unhealthyEvaluations_});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( DeployedApplicationHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_DEPLOYED_APPLICATION )
}
