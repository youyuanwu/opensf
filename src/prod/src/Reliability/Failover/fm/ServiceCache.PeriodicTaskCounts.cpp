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

ServicePeriodicTaskCounts::ServicePeriodicTaskCounts()
    : ServicesUpdateHealthSequenceStarted(0)
{
}

std::string ServicePeriodicTaskCounts::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "ServicesUpdateHealthSequenceStarted={0}";
    std::size_t index = 0;

    traceEvent.AddEventField<std::size_t>(format, name + ".servicesUpdateHealthSequenceStarted", index);

    return format;
}

void ServicePeriodicTaskCounts::FillEventData(Common::TraceEventContext & context) const
{
    context.Write(ServicesUpdateHealthSequenceStarted);
}

void ServicePeriodicTaskCounts::WriteTo(Common::TextWriter& writer, Common::FormatOptions const &) const
{
    writer.WriteLine(
        "ServicesUpdateHealthSequenceStarted={0}",
        ServicesUpdateHealthSequenceStarted);
}
