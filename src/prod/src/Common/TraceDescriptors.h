#pragma once

#if defined(PLATFORM_UNIX)
#include <stddef.h>
#include "Common/IntegerTypes.h"

namespace Common
{
    using TraceProviderHandle = uint64;

    // WriteManagedStructuredTrace receives these records directly from managed code.
    struct TraceEventDescriptor
    {
        uint16 Id;
        uint8_t Version;
        uint8_t Channel;
        uint8_t Level;
        uint8_t Opcode;
        uint16 Task;
        uint64 Keyword;
    };

    struct TraceDataDescriptor
    {
        uint64 Ptr;
        uint32 Size;
        uint32 Reserved;
    };

    static_assert(sizeof(TraceEventDescriptor) == 16 && offsetof(TraceEventDescriptor, Keyword) == 8);
    static_assert(sizeof(TraceDataDescriptor) == 16 && offsetof(TraceDataDescriptor, Size) == 8);
}
#else
#include <windows.h>
#include <evntprov.h>

namespace Common
{
    using TraceProviderHandle = REGHANDLE;
    using TraceEventDescriptor = EVENT_DESCRIPTOR;
    using TraceDataDescriptor = EVENT_DATA_DESCRIPTOR;
}
#endif
