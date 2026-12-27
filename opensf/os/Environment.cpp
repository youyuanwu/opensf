module opensf.os.environment;
import std;

namespace opensf::os
{
    namespace
    {
        // A snapshot or a value must be copied before the next mutation.
        std::mutex environment_lock;

        bool valid_name(std::string const & name)
        {
            return !name.empty() && !name.contains('=') && !name.contains('\0');
        }
    }

    std::error_code setenv(std::string const & name, std::string const & value)
    {
        if (!valid_name(name) || value.contains('\0')) return std::make_error_code(std::errc::invalid_argument);
        std::lock_guard guard(environment_lock);
        return detail::write_variable(name, &value);
    }

    std::error_code unsetenv(std::string const & name)
    {
        if (!valid_name(name)) return std::make_error_code(std::errc::invalid_argument);
        std::lock_guard guard(environment_lock);
        return detail::write_variable(name, nullptr);
    }

    std::expected<std::string, std::error_code> getenv(std::string const & name)
    {
        if (!valid_name(name)) return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        std::lock_guard guard(environment_lock);
        return detail::read_variable(name);
    }

    std::expected<environment_map, std::error_code> environment()
    {
        std::lock_guard guard(environment_lock);
        return detail::read_environment();
    }
}
