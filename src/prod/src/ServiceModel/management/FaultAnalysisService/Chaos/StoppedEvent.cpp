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
using namespace std;

using namespace Management::FaultAnalysisService;
using enum FABRIC_CHAOS_EVENT_KIND;

StringLiteral const TraceComponent("StoppedEvent");

StoppedEvent::StoppedEvent()
: ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_STOPPED)
, reason_()
{
}

StoppedEvent::StoppedEvent(
    DateTime timeStampUtc,
    std::wstring const & reason)
    : ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_STOPPED, timeStampUtc)
    , reason_(reason)
{
}

StoppedEvent::StoppedEvent(StoppedEvent && other)
: ChaosEventBase(move(other))
, reason_(move(other.reason_))
{
}

StoppedEvent & StoppedEvent::operator = (StoppedEvent && other)
{
    if (this != &other)
    {
        reason_ = move(other.reason_);
    }

    ChaosEventBase::operator=(move(other));

    return *this;
}

ErrorCode StoppedEvent::FromPublicApi(
    FABRIC_CHAOS_EVENT const & publicEvent)
{
    ErrorCode error(ErrorCodeValue::Success);

    FABRIC_STOPPED_EVENT * publicStoppedEvent = reinterpret_cast<FABRIC_STOPPED_EVENT *>(publicEvent.Value);

    timeStampUtc_ = Common::DateTimeInterop::FromFileTime(publicStoppedEvent->TimeStampUtc);

    auto hr = StringUtility::LpcwstrToWstring(
        publicStoppedEvent->Reason, 
        false, 
        ParameterValidator::MinStringSize, 
        ParameterValidator::MaxStringSize, 
        reason_);

    if (hr < 0)
    {
        error = ErrorCode::FromHResult(hr);
        Trace.WriteError(TraceComponent, "StoppedEvent::FromPublicApi/Failed to parse Reason: {0}", hr);
        return error;
    }

    return error;
}

ErrorCode StoppedEvent::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_EVENT & result) const
{
    auto publicStoppedEvent = heap.AddItem<FABRIC_STOPPED_EVENT>();
    publicStoppedEvent->TimeStampUtc = Common::DateTimeInterop::ToFileTime(timeStampUtc_);
    publicStoppedEvent->Reason = heap.AddString(reason_);

    result.Kind = FABRIC_CHAOS_EVENT_KIND_STOPPED;
    result.Value = publicStoppedEvent.GetRawPointer();

    return ErrorCode::Success();
}
