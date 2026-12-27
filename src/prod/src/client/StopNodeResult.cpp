// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IStopNodeResult.h"
#include "StopNodeResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

StopNodeResult::StopNodeResult(
    StopNodeStatus && nodeStatus)
    : nodeStatus_(move(nodeStatus))
{
}

shared_ptr<NodeResult> const & StopNodeResult::GetNodeResult()
{
    return nodeStatus_.GetNodeResult();
}
