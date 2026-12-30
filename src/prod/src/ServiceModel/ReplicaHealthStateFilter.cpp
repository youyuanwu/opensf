// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace std;
using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceSource("ReplicaHealthStateFilter");

ReplicaHealthStateFilter::ReplicaHealthStateFilter()
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , healthStateFilter_(0)
    , replicaOrInstanceIdFilter_(opensf::invalid_replica_id)
{
}

ReplicaHealthStateFilter::ReplicaHealthStateFilter(
    HealthStateFilterMask healthStateFilter)
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , healthStateFilter_(healthStateFilter)
    , replicaOrInstanceIdFilter_(opensf::invalid_replica_id)
{
}

ReplicaHealthStateFilter::~ReplicaHealthStateFilter()
{
}

wstring ReplicaHealthStateFilter::ToJsonString() const
{
    wstring objectString;
    auto error = opensf::serialize_json(const_cast<ReplicaHealthStateFilter&>(*this), objectString);
    if (!error.IsSuccess())
    {
         return wstring();
    }

    return objectString;
}

ErrorCode ReplicaHealthStateFilter::FromJsonString(wstring const & str, /* [in][out] */ ReplicaHealthStateFilter & filter)
{
    return opensf::deserialize_json(filter, str);
}

bool ReplicaHealthStateFilter::IsRespected(FABRIC_HEALTH_STATE healthState) const
{
    bool returnAllOnDefault = (replicaOrInstanceIdFilter_ != opensf::invalid_replica_id);
    return HealthStateFilterHelper::StateRespectsFilter(healthStateFilter_, healthState, returnAllOnDefault);
}

ErrorCode ReplicaHealthStateFilter::FromPublicApi(FABRIC_REPLICA_HEALTH_STATE_FILTER const & publicReplicaHealthStateFilter)
{
    healthStateFilter_ = publicReplicaHealthStateFilter.HealthStateFilter;
    replicaOrInstanceIdFilter_ = publicReplicaHealthStateFilter.ReplicaOrInstanceIdFilter;
    return ErrorCode::Success();
}

Common::ErrorCode ReplicaHealthStateFilter::ToPublicApi(
    /* [in] */ Common::ScopedHeap &,
    /* [out] */ FABRIC_REPLICA_HEALTH_STATE_FILTER & publicFilter) const
{
    publicFilter.HealthStateFilter = healthStateFilter_;
    publicFilter.ReplicaOrInstanceIdFilter = replicaOrInstanceIdFilter_;
    return ErrorCode::Success();
}
