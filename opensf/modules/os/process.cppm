export module opensf.os.process;
import std;
export import opensf.os.environment;

export namespace opensf::os
{
    std::uint32_t process_id() noexcept;
    std::uint64_t thread_id() noexcept;

    // Nonempty input is preloaded before launch, then stdin is closed.
    inline constexpr std::size_t max_process_input = 4096;

    // argv includes the executable. The child receives only the supplied environment.
    std::expected<int, std::error_code> run_process(
        std::span<std::string const> argv,
        environment_map const & env = {},
        std::string const & working_directory = {},
        std::string_view input = {});

    // Helper commands inherit the environment and run directly, without a shell.
    enum class command_output { inherit, discard };
    inline constexpr auto command_timeout = std::chrono::seconds(30);
    std::expected<int, std::error_code> run_command(
        std::span<std::string const> argv, command_output output = command_output::inherit,
        std::chrono::milliseconds timeout = command_timeout);

    struct process_output
    {
        int status;
        std::string out;
        std::string err;
    };

    std::expected<process_output, std::error_code> capture_process(
        std::span<std::string const> argv, std::chrono::milliseconds timeout = command_timeout);
}

namespace opensf::os::detail
{
    void reap_stopped_command(int pid) noexcept;
}
