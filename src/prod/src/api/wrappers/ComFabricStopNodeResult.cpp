// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "api/wrappers/ComClientResultTypes.h"
#include "api/definitions/InterfacePointers.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IStopNodeResult.h"
#include "api/wrappers/ComFabricStopNodeResult.h"

using Common::ComUtility;

using namespace Common;
using namespace Api;
using namespace std;

using namespace Management::FaultAnalysisService;

ComFabricStopNodeResult::ComFabricStopNodeResult(
    IStopNodeResultPtr const& impl)
    : impl_(impl)
    , heap_()
{
}

FABRIC_NODE_RESULT * STDMETHODCALLTYPE ComFabricStopNodeResult::get_Result()
{
    auto result = impl_->GetNodeResult();
    auto stopNodeResultPtr = heap_.AddItem<FABRIC_NODE_RESULT>();
    result->ToPublicApi(heap_, *stopNodeResultPtr);

    return stopNodeResultPtr.GetRawPointer();
}
