// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ApiMonitoring.ApiNameDescription.h"
#include <stddef.h>
#include "Common/ApiMonitoring.ApiName.h"
#include "Common/ApiMonitoring.InterfaceName.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace ApiMonitoring;

std::string ApiNameDescription::AddField(Common::TraceEvent & traceEvent, std::string const & name)
{
    std::string format = "{0}.{1}({2})";
    std::size_t index = 0;

    traceEvent.AddEventField<InterfaceName::Trace>(format, name + ".interface", index);
    traceEvent.AddEventField<ApiName::Trace>(format, name + ".api", index);
    traceEvent.AddEventField<std::wstring>(format, name + ".metadata", index);

    return format;
}

void ApiNameDescription::FillEventData(TraceEventContext & context) const
{
    context.WriteCopy<unsigned int>(interfaceName_);
    context.WriteCopy<unsigned int>(apiName_);
    context.Write(metadata_);
}

void ApiNameDescription::WriteTo(TextWriter & writer, FormatOptions const &) const
{
    writer.Write("{0}.{1}({2})", interfaceName_, apiName_, metadata_);
}

std::wstring ApiNameDescription::ToString() const
{
    std::wstring result;
    StringWriter(result).Write("{0}.{1}({2})", interfaceName_, apiName_, metadata_);
    return result;
}
