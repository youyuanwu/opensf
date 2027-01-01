export module opensf.os.error;
import std;

export namespace opensf::os
{
    // SF file and Lease APIs store Win32 values even on POSIX.
    std::uint32_t last_error() noexcept;
    void set_last_error(std::uint32_t value) noexcept;
    std::error_code last_error_code() noexcept;
    std::error_code windows_error_code(int value) noexcept;
    // Tag a native OS error without changing its numeric value.
    std::error_code native_error_code(int value) noexcept;
    // Preserve native Windows values and normalize POSIX system errors to errc.
    std::error_code normalize_system_error(std::error_code error) noexcept;

    // Capture a C runtime failure, not a translated SF error.
    std::error_code errno_code() noexcept;
    bool errno_is(std::errc error) noexcept;

    class [[nodiscard]] errno_guard
    {
    public:
        errno_guard() noexcept;
        ~errno_guard() noexcept;
        errno_guard(errno_guard const &) = delete;
        errno_guard & operator=(errno_guard const &) = delete;

    private:
        int saved_;
    };
}

namespace opensf::os::detail
{
    std::string windows_error_message(int value);
}
