// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IMovePrimaryResult.h"
#include "MovePrimaryResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

MovePrimaryResult::MovePrimaryResult(
    MovePrimaryStatus && status)
    : status_(move(status))
{
}

shared_ptr<PrimaryMoveResult> const & MovePrimaryResult::GetMovePrimaryResult()
{
    return status_.GetMovePrimaryResult();
}
