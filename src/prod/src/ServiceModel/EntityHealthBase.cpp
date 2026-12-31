// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/FormatHandler.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.events;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;
using namespace Management::HealthManager;

StringLiteral const TraceSource("EntityHealthBase");

// Do not initialize serialization overhead, as this is a virtual class;
// the initialization should be done in all derived classes.
INITIALIZE_BASE_DYNAMIC_SIZE_ESTIMATION(EntityHealthBase)

EntityHealthBase::EntityHealthBase()
    : events_()
    , aggregatedHealthState_(FABRIC_HEALTH_STATE::FABRIC_HEALTH_STATE_INVALID)
    , unhealthyEvaluations_()
    , healthStats_()
{
}

EntityHealthBase::EntityHealthBase(
    std::vector<HealthEvent> && events,
    FABRIC_HEALTH_STATE aggregatedHealthState,
    std::vector<HealthEvaluation> && unhealthyEvaluations,
    HealthStatisticsUPtr && healthStats)
    : events_(std::move(events))
    , aggregatedHealthState_(aggregatedHealthState)
    , unhealthyEvaluations_(std::move(unhealthyEvaluations))
    , healthStats_(std::move(healthStats))
{
}

EntityHealthBase::~EntityHealthBase()
{
}

Common::ErrorCode EntityHealthBase::UpdateUnhealthyEvalautionsPerMaxAllowedSize(std::size_t maxAllowedSize)
{
    // Take the unhealthy evaluations and check the size.
    auto unhealthyEvals = std::move(unhealthyEvaluations_);

    // Estimate size without unhealthy evaluations (if any originally)
    std::size_t estimatedSize = EstimateSize();

    if (unhealthyEvals.empty())
    {
        // If the object doesn't fit the max allowed size, return error.
        if (estimatedSize >= maxAllowedSize)
        {
            return ErrorCode(
                ErrorCodeValue::EntryTooLarge,
                wformatString(HMResource::GetResources().EntityTooLargeNoUnhealthyEvaluations, estimatedSize, maxAllowedSize));
        }

        return ErrorCode::Success();
    }

    // Try to add the unhealthy evaluations with generated description and trimmed if needed
    auto error = HealthEvaluation::GenerateDescriptionAndTrimIfNeeded(
        unhealthyEvals,
        maxAllowedSize,
        estimatedSize);
    
    if (!error.IsSuccess())
    {
        // Only consider error if none of the unhealthy evaluations could be added, not even trimmed
        return ErrorCode(
            ErrorCodeValue::EntryTooLarge,
            wformatString(HMResource::GetResources().EntityTooLargeWithUnhealthyEvaluations, maxAllowedSize, estimatedSize));
    }

    // Populate the unhealthy evaluations
    unhealthyEvaluations_ = std::move(unhealthyEvals);
    return ErrorCode::Success();
}

std::wstring EntityHealthBase::GetStatsString() const
{
    if (!healthStats_)
    {
        return *Constants::EmptyString;
    }

    std::wstring description;
    StringWriter writer(description);
    for (auto const & entry : healthStats_->HealthCounts)
    {
        if (!entry.StateCount.IsEmpty())
        {
            writer.Write("{0}: {1}; ", entry.EntityKind, entry.StateCount);
        }
    }

    return description;
}

void EntityHealthBase::WriteTo(/* [in] */ Common::TextWriter& writer, Common::FormatOptions const &) const
{
    if (unhealthyEvaluations_.empty())
    {
        writer.Write(
            "{0}, {1} events.",
            aggregatedHealthState_,
            events_.size());
    }
    else
    {
        writer.Write(
            "{0}, {1} events. UnhealthyEvaluations: {2}",
            aggregatedHealthState_,
            events_.size(),
            *unhealthyEvaluations_[0].get_EvaluationReason());
    }
}

// Called by the entities that have no children, so stats are null.
void EntityHealthBase::WriteToEtw(std::uint16_t contextSequenceId) const
{
    if (unhealthyEvaluations_.empty())
    {
        ServiceModel::ServiceModelEventSource::Trace->EntityHealthBaseTrace(
            contextSequenceId,
            wformatString(aggregatedHealthState_),
            static_cast<std::uint64_t>(events_.size()));
    }
    else
    {
        ServiceModel::ServiceModelEventSource::Trace->EntityHealthBaseWithEvaluationsTrace(
            contextSequenceId,
            wformatString(aggregatedHealthState_),
            static_cast<std::uint64_t>(events_.size()),
            *unhealthyEvaluations_[0].get_EvaluationReason());
    }
}

std::wstring EntityHealthBase::ToString() const
{
    return wformatString(*this);
}

std::wstring EntityHealthBase::GetUnhealthyEvaluationDescription() const
{
    std::wstring ret;
    StringWriter writer(ret);
    for (auto const & eval : unhealthyEvaluations_)
    {
        writer.Write(eval.get_EvaluationReason()->GetUnhealthyEvaluationDescription());
        writer.WriteLine();
    }

    return ret;
}
