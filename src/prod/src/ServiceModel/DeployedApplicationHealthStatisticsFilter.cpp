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

DeployedApplicationHealthStatisticsFilter::DeployedApplicationHealthStatisticsFilter()
    : HealthStatisticsFilter()
{
}

DeployedApplicationHealthStatisticsFilter::DeployedApplicationHealthStatisticsFilter(
    bool excludeHealthStatistics)
    : HealthStatisticsFilter(excludeHealthStatistics)
{
}

DeployedApplicationHealthStatisticsFilter::DeployedApplicationHealthStatisticsFilter(DeployedApplicationHealthStatisticsFilter && other)
    : HealthStatisticsFilter(std::move(other))
{
}

DeployedApplicationHealthStatisticsFilter & DeployedApplicationHealthStatisticsFilter::operator =(DeployedApplicationHealthStatisticsFilter && other)
{
    HealthStatisticsFilter::operator=(std::move(other));
    return *this;
}

DeployedApplicationHealthStatisticsFilter::~DeployedApplicationHealthStatisticsFilter()
{
}

ErrorCode DeployedApplicationHealthStatisticsFilter::FromPublicApi(FABRIC_DEPLOYED_APPLICATION_HEALTH_STATISTICS_FILTER const & publicFilter)
{
    SetExcludeHealthStatistics(publicFilter.ExcludeHealthStatistics == 1);

    return ErrorCode::Success();
}

std::wstring DeployedApplicationHealthStatisticsFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<DeployedApplicationHealthStatisticsFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode DeployedApplicationHealthStatisticsFilter::FromString(
    std::wstring const & str,
    /* [out] */ DeployedApplicationHealthStatisticsFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
