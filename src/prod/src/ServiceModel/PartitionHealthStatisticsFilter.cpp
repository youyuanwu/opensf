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

PartitionHealthStatisticsFilter::PartitionHealthStatisticsFilter()
    : HealthStatisticsFilter()
{
}

PartitionHealthStatisticsFilter::PartitionHealthStatisticsFilter(
    bool excludeHealthStatistics)
    : HealthStatisticsFilter(excludeHealthStatistics)
{
}

PartitionHealthStatisticsFilter::PartitionHealthStatisticsFilter(PartitionHealthStatisticsFilter && other)
    : HealthStatisticsFilter(std::move(other))
{
}

PartitionHealthStatisticsFilter & PartitionHealthStatisticsFilter::operator =(PartitionHealthStatisticsFilter && other)
{
    HealthStatisticsFilter::operator=(std::move(other));
    return *this;
}

PartitionHealthStatisticsFilter::~PartitionHealthStatisticsFilter()
{
}

ErrorCode PartitionHealthStatisticsFilter::FromPublicApi(FABRIC_PARTITION_HEALTH_STATISTICS_FILTER const & publicFilter)
{
    SetExcludeHealthStatistics(publicFilter.ExcludeHealthStatistics == 1);

    return ErrorCode::Success();
}

std::wstring PartitionHealthStatisticsFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<PartitionHealthStatisticsFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode PartitionHealthStatisticsFilter::FromString(
    std::wstring const & str,
    /* [out] */ PartitionHealthStatisticsFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
