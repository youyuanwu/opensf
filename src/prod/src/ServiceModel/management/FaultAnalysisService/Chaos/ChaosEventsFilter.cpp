//------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation. All rights reserved.
//------------------------------------------------------------------------------

#include "Common/DateTimeInterop.h"
#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.servicemodel.chaos;

using namespace Common;
using namespace ServiceModel;
using namespace std;

using namespace Management::FaultAnalysisService;

StringLiteral const TraceComponent("ChaosEventsFilter");

ChaosEventsFilter::ChaosEventsFilter()
: startTimeUtc_()
, endTimeUtc_()
{
}

ChaosEventsFilter::ChaosEventsFilter(
    DateTime const& startTimeUtc,
    DateTime const& endTimeUtc)
    : startTimeUtc_(startTimeUtc)
    , endTimeUtc_(endTimeUtc)
{
}

Common::ErrorCode ChaosEventsFilter::FromPublicApi(
    FABRIC_CHAOS_EVENTS_SEGMENT_FILTER const & publicFilter)
{
    startTimeUtc_ = Common::DateTimeInterop::FromFileTime(publicFilter.StartTimeUtc);
    endTimeUtc_ = Common::DateTimeInterop::FromFileTime(publicFilter.EndTimeUtc);

    return ErrorCodeValue::Success;
}

void ChaosEventsFilter::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_EVENTS_SEGMENT_FILTER & result) const
{
    (void)heap;
    result.StartTimeUtc = Common::DateTimeInterop::ToFileTime(startTimeUtc_);
    result.EndTimeUtc = Common::DateTimeInterop::ToFileTime(endTimeUtc_);
}
