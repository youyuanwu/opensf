export module opensf.os.environment;
import std;

export namespace opensf::os
{
    using environment_map = std::map<std::string, std::string>;

    std::expected<std::string, std::error_code> getenv(std::string const & name);
    std::error_code setenv(std::string const & name, std::string const & value);
    std::error_code unsetenv(std::string const & name);
    std::expected<environment_map, std::error_code> environment();
    std::expected<std::string, std::error_code> expand_environment(std::string const & text);
    char path_list_separator() noexcept;
}

namespace opensf::os::detail
{
    std::expected<std::string, std::error_code> read_variable(std::string const & name);
    std::error_code write_variable(std::string const & name, std::string const * value);
    std::expected<environment_map, std::error_code> read_environment();
}
