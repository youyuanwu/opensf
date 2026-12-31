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

    stack_symbols::stack_symbols(std::span<void * const> frames) noexcept
    {
        if (frames.empty()) return;
        // Avoid taking ownership of the process-wide DbgHelp session.
        constexpr std::size_t width = 2 + 2 * sizeof(std::uintptr_t) + 1;
        names_.reset(static_cast<char **>(std::calloc(frames.size(), sizeof(char *) + width)));
        if (!names_) return;
        count_ = frames.size();
        auto text = reinterpret_cast<char *>(names_.get() + count_);
        for (std::size_t i = 0; i < count_; ++i)
        {
            names_[i] = text;
            text[0] = '0';
            text[1] = 'x';
            std::to_chars(text + 2, text + width - 1, reinterpret_cast<std::uintptr_t>(frames[i]), 16);
            text += width;
        }
    }
}
