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

ServiceHealthStatisticsFilter::ServiceHealthStatisticsFilter()
    : HealthStatisticsFilter()
{
}

ServiceHealthStatisticsFilter::ServiceHealthStatisticsFilter(
    bool excludeHealthStatistics)
    : HealthStatisticsFilter(excludeHealthStatistics)
{
}

ServiceHealthStatisticsFilter::ServiceHealthStatisticsFilter(ServiceHealthStatisticsFilter && other)
    : HealthStatisticsFilter(std::move(other))
{
}

ServiceHealthStatisticsFilter & ServiceHealthStatisticsFilter::operator =(ServiceHealthStatisticsFilter && other)
{
    HealthStatisticsFilter::operator=(std::move(other));
    return *this;
}

ServiceHealthStatisticsFilter::~ServiceHealthStatisticsFilter()
{
}

ErrorCode ServiceHealthStatisticsFilter::FromPublicApi(FABRIC_SERVICE_HEALTH_STATISTICS_FILTER const & publicFilter)
{
    SetExcludeHealthStatistics(publicFilter.ExcludeHealthStatistics == 1);

    return ErrorCode::Success();
}

std::wstring ServiceHealthStatisticsFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ServiceHealthStatisticsFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode ServiceHealthStatisticsFilter::FromString(
    std::wstring const & str,
    /* [out] */ ServiceHealthStatisticsFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
