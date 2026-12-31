// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Guid.h"

import std;
import opensf.fabrictypes;
import opensf.common.tracing;
import opensf.store.diagnostics;

using namespace Common;

namespace Store
{
    PartitionedReplicaId::PartitionedReplicaId(Common::Guid const & partitionId, ::FABRIC_REPLICA_ID replicaId)
        : traceId_() 
        , partitionId_(partitionId)
        , replicaId_(replicaId)
    {
        StringWriter(traceId_).Write("({0}:{1})", partitionId_, replicaId_);
    }

    PartitionedReplicaId::PartitionedReplicaId(PartitionedReplicaId const & other)
        : traceId_(other.TraceId) 
        , partitionId_(other.PartitionId)
        , replicaId_(other.ReplicaId)
    {
    }

    PartitionedReplicaId::PartitionedReplicaId(PartitionedReplicaId && other)
        : traceId_(std::move(other.TraceId))
        , partitionId_(std::move(other.PartitionId))
        , replicaId_(std::move(other.ReplicaId))
    {
    }


    void PartitionedReplicaId::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
    {
        w << this->TraceId;
    }

    std::string PartitionedReplicaId::AddField(Common::TraceEvent & traceEvent, std::string const & name)
    {   
        traceEvent.AddField<Guid>(name + ".partitionId");
        traceEvent.AddField<std::int64_t>(name + ".replicaId");

        return "({0}:{1})";
    }

    void PartitionedReplicaId::FillEventData(Common::TraceEventContext & context) const
    {
        context.Write<Guid>(partitionId_);
        context.Write<std::int64_t>(static_cast<std::int64_t>(replicaId_));
    }
}
