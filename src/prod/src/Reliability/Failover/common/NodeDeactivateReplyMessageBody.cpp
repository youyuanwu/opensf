// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


import std;
import opensf.common.formatting;
import opensf.failover.events;
import opensf.failover.nodes;

using namespace std;
using namespace Common;
using namespace Reliability;

NodeDeactivateReplyMessageBody::NodeDeactivateReplyMessageBody()
{
}

NodeDeactivateReplyMessageBody::NodeDeactivateReplyMessageBody(std::int64_t sequenceNumber)
    : sequenceNumber_(sequenceNumber)
{
}

void NodeDeactivateReplyMessageBody::WriteToEtw(std::uint16_t contextSequenceId) const
{
    ReliabilityEventSource::Events->NodeDeactivateReplyMessageBody(contextSequenceId, sequenceNumber_);
}

void NodeDeactivateReplyMessageBody::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.WriteLine(sequenceNumber_);
}
