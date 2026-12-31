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

NodeHealthStatesFilter::NodeHealthStatesFilter()
    : healthStateFilter_(0)
{
}

NodeHealthStatesFilter::NodeHealthStatesFilter(HealthStateFilterMask healthStateFilter)
    : healthStateFilter_(healthStateFilter)
{
}

NodeHealthStatesFilter::~NodeHealthStatesFilter()
{
}

bool NodeHealthStatesFilter::IsRespected(FABRIC_HEALTH_STATE healthState) const
{
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, healthState);
}

ErrorCode NodeHealthStatesFilter::FromPublicApi(FABRIC_NODE_HEALTH_STATES_FILTER const & publicNodeHealthStatesFilter)
{
    healthStateFilter_ = publicNodeHealthStatesFilter.HealthStateFilter;

    return ErrorCode::Success();
}

std::wstring NodeHealthStatesFilter::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<NodeHealthStatesFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ErrorCode NodeHealthStatesFilter::FromString(
    std::wstring const & str,
    /* [out] */ NodeHealthStatesFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
