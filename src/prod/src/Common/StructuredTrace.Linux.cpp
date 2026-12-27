#include "Common/StructuredTrace.h"
#include "Common/Trace.h"
#include "retail/native/FabricCommon/TraceWrapper.Linux.h"

import std;

void Common::WriteStructuredTrace(
    REGHANDLE,
    std::span<EVENT_DESCRIPTOR const> events,
    std::span<EVENT_DATA_DESCRIPTOR> fields)
{
    // LTTng takes a contiguous payload. Pack it once even for dual-keyword events.
    std::size_t size = 0;
    for (auto const & field : fields)
    {
        if (field.Size > MAX_LTTNG_EVENT_DATA_SIZE - size || (field.Size && !field.Ptr)) return;
        size += field.Size;
    }

    std::array<unsigned char, 512> local;
    std::unique_ptr<unsigned char[]> large;
    if (size > local.size())
    {
        large.reset(new (std::nothrow) unsigned char[size]);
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
            event.Version, event.Channel, event.Level, event.Opcode, event.Task, event.Keyword, bytes, size);
    }
}
