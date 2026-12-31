// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTimeInterop.h"
#include "Common/ScopedHeap.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.servicemodel.query;

using namespace std;
using namespace Common;
using namespace ServiceModel;

LoadMetricReport::LoadMetricReport(
    std::wstring const & name,
    unsigned int value,
    double currentValue,
    Common::DateTime lastReportedTime)
    : name_(name)
    , value_(value)
    , currentValue_(currentValue)
    , lastReportedTime_(lastReportedTime)
{
}

LoadMetricReport::LoadMetricReport()
    : lastReportedTime_(DateTime::Zero)
{
}

LoadMetricReport::LoadMetricReport(LoadMetricReport && other)
    : name_(move(other.name_)),
      value_(move(other.value_)),
      currentValue_(move(other.currentValue_)),
      lastReportedTime_(move(other.lastReportedTime_))
{
}

LoadMetricReport & LoadMetricReport::operator=(LoadMetricReport && other)
{
    if (this != &other)
    {
        name_ = move(other.name_);
        value_ = move(other.value_);
        currentValue_ = move(other.currentValue_);
        lastReportedTime_ = move(other.lastReportedTime_);
    }

    return *this;
}

ErrorCode LoadMetricReport::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_LOAD_METRIC_REPORT & publicResult) const
{
    publicResult.Name = heap.AddString(name_);
    publicResult.Value = static_cast<Common::Win32ULong>(value_);
    publicResult.LastReportedUtc = Common::DateTimeInterop::ToFileTime(lastReportedTime_);

    auto publicResultEx1 = heap.AddItem<FABRIC_LOAD_METRIC_REPORT_EX1>();
    publicResultEx1->CurrentValue = currentValue_;

    publicResult.Reserved = publicResultEx1.GetRawPointer();

    return ErrorCode::Success();
}

Common::ErrorCode LoadMetricReport::FromPublicApi(/* [in] */ FABRIC_LOAD_METRIC_REPORT const& publicResult)
{
    name_ = wstring(publicResult.Name);
    value_ = static_cast<Common::Win32ULong>(publicResult.Value);
    lastReportedTime_ = Common::DateTimeInterop::FromFileTime(publicResult.LastReportedUtc);

    if (publicResult.Reserved != nullptr)
    {
        FABRIC_LOAD_METRIC_REPORT_EX1 const & publicResultEx1 =
            *(static_cast<FABRIC_LOAD_METRIC_REPORT_EX1*>(publicResult.Reserved));
        currentValue_ = publicResultEx1.CurrentValue;
    }

    return ErrorCode::Success();
}

void LoadMetricReport::WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring LoadMetricReport::ToString() const
{
    return wformatString("Name = {0}, Value = {1}, ReportedAt = {2}, CurrentValue = {3}", name_, value_, lastReportedTime_, currentValue_);
}
