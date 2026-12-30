// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.faultanalysis;

using namespace Common;
using namespace std;

using namespace Management::FaultAnalysisService;

StringLiteral const TraceComponent("NodeResult");

NodeResult::NodeResult()
    :nodeName_()
    , nodeInstanceId_()
{
}

NodeResult::NodeResult(NodeResult && other)
    :nodeName_(move(other.nodeName_))
    , nodeInstanceId_(move(other.nodeInstanceId_))
{
}

ErrorCode NodeResult::FromPublicApi(FABRIC_NODE_RESULT const & publicResult)
{
    auto hr = StringUtility::LpcwstrToWstring(publicResult.NodeName, true, nodeName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "NodeResult::FromPublicApi/Failed to parse NodeName");
        return ErrorCode::FromHResult(hr);
    }

    nodeInstanceId_ = publicResult.NodeInstance;

    return ErrorCodeValue::Success;
}

void NodeResult::ToPublicApi(/* [in] */ ScopedHeap & heap, /* [out] */ FABRIC_NODE_RESULT & publicResult) const
{
    publicResult.NodeName = heap.AddString(nodeName_);

    publicResult.NodeInstance = nodeInstanceId_;
}

