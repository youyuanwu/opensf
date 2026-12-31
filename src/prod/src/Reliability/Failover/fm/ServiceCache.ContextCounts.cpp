// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.tracing;
import opensf.failover.fm.diagnostics;

using namespace Common;
using namespace Reliability;
using namespace Reliability::FailoverManagerComponent;

ServiceContextCounts::ServiceContextCounts()
    : ServiceToPartitionMapContexts(0),
	  UpdateServiceContexts(0),
	  DeleteServiceContexts(0)
{
}

std::string ServiceContextCounts::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "ServiceToPartitionMapContexts={0}\r\nUpdateServiceContexts={1}\r\nDeleteServiceContexts={2}";
    std::size_t index = 0;

    traceEvent.AddEventField<std::size_t>(format, name + ".serviceToPartitionMapContexts", index);
    traceEvent.AddEventField<std::size_t>(format, name + ".updateServiceContexts", index);
    traceEvent.AddEventField<std::size_t>(format, name + ".deleteServiceContexts", index);

    return format;
}

void ServiceContextCounts::FillEventData(Common::TraceEventContext & context) const
{
    context.Write(ServiceToPartitionMapContexts);
    context.Write(UpdateServiceContexts);
    context.Write(DeleteServiceContexts);
}

void ServiceContextCounts::WriteTo(Common::TextWriter& writer, Common::FormatOptions const &) const
{
    writer.WriteLine(
        "ServiceToPartitionMapContexts={0}, UpdateServiceContexts={1}, DeleteServiceContexts={2}",
        ServiceToPartitionMapContexts,
        UpdateServiceContexts,
        DeleteServiceContexts);
}
