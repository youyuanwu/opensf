// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


import std;
import opensf.failover.events;
import opensf.failover.ra.messages;

using namespace std;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

void ReportFaultMessageBody::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ReliabilityEventSource::Events->ReportFaultMessageBody(
        contextSequenceId,
        fudesc_,
        replicaDesc_,
        faultType_,
        activityDescription_);
}
