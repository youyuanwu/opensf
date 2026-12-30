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

StringLiteral const TraceComponent("SecondaryMoveResult");

SecondaryMoveResult::SecondaryMoveResult()
: currentSecondaryNodeName_(L"")
, newSecondaryNodeName_(L"")
, serviceName_()
, partitionId_()
{
}

SecondaryMoveResult::SecondaryMoveResult(SecondaryMoveResult && other)
: currentSecondaryNodeName_(move(other.currentSecondaryNodeName_))
, newSecondaryNodeName_(move(other.newSecondaryNodeName_))
, serviceName_(move(other.serviceName_))
, partitionId_(move(other.partitionId_))
{
}

ErrorCode SecondaryMoveResult::FromPublicApi(FABRIC_MOVE_SECONDARY_RESULT const & publicResult)
{
    auto hr = StringUtility::LpcwstrToWstring(publicResult.CurrentNodeName, true, currentSecondaryNodeName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "SecondaryMoveResult::FromPublicApi/Failed to parse NodeName");
        return ErrorCode::FromHResult(hr);
    }

    hr = StringUtility::LpcwstrToWstring(publicResult.NewNodeName, true, newSecondaryNodeName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "SecondaryMoveResult::FromPublicApi/Failed to parse NodeName");
        return ErrorCode::FromHResult(hr);
    }

    hr = NamingUri::TryParse(publicResult.ServiceName, L"TraceId", serviceName_);
    if (hr < 0)
    {
        Trace.WriteWarning(TraceComponent, "SecondaryMoveResult::FromPublicApi/Failed to parse ApplicationName");
        return ErrorCodeValue::InvalidNameUri;
    }

    partitionId_ = publicResult.PartitionId;

    return ErrorCodeValue::Success;
}

void SecondaryMoveResult::ToPublicApi(/* [in] */ ScopedHeap & heap, /* [out] */ FABRIC_MOVE_SECONDARY_RESULT & publicResult) const
{
    publicResult.CurrentNodeName = heap.AddString(currentSecondaryNodeName_);

    publicResult.NewNodeName = heap.AddString(newSecondaryNodeName_);

    publicResult.ServiceName = heap.AddString(serviceName_.Name);

    publicResult.PartitionId = partitionId_;
}

