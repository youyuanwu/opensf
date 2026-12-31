// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>

import std;
import opensf.failover.events;
import opensf.failover.nodes;

using namespace Reliability;

void NodeFabricUpgradeReplyMessageBody::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ReliabilityEventSource::Events->NodeFabricUpgradeReplyMessageBody(contextSequenceId, versionInstance_);
}
