#include "Common/StructuredTrace.h"

import std;

void Common::WriteStructuredTrace(
    REGHANDLE provider,
    std::span<EVENT_DESCRIPTOR const> events,
    std::span<EVENT_DATA_DESCRIPTOR> fields)
{
    for (auto const & event : events)
    {
        ::EventWrite(provider, &event, static_cast<ULONG>(fields.size()), fields.data());
    }
}
