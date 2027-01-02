// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.json;
import opensf.servicemodel.health;

using namespace Common;
using namespace ServiceModel;

namespace ServiceModel
{
    struct HealthStatisticsFilterJson
    {
        std::optional<bool> ExcludeHealthStatistics;
    };
}

HealthStatisticsFilter::HealthStatisticsFilter()
    : excludeHealthStatistics_(false)
{
}

HealthStatisticsFilter::HealthStatisticsFilter(bool excludeHealthStatistics)
    : excludeHealthStatistics_(excludeHealthStatistics)
{
}

HealthStatisticsFilter::~HealthStatisticsFilter()
{
}

std::wstring HealthStatisticsFilter::ToJsonString() const
{
    return opensf::json::write_legacy_utf16(HealthStatisticsFilterJson{excludeHealthStatistics_}).value_or(L"");
}

ErrorCode HealthStatisticsFilter::FromJsonString(std::wstring const & str)
{
    auto input = opensf::json::read_legacy_object<HealthStatisticsFilterJson>(str);
    if (!input) { return ErrorCodeValue::SerializationError; }
    excludeHealthStatistics_ = input->ExcludeHealthStatistics.value_or(excludeHealthStatistics_);
    return ErrorCode::Success();
}
