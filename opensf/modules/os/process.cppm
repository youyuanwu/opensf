export module opensf.os.process;
import std;
export import opensf.os.environment;

export namespace opensf::os
{
    std::uint32_t process_id() noexcept;
    std::uint64_t thread_id() noexcept;

    // argv includes the executable. The child receives only the supplied environment.
    std::expected<int, std::error_code> run_process(
        std::span<std::string const> argv,
        environment_map const & env = {},
        std::string const & working_directory = {});
}
