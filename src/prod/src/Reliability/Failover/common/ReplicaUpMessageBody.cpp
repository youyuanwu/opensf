// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>

import std;
import opensf.failover.events;
import opensf.failover.replicas;

using namespace Reliability;

void ReplicaUpMessageBody::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ReliabilityEventSource::Events->ReplicaUpMessageBody(
        contextSequenceId,
        isLastReplicaUpMessage_,
        isFromFMM_,
		replicaList_,
        droppedReplicas_);                
}
