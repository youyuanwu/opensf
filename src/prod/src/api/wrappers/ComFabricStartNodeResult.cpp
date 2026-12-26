// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "api/wrappers/ComClientResultTypes.h"
#include "api/definitions/InterfacePointers.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IStartNodeResult.h"
#include "api/wrappers/ComFabricStartNodeResult.h"

using Common::ComUtility;

using namespace Common;
using namespace Api;
using namespace std;

using namespace Management::FaultAnalysisService;

ComFabricStartNodeResult::ComFabricStartNodeResult(
    IStartNodeResultPtr const& impl)
    : impl_(impl)
    , heap_()
{
}

FABRIC_NODE_RESULT * STDMETHODCALLTYPE ComFabricStartNodeResult::get_Result()
{
    auto result = impl_->GetNodeResult();
    auto startNodeResultPtr = heap_.AddItem<FABRIC_NODE_RESULT>();
    result->ToPublicApi(heap_, *startNodeResultPtr);

    return startNodeResultPtr.GetRawPointer();
}
