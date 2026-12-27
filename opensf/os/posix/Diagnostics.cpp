module;

#include <execinfo.h>

module opensf.os.diagnostics;
import std;

namespace opensf::os
{
    std::span<void *> capture_stack(std::span<void *> buffer, std::size_t skip) noexcept
    {
        if (buffer.empty()) return {};
        auto capacity = static_cast<int>(std::min<std::size_t>(buffer.size(), std::numeric_limits<int>::max()));
        auto count = ::backtrace(buffer.data(), capacity);
        if (count <= 0) return {};
        if (!buffer[count - 1]) --count;
        if (skip >= static_cast<std::size_t>(count)) return {};
        return buffer.first(count).subspan(skip + 1);
    }
}
