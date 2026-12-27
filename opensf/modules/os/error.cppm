export module opensf.os.error;
import std;

export namespace opensf::os
{
    // SF file and Lease APIs store Win32 values even on POSIX.
    std::uint32_t last_error() noexcept;
    void set_last_error(std::uint32_t value) noexcept;
    std::error_code last_error_code() noexcept;
    std::error_code windows_error_code(int value) noexcept;

    // Capture a C runtime failure, not a translated SF error.
    std::error_code errno_code() noexcept;
}

namespace opensf::os::detail
{
    std::string windows_error_message(int value);
}
