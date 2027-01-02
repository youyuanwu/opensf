// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.json;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

namespace ServiceModel
{
    struct ClusterHealthStatisticsFilterJson
    {
        std::optional<bool> ExcludeHealthStatistics;
        std::optional<bool> IncludeSystemApplicationHealthStatistics;
    };
}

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
    return opensf::json::write_legacy_utf16(ClusterHealthStatisticsFilterJson{
        ExcludeHealthStatistics, includeSystemApplicationHealthStatistics_}).value_or(L"");
}

ErrorCode ClusterHealthStatisticsFilter::FromString(
    std::wstring const & str,
    /* [out] */ ClusterHealthStatisticsFilter & filter)
{
    auto input = opensf::json::read_legacy_object<ClusterHealthStatisticsFilterJson>(str);
    if (!input) { return ErrorCodeValue::SerializationError; }
    if (input->ExcludeHealthStatistics) { filter.SetExcludeHealthStatistics(*input->ExcludeHealthStatistics); }
    if (input->IncludeSystemApplicationHealthStatistics)
    {
        filter.includeSystemApplicationHealthStatistics_ = *input->IncludeSystemApplicationHealthStatistics;
    }
    return ErrorCode::Success();
}
