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

ServiceHealthStatesFilter::ServiceHealthStatesFilter()
    : healthStateFilter_(0)
{
}

ServiceHealthStatesFilter::ServiceHealthStatesFilter(HealthStateFilterMask healthStateFilter)
    : healthStateFilter_(healthStateFilter)
{
}

ServiceHealthStatesFilter::~ServiceHealthStatesFilter()
{
}

bool ServiceHealthStatesFilter::IsRespected(FABRIC_HEALTH_STATE healthState) const
{
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, healthState);
}

ErrorCode ServiceHealthStatesFilter::FromPublicApi(FABRIC_SERVICE_HEALTH_STATES_FILTER const & publicServiceHealthStatesFilter)
{
    healthStateFilter_ = publicServiceHealthStatesFilter.HealthStateFilter;

    return ErrorCode::Success();
}

std::wstring ServiceHealthStatesFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ServiceHealthStatesFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode ServiceHealthStatesFilter::FromString(
    std::wstring const & str,
    /* [out] */ ServiceHealthStatesFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
