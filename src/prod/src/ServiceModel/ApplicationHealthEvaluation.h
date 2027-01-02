// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <tuple>

namespace ServiceModel
{
    class ApplicationHealthEvaluation
        : public HealthEvaluationWithChildrenBase
    {
        DENY_COPY(ApplicationHealthEvaluation)

    public:
        ApplicationHealthEvaluation();

        ApplicationHealthEvaluation(
            std::wstring const & applicationName,
            FABRIC_HEALTH_STATE aggregatedHealthState,
            HealthEvaluationList && evaluations);

        ApplicationHealthEvaluation(ApplicationHealthEvaluation && other) = default;
        ApplicationHealthEvaluation & operator = (ApplicationHealthEvaluation && other) = default;

        virtual ~ApplicationHealthEvaluation();

        __declspec(property(get=get_ApplicationName)) std::wstring const & ApplicationName;
        std::wstring const & get_ApplicationName() const { return applicationName_; }
    
        virtual void SetDescription() override;
    
        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;
        
        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        FABRIC_FIELDS_05(kind_, description_, unhealthyEvaluations_, aggregatedHealthState_, applicationName_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(applicationName_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvaluations_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        std::wstring applicationName_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "ApplicationName", &ApplicationHealthEvaluation::applicationName_,
            "UnhealthyEvaluations", &ApplicationHealthEvaluation::unhealthyEvaluations_});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( ApplicationHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_APPLICATION )
}
