#pragma once

#include <span>
#include <windows.h>
#include <evntprov.h>

namespace Common
{
    void WriteStructuredTrace(
        REGHANDLE provider,
        std::span<EVENT_DESCRIPTOR const> events,
        std::span<EVENT_DATA_DESCRIPTOR> fields);
}
