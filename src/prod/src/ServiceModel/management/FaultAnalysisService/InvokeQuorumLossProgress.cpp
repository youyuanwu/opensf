// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.servicemodel.faultanalysis;

using namespace Common;

using namespace Management::FaultAnalysisService;

StringLiteral const TraceComponent("InvokeQuorumLossProgress");

InvokeQuorumLossProgress::InvokeQuorumLossProgress()
    : state_(TestCommandProgressState::Invalid)
    , result_()
{
}

InvokeQuorumLossProgress::InvokeQuorumLossProgress(InvokeQuorumLossProgress && other) 
    : state_(std::move(other.state_))
    , result_(std::move(other.result_))
{
}

InvokeQuorumLossProgress & InvokeQuorumLossProgress::operator=(InvokeQuorumLossProgress && other) 
{
    if (this != &other)
    {
        state_ = std::move(other.state_);
        result_ = std::move(other.result_);
    }

    return *this;
}

InvokeQuorumLossProgress::InvokeQuorumLossProgress(
    TestCommandProgressState::Enum state,
    std::shared_ptr<InvokeQuorumLossResult> && result)
    : state_(state)
    , result_(std::move(result))
{ 
}

Common::ErrorCode InvokeQuorumLossProgress::FromPublicApi(/* [in] */ FABRIC_PARTITION_QUORUM_LOSS_PROGRESS const & publicProgress)
{
    state_ = TestCommandProgressState::FromPublicApi(publicProgress.State);

    InvokeQuorumLossResult result;
    auto error = result.FromPublicApi(*publicProgress.Result);

    if (!error.IsSuccess())
    {
        return error;
    }

    result_ = std::make_shared<InvokeQuorumLossResult>(result);

    return ErrorCodeValue::Success;
}

void InvokeQuorumLossProgress::ToPublicApi(
    /* [in] */ ScopedHeap & heap,
    /* [out] */ FABRIC_PARTITION_QUORUM_LOSS_PROGRESS & progress) const
{
    if (result_)
    {
        auto resultPtr = heap.AddItem<FABRIC_PARTITION_QUORUM_LOSS_RESULT>();
        result_->ToPublicApi(heap, *resultPtr);
        progress.Result = resultPtr.GetRawPointer();
    }

    progress.State = TestCommandProgressState::ToPublicApi(state_);
}
