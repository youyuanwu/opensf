// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

ApplicationHealthStatisticsFilter::ApplicationHealthStatisticsFilter()
    : HealthStatisticsFilter()
{
}

ApplicationHealthStatisticsFilter::ApplicationHealthStatisticsFilter(
    bool excludeHealthStatistics)
    : HealthStatisticsFilter(excludeHealthStatistics)
{
}

ApplicationHealthStatisticsFilter::ApplicationHealthStatisticsFilter(ApplicationHealthStatisticsFilter && other)
    : HealthStatisticsFilter(std::move(other))
{
}

ApplicationHealthStatisticsFilter & ApplicationHealthStatisticsFilter::operator =(ApplicationHealthStatisticsFilter && other)
{
    HealthStatisticsFilter::operator=(std::move(other));
    return *this;
}

ApplicationHealthStatisticsFilter::~ApplicationHealthStatisticsFilter()
{
}

ErrorCode ApplicationHealthStatisticsFilter::FromPublicApi(FABRIC_APPLICATION_HEALTH_STATISTICS_FILTER const & publicFilter)
{
    SetExcludeHealthStatistics(publicFilter.ExcludeHealthStatistics == 1);

    return ErrorCode::Success();
}

std::wstring ApplicationHealthStatisticsFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ApplicationHealthStatisticsFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode ApplicationHealthStatisticsFilter::FromString(
    std::wstring const & str,
    /* [out] */ ApplicationHealthStatisticsFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
