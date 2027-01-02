// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace ServiceModel
{
    class EventHealthEvaluation
        : public HealthEvaluationBase
    {
        DENY_COPY(EventHealthEvaluation)

    public:
        EventHealthEvaluation();

        EventHealthEvaluation(
            FABRIC_HEALTH_STATE aggregatedHealthState,
            HealthEvent const & unhealthyEvent,
            bool considerWarningAsError);

        EventHealthEvaluation(EventHealthEvaluation && other) = default;
        EventHealthEvaluation & operator = (EventHealthEvaluation && other) = default;

        virtual ~EventHealthEvaluation();

        __declspec(property(get=get_UnhealthyEvent)) HealthEvent const & UnhealthyEvent;
        HealthEvent const & get_UnhealthyEvent() const { return unhealthyEvent_; }

        __declspec(property(get=get_ConsiderWarningAsError)) bool ConsiderWarningAsError;
        bool get_ConsiderWarningAsError() const { return considerWarningAsError_; }

        virtual void SetDescription() override;

        virtual std::wstring GetUnhealthyEvaluationDescription(std::wstring const & indent = L"") const override;
        
        Common::ErrorCode ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation);

        void WriteTo(/* [in] */ Common::TextWriter&, Common::FormatOptions const &) const;
        void WriteToEtw(std::uint16_t contextSequenceId) const;

        FABRIC_FIELDS_05(kind_, description_, unhealthyEvent_, considerWarningAsError_, aggregatedHealthState_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(unhealthyEvent_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        HealthEvent unhealthyEvent_;
        bool considerWarningAsError_;

    public:
        static constexpr auto json_fields = std::tuple_cat(json_base_fields, std::tuple{
            "UnhealthyEvent", &EventHealthEvaluation::unhealthyEvent_,
            "ConsiderWarningAsError", &EventHealthEvaluation::considerWarningAsError_});
    };

    DEFINE_HEALTH_EVALUATION_ACTIVATOR( EventHealthEvaluation, FABRIC_HEALTH_EVALUATION_KIND_EVENT )
}
