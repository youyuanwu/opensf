module;
#include "TraceWrapper.Linux.h"

#include <cstdarg>

module opensf.ktl.trace.events;
import std;

const unsigned ktl::detail::trace_groups = 0x1a8u;

std::uint32_t KTraceWrite(const KTraceEvent* event, ...)
{
    char text[1024];
    va_list args;
    va_start(args, event);
    int length = std::vsnprintf(text, sizeof(text), event->format, args);
    va_end(args);
    if (length < 0) { text[0] = '\0'; }

    // The SF provider expects a terminated UTF-16 payload with non-ASCII bytes replaced.
    char16_t data[sizeof(text)];
    std::size_t i = 0;
    for (; text[i]; ++i)
    {
        auto byte = static_cast<unsigned char>(text[i]);
        data[i] = byte < 0x80 ? byte : '?';
    }
    data[i] = 0;
    LttngTraceWrapper("KTL", event->name, event->level,
                      reinterpret_cast<const char*>(u""), reinterpret_cast<const char*>(data));
    return 0;
}
