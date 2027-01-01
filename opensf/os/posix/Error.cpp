module;

#include <cerrno>

module opensf.os.error;
import std;

namespace opensf::os
{
    std::uint32_t last_error() noexcept { return static_cast<std::uint32_t>(errno); }
    void set_last_error(std::uint32_t value) noexcept { errno = static_cast<int>(value); }

    std::error_code native_error_code(int value) noexcept { return {value, std::generic_category()}; }

    std::error_code normalize_system_error(std::error_code error) noexcept
    {
        if (error.category() != std::system_category() && error.category() != std::generic_category()) { return error; }
        return native_error_code(error.value() == EDQUOT ? ENOSPC : error.value());
    }

    std::string detail::windows_error_message(int value)
    {
        return std::format("Windows error {}", value);
    }
}
