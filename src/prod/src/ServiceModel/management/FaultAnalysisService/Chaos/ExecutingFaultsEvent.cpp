// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#include "Common/DateTimeInterop.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.strings;
import opensf.fabrictypes;
import opensf.servicemodel.chaos;

using namespace Common;
using namespace ServiceModel;

using namespace Management::FaultAnalysisService;
using enum FABRIC_CHAOS_EVENT_KIND;

StringLiteral const TraceComponent("ExecutingFaultsEvent");

ExecutingFaultsEvent::ExecutingFaultsEvent()
: ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_EXECUTING_FAULTS)
, faults_()
{
}

ExecutingFaultsEvent::ExecutingFaultsEvent(
    DateTime timeStampUtc,
    std::vector<std::wstring> const & faults)
    : ChaosEventBase(FABRIC_CHAOS_EVENT_KIND_EXECUTING_FAULTS, timeStampUtc)
    , faults_(faults)
{
}

ExecutingFaultsEvent::ExecutingFaultsEvent(ExecutingFaultsEvent && other)
: ChaosEventBase(std::move(other))
, faults_(std::move(other.faults_))
{
}

ExecutingFaultsEvent & ExecutingFaultsEvent::operator = (ExecutingFaultsEvent && other)
{
    if (this != &other)
    {
        faults_ = std::move(other.faults_);
    }

    ChaosEventBase::operator=(std::move(other));

    return *this;
}

ErrorCode ExecutingFaultsEvent::FromPublicApi(
    FABRIC_CHAOS_EVENT const & publicEvent)
{
    FABRIC_EXECUTING_FAULTS_EVENT * publicExecutingFaultsEvent = reinterpret_cast<FABRIC_EXECUTING_FAULTS_EVENT *>(publicEvent.Value);
    
    timeStampUtc_ = Common::DateTimeInterop::FromFileTime(publicExecutingFaultsEvent->TimeStampUtc);

    faults_.clear();

    auto const * publicFaultList = publicExecutingFaultsEvent->Faults;

    for (std::size_t i = 0; i != publicFaultList->Count; ++i)
    {
        std::wstring fault;
        auto hr = StringUtility::LpcwstrToWstring(
            publicFaultList->Items[i],
            false,
            ParameterValidator::MinStringSize,
            ParameterValidator::MaxStringSize,
            fault);

        faults_.push_back(fault);

        if (hr < 0)
        {
            return ErrorCode::FromHResult(hr);
        }
    }

    return ErrorCode::Success();
}

ErrorCode ExecutingFaultsEvent::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_EVENT & result) const
{
    auto publicExecutingFaultsEvent = heap.AddItem<FABRIC_EXECUTING_FAULTS_EVENT>();
    
    publicExecutingFaultsEvent->TimeStampUtc = Common::DateTimeInterop::ToFileTime(timeStampUtc_);

    // list of faults
    auto faultList = heap.AddItem<FABRIC_STRING_LIST>();
    StringList::ToPublicAPI(heap, faults_, faultList);
    publicExecutingFaultsEvent->Faults = faultList.GetRawPointer();

    result.Kind = FABRIC_CHAOS_EVENT_KIND_EXECUTING_FAULTS;

    result.Value = publicExecutingFaultsEvent.GetRawPointer();

    return ErrorCode::Success();
}
