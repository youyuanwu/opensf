// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace std;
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
    : HealthStatisticsFilter(move(other))
{
}

ApplicationHealthStatisticsFilter & ApplicationHealthStatisticsFilter::operator =(ApplicationHealthStatisticsFilter && other)
{
    HealthStatisticsFilter::operator=(move(other));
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

wstring ApplicationHealthStatisticsFilter::ToString() const
{
    wstring objectString;
    auto error = opensf::serialize_json(const_cast<ApplicationHealthStatisticsFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return wstring();
    }

    return objectString;
}

ErrorCode ApplicationHealthStatisticsFilter::FromString(
    wstring const & str,
    /* [out] */ ApplicationHealthStatisticsFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
