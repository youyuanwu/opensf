module;

#include <windows.h>

module opensf.os.error;
import std;

namespace opensf::os
{
    std::uint32_t last_error() noexcept { return ::GetLastError(); }
    void set_last_error(std::uint32_t value) noexcept { ::SetLastError(value); }

    std::error_code native_error_code(int value) noexcept { return windows_error_code(value); }

    std::error_code normalize_system_error(std::error_code error) noexcept
    {
        return error.category() == std::system_category() ? native_error_code(error.value()) : error;
    }

    std::string detail::windows_error_message(int value)
    {
        char buffer[255];
        auto length = ::FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_MAX_WIDTH_MASK,
            nullptr, static_cast<DWORD>(value), 0, buffer, sizeof(buffer), nullptr);
        return length ? std::string(buffer, length) : "unknown error";
    }
}
