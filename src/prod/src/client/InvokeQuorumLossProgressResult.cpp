// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <sal.h>
#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IInvokeQuorumLossProgressResult.h"
#include "InvokeQuorumLossProgressResult.h"

using namespace std;
using namespace Management::FaultAnalysisService;
using namespace Client;

InvokeQuorumLossProgressResult::InvokeQuorumLossProgressResult(
    shared_ptr<InvokeQuorumLossProgress> && progress)
    : invokeQuorumLossProgress_(move(progress))
{
}

shared_ptr<InvokeQuorumLossProgress> const & InvokeQuorumLossProgressResult::GetProgress()
{
    return invokeQuorumLossProgress_;
}

