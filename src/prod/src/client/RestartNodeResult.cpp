// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IRestartNodeResult.h"
#include "RestartNodeResult.h"

using namespace Management::FaultAnalysisService;
using namespace Client;

RestartNodeResult::RestartNodeResult(
    RestartNodeStatus && nodeStatus)
    : nodeStatus_(std::move(nodeStatus))
{
}

std::shared_ptr<NodeResult> const & RestartNodeResult::GetNodeResult()
{
    return nodeStatus_.GetNodeResult();
}
