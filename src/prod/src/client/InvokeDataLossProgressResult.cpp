// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IInvokeDataLossProgressResult.h"
#include "InvokeDataLossProgressResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

InvokeDataLossProgressResult::InvokeDataLossProgressResult(
    shared_ptr<InvokeDataLossProgress> && progress)
    : invokeDataLossProgress_(move(progress))
{
}

shared_ptr<InvokeDataLossProgress> const & InvokeDataLossProgressResult::GetProgress()
{
    return invokeDataLossProgress_;
}
