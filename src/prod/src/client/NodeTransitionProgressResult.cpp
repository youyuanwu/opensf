// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/INodeTransitionProgressResult.h"
#include "NodeTransitionProgressResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

NodeTransitionProgressResult::NodeTransitionProgressResult(
    shared_ptr<NodeTransitionProgress> && progress)
    : progress_(move(progress))
{
}

shared_ptr<NodeTransitionProgress> const & NodeTransitionProgressResult::GetProgress()
{
    return progress_;
}
