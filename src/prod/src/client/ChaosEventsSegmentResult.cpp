//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.chaos;

#include "api/definitions/IChaosEventsSegmentResult.h"
#include "ChaosEventsSegmentResult.h"

using namespace Management::FaultAnalysisService;
using namespace Client;

ChaosEventsSegmentResult::ChaosEventsSegmentResult(
    std::shared_ptr<ChaosEventsSegment> && chaosEventsSegment)
    : chaosEventsSegment_(std::move(chaosEventsSegment))
{
}

std::shared_ptr<ChaosEventsSegment> const & ChaosEventsSegmentResult::GetChaosEvents()
{
    return chaosEventsSegment_;
}
