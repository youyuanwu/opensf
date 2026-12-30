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

ApplicationHealthStatesFilter::ApplicationHealthStatesFilter()
    : healthStateFilter_(0)
{
}

ApplicationHealthStatesFilter::ApplicationHealthStatesFilter(HealthStateFilterMask healthStateFilter)
    : healthStateFilter_(healthStateFilter)
{
}

ApplicationHealthStatesFilter::~ApplicationHealthStatesFilter()
{
}

bool ApplicationHealthStatesFilter::IsRespected(FABRIC_HEALTH_STATE healthState) const
{
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, healthState);
}

ErrorCode ApplicationHealthStatesFilter::FromPublicApi(FABRIC_APPLICATION_HEALTH_STATES_FILTER const & publicApplicationHealthStatesFilter)
{
    healthStateFilter_ = publicApplicationHealthStatesFilter.HealthStateFilter;

    return ErrorCode::Success();
}

wstring ApplicationHealthStatesFilter::ToString() const
{
    wstring objectString;
    auto error = opensf::serialize_json(const_cast<ApplicationHealthStatesFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return wstring();
    }

    return objectString;
}

ErrorCode ApplicationHealthStatesFilter::FromString(
    wstring const & str,
    /* [out] */ ApplicationHealthStatesFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
