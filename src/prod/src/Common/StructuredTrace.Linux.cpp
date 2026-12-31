#include "Common/StructuredTrace.h"
#include "Common/Trace.h"
#include "retail/native/FabricCommon/TraceWrapper.Linux.h"

import std;

void Common::WriteStructuredTrace(
    TraceProviderHandle,
    std::span<TraceEventDescriptor const> events,
    std::span<TraceDataDescriptor> fields)
{
    // LTTng takes a contiguous payload. Pack it once even for dual-keyword events.
    constexpr std::size_t maxPayloadSize = 64 * 1024;
    std::size_t size = 0;
    for (auto const & field : fields)
    {
        if (field.Size > maxPayloadSize - size || (field.Size && !field.Ptr)) return;
        size += field.Size;
    }

    std::array<std::byte, 512> local;
    std::unique_ptr<std::byte[]> large;
    if (size > local.size())
    {
        large.reset(new (std::nothrow) std::byte[size]);
        if (!large) return;
    }
    auto bytes = large ? large.get() : local.data();
    std::size_t offset = 0;
    for (auto const & field : fields)
    {
        if (!field.Size) continue;
        std::memcpy(bytes + offset, reinterpret_cast<void const *>(field.Ptr), field.Size);
        offset += field.Size;
    }

    static GUID provider = TraceProvider::GetTraceGuid().AsGUID();
    for (auto const & event : events)
    {
        TraceWrapperBinaryStructured(reinterpret_cast<unsigned char *>(&provider), event.Id,
            event.Version, event.Channel, event.Level, event.Opcode, event.Task, event.Keyword,
            reinterpret_cast<unsigned char *>(bytes), size);
    }
}
