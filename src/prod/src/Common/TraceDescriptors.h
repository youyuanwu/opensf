#pragma once

#include <cstdint>

#if defined(PLATFORM_UNIX)
#include <stddef.h>

namespace Common
{
    using TraceProviderHandle = std::uint64_t;

    // WriteManagedStructuredTrace receives these records directly from managed code.
    struct TraceEventDescriptor
    {
        std::uint16_t Id;
        std::uint8_t Version;
        std::uint8_t Channel;
        std::uint8_t Level;
        std::uint8_t Opcode;
        std::uint16_t Task;
        std::uint64_t Keyword;
    };

    struct TraceDataDescriptor
    {
        std::uint64_t Ptr;
        std::uint32_t Size;
        std::uint32_t Reserved;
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
