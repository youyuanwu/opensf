// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceEvent.h"
#include "Common/TraceEventContext.h"
#include "ServiceModel/federation/NodeId.h"
#include "ProxyId.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace ReconfigurationAgentComponent;

ReconfigurationAgentProxyId::ReconfigurationAgentProxyId(Federation::NodeId const & nodeId, Common::Guid const & hostId)
: nodeId_(nodeId),
  hostId_(hostId)
{
}

void ReconfigurationAgentProxyId::WriteTo(Common::TextWriter& writer, Common::FormatOptions const &) const
{
    writer << "node " << nodeId_ << "/apphost " << hostId_;
}

std::string ReconfigurationAgentProxyId::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "node {0}/apphost {1}";
    std::size_t index = 0;

    traceEvent.AddEventField<Federation::NodeId>(format, name + ".nodeId", index);
    traceEvent.AddEventField<Common::Guid>(format, name + ".hostId", index);

    return format;
}

void ReconfigurationAgentProxyId::FillEventData(TraceEventContext & context) const
{
    context.Write(nodeId_);
    context.Write(hostId_);
}
