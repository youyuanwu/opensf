export module opensf.os.child_process;
import std;

export namespace opensf::os
{
    // Native command text is UTF-8 on Linux and UTF-16 on Windows.
    using process_string = std::filesystem::path::string_type;
    struct close_process_handle
    {
        void operator()(void * handle) const noexcept;
    };
    using process_handle = std::unique_ptr<void, close_process_handle>;
    struct child_process
    {
        process_handle process;
        process_handle thread;
        std::uint32_t id;
        std::uint32_t thread_id;
    };

    std::expected<process_handle, std::error_code> open_process(
        std::uint32_t access, bool inherit, std::uint32_t pid) noexcept;
    // The environment is a native NUL-separated block. The caller owns the
    // handles and child lifetime; closing the handles does not wait or kill.
    std::expected<child_process, std::error_code> create_process(
        process_string const & command, process_string const & directory,
        std::span<process_string::value_type> environment, std::uint32_t flags);
    // A PID-based self-termination must run the caller's coordinated exit path.
    bool requires_self_exit(void * handle) noexcept;
    std::error_code terminate_process(void * handle, std::uint32_t exit_code) noexcept;

#if defined(OPENSF_HAS_POSIX_SPAWN)
    // Launch argv[0] directly. Keep the environment entries in their supplied
    // order and leave reaping to the caller, even after termination.
    std::expected<std::int32_t, std::error_code> spawn_process(
        std::span<std::string const> argv,
        std::span<std::string const> environment = {},
        std::string const & working_directory = {});
    std::error_code terminate_process(std::int32_t pid) noexcept;
#endif
}
