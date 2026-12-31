// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentRoot.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IInvokeDataLossProgressResult.h"
#include "InvokeDataLossProgressResult.h"

using namespace Management::FaultAnalysisService;
using namespace Client;

InvokeDataLossProgressResult::InvokeDataLossProgressResult(
    std::shared_ptr<InvokeDataLossProgress> && progress)
    : invokeDataLossProgress_(std::move(progress))
{
}

std::shared_ptr<InvokeDataLossProgress> const & InvokeDataLossProgressResult::GetProgress()
{
    return invokeDataLossProgress_;
}
