#pragma once

#include <span>
#include "Common/TraceDescriptors.h"

namespace Common
{
    void WriteStructuredTrace(
        TraceProviderHandle provider,
        std::span<TraceEventDescriptor const> events,
        std::span<TraceDataDescriptor> fields);
}
