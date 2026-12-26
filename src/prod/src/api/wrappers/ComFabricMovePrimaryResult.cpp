// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "api/wrappers/ComClientResultTypes.h"
#include "api/definitions/InterfacePointers.h"

import std;
import opensf.servicemodel.faultanalysis;

#include "api/definitions/IMovePrimaryResult.h"
#include "api/wrappers/ComFabricMovePrimaryResult.h"

using Common::ComUtility;

using namespace Common;
using namespace Api;
using namespace std;

using namespace Management::FaultAnalysisService;

ComFabricMovePrimaryResult::ComFabricMovePrimaryResult(
    IMovePrimaryResultPtr const& impl)
    : impl_(impl)
    , heap_()
{
}

FABRIC_MOVE_PRIMARY_RESULT * STDMETHODCALLTYPE ComFabricMovePrimaryResult::get_Result()
{
    auto result = impl_->GetMovePrimaryResult();
    auto movePrimaryResultPtr = heap_.AddItem<FABRIC_MOVE_PRIMARY_RESULT>();
    result->ToPublicApi(heap_, *movePrimaryResultPtr);

    return movePrimaryResultPtr.GetRawPointer();
}
