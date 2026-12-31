// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <cstdint>
#include "Common/TraceEventWriter.h"

export module opensf.lease.events;
import std;

export namespace LeaseWrapper
{
    class LeaseAgentEventSource
    {
    public:
        Common::TraceEventWriter<std::wstring, std::wstring, std::uint64_t> TTL;

        LeaseAgentEventSource() :
            TTL(Common::TraceTaskCodes::LeaseAgent, 10, "TTL", Common::LogLevel::Info, "{0}@{1} lease valid for {2}ms", "app", "addr", "ms")
        {
        }

        static Common::Global<LeaseAgentEventSource> Events;
    };

}
