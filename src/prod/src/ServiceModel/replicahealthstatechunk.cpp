// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"
#include "Common/SizeEstimationMacros.h"
#include "Common/StringLiteral.h"
#include "Common/TextWriter.h"

import std;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.servicemodel.health;

using namespace std;
using namespace Common;
using namespace ServiceModel;

INITIALIZE_SIZE_ESTIMATION(ReplicaHealthStateChunk)

StringLiteral const TraceSource("ReplicaHealthStateChunk");

ReplicaHealthStateChunk::ReplicaHealthStateChunk()
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , Common::ISizeEstimator()
    , replicaOrInstanceId_(opensf::invalid_replica_id)
    , healthState_(FABRIC_HEALTH_STATE::FABRIC_HEALTH_STATE_INVALID)
{
}

ReplicaHealthStateChunk::ReplicaHealthStateChunk(
    FABRIC_REPLICA_ID replicaOrInstanceId,
    FABRIC_HEALTH_STATE healthState)
    : Common::IFabricJsonSerializable()
    , Serialization::FabricSerializable()
    , Common::ISizeEstimator()
    , replicaOrInstanceId_(replicaOrInstanceId)
    , healthState_(healthState)
{
}

ReplicaHealthStateChunk::~ReplicaHealthStateChunk()
{
}

ErrorCode ReplicaHealthStateChunk::ToPublicApi(
    /* [in] */ ScopedHeap &,
    /* [in][out] */ FABRIC_REPLICA_HEALTH_STATE_CHUNK & publicReplicaHealthStateChunk) const
{
    publicReplicaHealthStateChunk.HealthState = healthState_;
    publicReplicaHealthStateChunk.ReplicaOrInstanceId = replicaOrInstanceId_;
   
    return ErrorCode::Success();
}


ErrorCode ReplicaHealthStateChunk::FromPublicApi(FABRIC_REPLICA_HEALTH_STATE_CHUNK const & publicReplicaHealthStateChunk)
{
    replicaOrInstanceId_ = publicReplicaHealthStateChunk.ReplicaOrInstanceId;
    healthState_ = publicReplicaHealthStateChunk.HealthState;
    
    return ErrorCode::Success();
}

void ReplicaHealthStateChunk::WriteTo(/* [in] */ Common::TextWriter& writer, Common::FormatOptions const &) const
{
    writer.Write("ReplicaHealthStateChunk({0}: {1})", replicaOrInstanceId_, healthState_);
}



