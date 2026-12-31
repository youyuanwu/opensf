module;

#include <windows.h>

module opensf.os.diagnostics;
import std;

namespace opensf::os
{
    std::string file_access_diagnostics(std::filesystem::path const &) { return {}; }

    std::span<void *> capture_stack(std::span<void *> buffer, std::size_t skip) noexcept
    {
        auto capacity = std::min<std::size_t>(buffer.size(), std::numeric_limits<USHORT>::max());
        if (skip >= capacity) return {};
        auto count = ::CaptureStackBackTrace(0, static_cast<DWORD>(capacity), buffer.data(), nullptr);
        if (skip >= count) return {};
        return buffer.first(count).subspan(skip + 1);
    }
}
