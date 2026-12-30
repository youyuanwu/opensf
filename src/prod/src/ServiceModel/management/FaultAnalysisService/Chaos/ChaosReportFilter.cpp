// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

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

StringLiteral const TraceComponent("ChaosReportFilter");

ChaosReportFilter::ChaosReportFilter()
: startTimeUtc_()
, endTimeUtc_()
{
}

ChaosReportFilter::ChaosReportFilter(ChaosReportFilter const & other)
: startTimeUtc_(other.startTimeUtc_)
, endTimeUtc_(other.endTimeUtc_)
{
}

ChaosReportFilter::ChaosReportFilter(ChaosReportFilter && other)
: startTimeUtc_(move(other.startTimeUtc_))
, endTimeUtc_(move(other.endTimeUtc_))
{
}

ChaosReportFilter::ChaosReportFilter(
    DateTime const& startTimeUtc,
    DateTime const& endTimeUtc)
    : startTimeUtc_(startTimeUtc)
    , endTimeUtc_(endTimeUtc)
{
}

Common::ErrorCode ChaosReportFilter::FromPublicApi(
    FABRIC_CHAOS_REPORT_FILTER const & publicFilter)
{
    startTimeUtc_ = Common::DateTimeInterop::FromFileTime(publicFilter.StartTimeUtc);
    endTimeUtc_ = Common::DateTimeInterop::FromFileTime(publicFilter.EndTimeUtc);

    return ErrorCodeValue::Success;
}

void ChaosReportFilter::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_REPORT_FILTER & result) const
{
    (void)heap;
    result.StartTimeUtc = Common::DateTimeInterop::ToFileTime(startTimeUtc_);
    result.EndTimeUtc = Common::DateTimeInterop::ToFileTime(endTimeUtc_);
}

Common::ErrorCode ChaosReportFilter::FromPublicApi(
    FABRIC_CHAOS_EVENTS_SEGMENT_FILTER const & publicFilter)
{
    startTimeUtc_ = Common::DateTimeInterop::FromFileTime(publicFilter.StartTimeUtc);
    endTimeUtc_ = Common::DateTimeInterop::FromFileTime(publicFilter.EndTimeUtc);

    return ErrorCodeValue::Success;
}

void ChaosReportFilter::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_CHAOS_EVENTS_SEGMENT_FILTER & result) const
{
    (void)heap;
    result.StartTimeUtc = Common::DateTimeInterop::ToFileTime(startTimeUtc_);
    result.EndTimeUtc = Common::DateTimeInterop::ToFileTime(endTimeUtc_);
}
