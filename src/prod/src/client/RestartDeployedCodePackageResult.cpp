// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IRestartDeployedCodePackageResult.h"
#include "RestartDeployedCodePackageResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

RestartDeployedCodePackageResult::RestartDeployedCodePackageResult(
    RestartDeployedCodePackageStatus && status)
    : status_(move(status))
{
}

shared_ptr<DeployedCodePackageResult> const & RestartDeployedCodePackageResult::GetRestartDeployedCodePackageResult()
{
    return status_.GetRestartDeployedCodePackageResult();
}
