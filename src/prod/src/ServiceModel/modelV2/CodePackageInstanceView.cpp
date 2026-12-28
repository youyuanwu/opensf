//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Common/SizeEstimationMacros.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.serialization;
import opensf.servicemodel.modelv2;

using std::wstring;

using namespace ServiceModel::ModelV2;

INITIALIZE_SIZE_ESTIMATION(InstanceState)
INITIALIZE_SIZE_ESTIMATION(CodePackageInstanceView)

InstanceState::InstanceState(
    wstring const & state,
    Common::Win32ULong const exitCode)
    : state_(state)
    , exitCode_(exitCode)
{
}

CodePackageInstanceView::CodePackageInstanceView(
    int restartCount,
    InstanceState const & currentState,
    InstanceState const & previousState)
    : restartCount_(restartCount)
    , currentState_(currentState)
    , previousState_(previousState)
{
}
