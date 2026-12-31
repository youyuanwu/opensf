// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/FormatHandler.h"
#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.health;
import opensf.servicemodel.events;

using namespace Common;
using namespace ServiceModel;

INITIALIZE_SIZE_ESTIMATION(HealthEvaluation)

HealthEvaluation::HealthEvaluation()
    : evaluation_()
{
}

HealthEvaluation::HealthEvaluation(
    HealthEvaluationBaseSPtr && evaluation)
    : evaluation_(std::move(evaluation))
{
}

HealthEvaluation::HealthEvaluation(
    HealthEvaluationBaseSPtr const & evaluation)
    : evaluation_(evaluation)
{
}

void HealthEvaluation::GenerateDescription(/* [in] */ std::vector<HealthEvaluation> & evaluations)
{
    for (auto & eval : evaluations)
    {
        eval.get_EvaluationReason()->GenerateDescription();
    }
}

std::wstring HealthEvaluation::GetUnhealthyEvaluationDescription(std::vector<HealthEvaluation> const & evaluations)
{
    std::wstring ret;
    StringWriter writer(ret);
    for (auto const & eval : evaluations)
    {
        writer.Write(eval.get_EvaluationReason()->GetUnhealthyEvaluationDescription());
        writer.WriteLine();
    }

    return ret;
}

Common::ErrorCode HealthEvaluation::GenerateDescriptionAndTrimIfNeeded(
    /* [in] */ std::vector<HealthEvaluation> & evaluations,
    std::size_t maxAllowedSize,
    /* [in][out] */ std::size_t & currentSize)
{
    // Reset the evaluations and add only the ones that fit, trimmed if needed
    std::vector<HealthEvaluation> temp = std::move(evaluations);

    ErrorCode error;
    for (auto && eval : temp)
    {
        if (!eval.get_EvaluationReason())
        {
            Assert::CodingError("GenerateDescriptionAndTrimIfNeeded: evaluation_ not set");
        }

        error = eval.get_EvaluationReason()->GenerateDescriptionAndTrimIfNeeded(maxAllowedSize, currentSize);
        if (error.IsSuccess())
        {
            evaluations.push_back(std::move(eval));
        }
        else
        {
            // Error adding current evaluation, stop adding any more.
            // If at least one evaluation is added, consider success.
            if (evaluations.empty())
            {
                return error;
            }

            break;
        }
    }   

    return ErrorCode::Success();
}

ErrorCode HealthEvaluation::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_HEALTH_EVALUATION & publicHealthEvaluation) const
{
    if (evaluation_)
    {
        return evaluation_->ToPublicApi(heap, publicHealthEvaluation);
    }

    return ErrorCode::Success();
}

Common::ErrorCode HealthEvaluation::FromPublicApi(
    FABRIC_HEALTH_EVALUATION const & publicHealthEvaluation)
{
    evaluation_ = HealthEvaluationBase::CreateSPtr(publicHealthEvaluation.Kind);
    auto error = evaluation_->FromPublicApi(publicHealthEvaluation);
    if (!error.IsSuccess())
    {
        return error;
    }

    return ErrorCode::Success();
}


std::wstring HealthEvaluation::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<HealthEvaluation&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

void HealthEvaluation::WriteTo(/* [in] */ TextWriter& writer, FormatOptions const &) const
{
    writer.Write("{0}", *evaluation_);
}

void HealthEvaluation::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ServiceModel::ServiceModelEventSource::Trace->HealthEvaluationDescriptionTrace(
        contextSequenceId,
        *evaluation_);
}
