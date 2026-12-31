// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/INodeTransitionProgressResult.h"
#include "NodeTransitionProgressResult.h"

using namespace Management::FaultAnalysisService;
using namespace Client;

NodeTransitionProgressResult::NodeTransitionProgressResult(
    std::shared_ptr<NodeTransitionProgress> && progress)
    : progress_(std::move(progress))
{
}

std::shared_ptr<NodeTransitionProgress> const & NodeTransitionProgressResult::GetProgress()
{
    return progress_;
}
