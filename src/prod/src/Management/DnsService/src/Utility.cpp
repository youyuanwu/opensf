// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsTypes.h"
#include "Utility.h"

import std;
import opensf.os.process;

using namespace DNS;

std::string DNS::GetUdpPortInfo(IDnsTracer & tracer)
{
#if defined(PLATFORM_UNIX)
    std::vector<std::string> args{"netstat", "-u", "-nap"};
#else
    std::vector<std::string> args{"netstat.exe", "-p", "UDP", "-nao"};
#endif
    auto result = opensf::os::capture_process(args, std::chrono::seconds(3));
    if (!result)
    {
        tracer.Trace(DnsTraceLevel_Warning, "netstat failed, error {0}", result.error().value());
        return {};
    }
    if (result->status != 0)
        tracer.Trace(DnsTraceLevel_Warning, "netstat returned {0}: {1}", result->status, STR(result->err.c_str()));
    return std::move(result->out);
}
