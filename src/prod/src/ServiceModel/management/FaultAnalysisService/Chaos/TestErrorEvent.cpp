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

StringLiteral const TraceComponent("TestErrorEvent");

TestErrorEvent::TestErrorEvent()
: ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_TEST_ERROR)
, reason_()
{
}

TestErrorEvent::TestErrorEvent(
    DateTime timeStampUtc,
    std::wstring & reason)
    : ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_TEST_ERROR, timeStampUtc)
    , reason_(reason)
{
}

TestErrorEvent::TestErrorEvent(TestErrorEvent && other)
: ChaosEventBase(std::move(other))
, reason_(std::move(reason_))
{
}

TestErrorEvent & TestErrorEvent::operator = (TestErrorEvent && other)
{
    if (this != &other)
    {
        reason_ = std::move(other.reason_);
    }

    ChaosEventBase::operator=(std::move(other));

    return *this;
}

Common::ErrorCode TestErrorEvent::FromPublicApi(
    FABRIC_CHAOS_EVENT const & publicEvent)
{
    ErrorCode error(ErrorCodeValue::Success);

    FABRIC_TEST_ERROR_EVENT * publicTestErrorEvent = reinterpret_cast<FABRIC_TEST_ERROR_EVENT *>(publicEvent.Value);

    timeStampUtc_ = Common::DateTimeInterop::FromFileTime(publicTestErrorEvent->TimeStampUtc);

    auto hr = StringUtility::LpcwstrToWstring(
        publicTestErrorEvent->Reason,
        false,
        ParameterValidator::MinStringSize,
        ParameterValidator::MaxStringSize,
        reason_);

    if (hr < 0)
    {
        Trace.WriteError(TraceComponent, "TestErrorEvent::FromPublicApi/Failed to parse Reason: {0}", hr);
        return ErrorCode::FromHResult(hr);
    }

    return error;
}

ErrorCode TestErrorEvent::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_EVENT & result) const
{
    auto publicTestErrorEvent = heap.AddItem<FABRIC_TEST_ERROR_EVENT>();
    publicTestErrorEvent->TimeStampUtc = Common::DateTimeInterop::ToFileTime(timeStampUtc_);
    publicTestErrorEvent->Reason = heap.AddString(reason_);

    result.Kind = FABRIC_CHAOS_EVENT_KIND_TEST_ERROR;
    result.Value = publicTestErrorEvent.GetRawPointer();

    return ErrorCode::Success();
}
