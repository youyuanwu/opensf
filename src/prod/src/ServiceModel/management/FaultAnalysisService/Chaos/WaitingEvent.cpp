// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#include "Common/DateTimeInterop.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.tracing;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.servicemodel.chaos;

using namespace Common;
using namespace ServiceModel;

using namespace Management::FaultAnalysisService;
using enum FABRIC_CHAOS_EVENT_KIND;

StringLiteral const TraceComponent("WaitingEvent");

WaitingEvent::WaitingEvent()
: ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_WAITING)
, reason_()
{
}

WaitingEvent::WaitingEvent(
    DateTime timeStampUtc,
    std::wstring & reason)
    : ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_WAITING, timeStampUtc)
    , reason_(reason)
{
}

WaitingEvent::WaitingEvent(WaitingEvent && other)
: ChaosEventBase(std::move(other))
, reason_(std::move(other.reason_))
{
}

WaitingEvent & WaitingEvent::operator = (WaitingEvent && other)
{
    if (this != &other)
    {
        reason_ = std::move(other.reason_);
    }

    ChaosEventBase::operator=(std::move(other));

    return *this;
}

ErrorCode WaitingEvent::FromPublicApi(
    FABRIC_CHAOS_EVENT const & publicEvent)
{
    auto publicWaitingEvent = reinterpret_cast<FABRIC_WAITING_EVENT *>(publicEvent.Value);

    timeStampUtc_ = Common::DateTimeInterop::FromFileTime(publicWaitingEvent->TimeStampUtc);

    auto hr = StringUtility::LpcwstrToWstring(
        publicWaitingEvent->Reason,
        false,
        ParameterValidator::MinStringSize,
        ParameterValidator::MaxStringSize,
        reason_);
    if (hr < 0)
    {
        Trace.WriteError(TraceComponent, "WaitingEvent::FromPublicApi/Failed to parse Reason: {0}", hr);
        return ErrorCode::FromHResult(hr);
    }

    return ErrorCodeValue::Success;
}

ErrorCode WaitingEvent::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_EVENT & result) const
{
    auto publicWaitingEvent = heap.AddItem<FABRIC_WAITING_EVENT>();
    publicWaitingEvent->TimeStampUtc = Common::DateTimeInterop::ToFileTime(timeStampUtc_);
    publicWaitingEvent->Reason = heap.AddString(reason_);

    result.Kind = FABRIC_CHAOS_EVENT_KIND_WAITING;
    result.Value = publicWaitingEvent.GetRawPointer();

    return ErrorCode::Success();
}
