// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IMoveSecondaryResult.h"
#include "MoveSecondaryResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

MoveSecondaryResult::MoveSecondaryResult(
    MoveSecondaryStatus && status)
    : status_(move(status))
{
}

shared_ptr<SecondaryMoveResult> const & MoveSecondaryResult::GetMoveSecondaryResult()
{
    return status_.GetMoveSecondaryResult();
}
