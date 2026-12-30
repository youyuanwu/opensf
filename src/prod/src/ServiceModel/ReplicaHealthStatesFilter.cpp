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

ReplicaHealthStatesFilter::ReplicaHealthStatesFilter()
    : healthStateFilter_(0)
{
}

ReplicaHealthStatesFilter::ReplicaHealthStatesFilter(HealthStateFilterMask healthStateFilter)
    : healthStateFilter_(healthStateFilter)
{
}

ReplicaHealthStatesFilter::~ReplicaHealthStatesFilter()
{
}

bool ReplicaHealthStatesFilter::IsRespected(FABRIC_HEALTH_STATE healthState) const
{
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, healthState);
}

ErrorCode ReplicaHealthStatesFilter::FromPublicApi(FABRIC_REPLICA_HEALTH_STATES_FILTER const & publicReplicaHealthStatesFilter)
{
    healthStateFilter_ = publicReplicaHealthStatesFilter.HealthStateFilter;

    return ErrorCode::Success();
}

wstring ReplicaHealthStatesFilter::ToString() const
{
    wstring objectString;
    auto error = opensf::serialize_json(const_cast<ReplicaHealthStatesFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return wstring();
    }

    return objectString;
}

ErrorCode ReplicaHealthStatesFilter::FromString(
    wstring const & str,
    /* [out] */ ReplicaHealthStatesFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}
