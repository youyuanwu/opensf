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

ClusterHealthStatisticsFilter::ClusterHealthStatisticsFilter()
    : HealthStatisticsFilter()
    , includeSystemApplicationHealthStatistics_(false)
{
}

ClusterHealthStatisticsFilter::ClusterHealthStatisticsFilter(
    bool excludeHealthStatistics)
    : HealthStatisticsFilter(excludeHealthStatistics)
    , includeSystemApplicationHealthStatistics_(false)
{
}

ClusterHealthStatisticsFilter::ClusterHealthStatisticsFilter(
    bool excludeHealthStatistics,
    bool includeSystemApplicationHealthStatistics)
    : HealthStatisticsFilter(excludeHealthStatistics)
    , includeSystemApplicationHealthStatistics_(includeSystemApplicationHealthStatistics)
{
}

ClusterHealthStatisticsFilter::~ClusterHealthStatisticsFilter()
{
}

ErrorCode ClusterHealthStatisticsFilter::FromPublicApi(FABRIC_CLUSTER_HEALTH_STATISTICS_FILTER const & publicFilter)
{
    SetExcludeHealthStatistics(publicFilter.ExcludeHealthStatistics == 1);
    includeSystemApplicationHealthStatistics_ = (publicFilter.IncludeSystemApplicationHealthStatistics == true);
    return ErrorCode::Success();
}

std::wstring ClusterHealthStatisticsFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ClusterHealthStatisticsFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode ClusterHealthStatisticsFilter::FromString(
    std::wstring const & str,
    /* [out] */ ClusterHealthStatisticsFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
