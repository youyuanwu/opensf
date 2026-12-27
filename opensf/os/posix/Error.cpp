module;

#include <cerrno>

module opensf.os.error;
import std;

namespace opensf::os
{
    std::uint32_t last_error() noexcept { return static_cast<std::uint32_t>(errno); }
    void set_last_error(std::uint32_t value) noexcept { errno = static_cast<int>(value); }

    std::string detail::windows_error_message(int value)
    {
        return std::format("Windows error {}", value);
    }
}
