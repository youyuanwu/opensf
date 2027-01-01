export module opensf.os.child_process;
import std;

export namespace opensf::os
{
    // Launch argv[0] directly. Keep the environment entries in their supplied
    // order and leave reaping to the caller, even after termination.
    std::expected<std::int32_t, std::error_code> spawn_process(
        std::span<std::string const> argv,
        std::span<std::string const> environment = {},
        std::string const & working_directory = {});
    std::error_code terminate_process(std::int32_t pid) noexcept;

    struct shell_output
    {
        std::vector<std::string> lines;
        int status;
    };

    // Unlike spawn_process, this runs a shell and collects its raw wait status.
    std::expected<shell_output, std::error_code> capture_shell_output(std::string const & command);
}
