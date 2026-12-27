// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IRestartPartitionProgressResult.h"
#include "RestartPartitionProgressResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

RestartPartitionProgressResult::RestartPartitionProgressResult(
    shared_ptr<RestartPartitionProgress> && progress)
    : restartPartitionProgress_(move(progress))
{
}

shared_ptr<RestartPartitionProgress> const & RestartPartitionProgressResult::GetProgress()
{
    return restartPartitionProgress_;
}
