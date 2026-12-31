// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.fabrictypes;
import opensf.servicemodel.faultanalysis;

using namespace Common;
using namespace Management::FaultAnalysisService;

StringLiteral const TraceComponent("StartNodeStatus");

StartNodeStatus::StartNodeStatus()
: nodeResult_()
{
}

StartNodeStatus::StartNodeStatus(
    std::shared_ptr<Management::FaultAnalysisService::NodeResult> && nodeResult)
    : nodeResult_(std::move(nodeResult))
{
}

StartNodeStatus::StartNodeStatus(StartNodeStatus && other)
: nodeResult_(std::move(other.nodeResult_))
{
}

StartNodeStatus & StartNodeStatus::operator=(StartNodeStatus && other)
{
    if (this != &other)
    {
        nodeResult_ = std::move(other.nodeResult_);
    }

    return *this;
}

std::shared_ptr<NodeResult> const & StartNodeStatus::GetNodeResult()
{
    return nodeResult_;
}

Common::ErrorCode StartNodeStatus::FromPublicApi(/* [in] */ FABRIC_START_NODE_STATUS const & publicResult)
{
    NodeResult nodeResult;
    auto error = nodeResult.FromPublicApi(*publicResult.NodeResult);

    if (!error.IsSuccess())
    {
        Trace.WriteWarning(TraceComponent, "StartNodeStatus::FromPublicApi/Failed at nodeResult.FromPublicApi");
        return error;
    }

    nodeResult_ = std::make_shared<NodeResult>(nodeResult);

    return ErrorCodeValue::Success;
}

void StartNodeStatus::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_START_NODE_STATUS & publicResult) const
{
    if (nodeResult_)
    {
        auto resultPtr = heap.AddItem<FABRIC_NODE_RESULT>();

        nodeResult_->ToPublicApi(heap, *resultPtr);

        publicResult.NodeResult = resultPtr.GetRawPointer();
    }
}
