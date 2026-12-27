// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IStartNodeResult.h"
#include "StartNodeResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

StartNodeResult::StartNodeResult(
    StartNodeStatus && nodeStatus)
    : nodeStatus_(move(nodeStatus))
{
}

shared_ptr<NodeResult> const & StartNodeResult::GetNodeResult()
{
    return nodeStatus_.GetNodeResult();
}
