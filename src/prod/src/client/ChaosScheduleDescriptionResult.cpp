//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.chaos;

#include "api/definitions/IChaosScheduleDescriptionResult.h"
#include "ChaosScheduleDescriptionResult.h"

using namespace Management::FaultAnalysisService;
using namespace Client;

ChaosScheduleDescriptionResult::ChaosScheduleDescriptionResult(
    std::shared_ptr<ChaosScheduleDescription> && chaosScheduleDescription)
    : chaosScheduleDescription_(std::move(chaosScheduleDescription))
{
}

std::shared_ptr<ChaosScheduleDescription> const & ChaosScheduleDescriptionResult::GetChaosSchedule()
{
    return chaosScheduleDescription_;
}
