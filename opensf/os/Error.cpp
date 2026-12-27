module;

#include <cerrno>

module opensf.os.error;
import std;

namespace opensf::os
{
    std::error_code windows_error_code(int value) noexcept
    {
        class windows_category final : public std::error_category
        {
        public:
            char const * name() const noexcept override { return "windows_error"; }
            std::string message(int error) const override { return detail::windows_error_message(error); }
        };

        static windows_category const category;
        return {value, category};
    }

    std::error_code last_error_code() noexcept
    {
        return windows_error_code(static_cast<int>(last_error()));
    }

    std::error_code errno_code() noexcept
    {
        return {errno, std::generic_category()};
    }

    // Post-fork retries and signal handlers must not initialize an error category or allocate.
    bool errno_is(std::errc error) noexcept { return errno == static_cast<int>(error); }

    errno_guard::errno_guard() noexcept : saved_(errno) {}
    errno_guard::~errno_guard() noexcept { errno = saved_; }
}
