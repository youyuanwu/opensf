
//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.chaos;

using namespace Common;
using namespace ServiceModel;

using namespace Management::FaultAnalysisService;

StringLiteral const TraceComponent("SetChaosScheduleDescription");

SetChaosScheduleDescription::SetChaosScheduleDescription()
: chaosScheduleDescriptionUPtr_()
{
}

SetChaosScheduleDescription::SetChaosScheduleDescription(SetChaosScheduleDescription && other)
: chaosScheduleDescriptionUPtr_(std::move(other.chaosScheduleDescriptionUPtr_))
{
}

SetChaosScheduleDescription & SetChaosScheduleDescription::operator =(SetChaosScheduleDescription && other)
{
    if (this != &other)
    {
        chaosScheduleDescriptionUPtr_ = std::move(other.chaosScheduleDescriptionUPtr_);
    }

    return *this;
}

SetChaosScheduleDescription::SetChaosScheduleDescription(std::unique_ptr<ChaosScheduleDescription> && chaosScheduleDescription)
: chaosScheduleDescriptionUPtr_(std::move(chaosScheduleDescription))
{
}

Common::ErrorCode SetChaosScheduleDescription::FromPublicApi(
    FABRIC_CHAOS_SERVICE_SCHEDULE_DESCRIPTION const & publicDescription)
{
    ChaosScheduleDescription chaosScheduleDescription;
    auto error = chaosScheduleDescription.FromPublicApi(*publicDescription.ChaosScheduleDescription);

    if (!error.IsSuccess())
    {
        Trace.WriteWarning(TraceComponent, "SetChaosScheduleDescription::FromPublicApi/Failed at chaosScheduleDescription.FromPublicApi");
        return error;
    }

    chaosScheduleDescriptionUPtr_ = std::make_unique<ChaosScheduleDescription>(std::move(chaosScheduleDescription));

    return ErrorCodeValue::Success;
}

void SetChaosScheduleDescription::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_SERVICE_SCHEDULE_DESCRIPTION & result) const
{
    auto publicChaosScheduleDescriptionPtr = heap.AddItem<FABRIC_CHAOS_SCHEDULE_DESCRIPTION>();
    chaosScheduleDescriptionUPtr_->ToPublicApi(heap, *publicChaosScheduleDescriptionPtr);
    result.ChaosScheduleDescription = publicChaosScheduleDescriptionPtr.GetRawPointer();
}
