//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.chaos;

#include "api/definitions/IChaosDescriptionResult.h"
#include "ChaosDescriptionResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

ChaosDescriptionResult::ChaosDescriptionResult(
    shared_ptr<ChaosDescription> && chaosDescription)
    : chaosDescription_(move(chaosDescription))
{
}

std::shared_ptr<ChaosDescription> const & ChaosDescriptionResult::GetChaos()
{
    return chaosDescription_;
}
