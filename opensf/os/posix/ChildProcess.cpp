module;

#include <signal.h>
#include <spawn.h>
#include <unistd.h>

module opensf.os.child_process;
import std;
import opensf.os.error;

namespace opensf::os
{
    namespace
    {
        void * pid_handle(pid_t pid) noexcept
        {
            return reinterpret_cast<void *>(static_cast<std::uintptr_t>(pid));
        }

        std::vector<std::string> split_command(std::string const & line)
        {
            std::vector<std::string> arguments;
            for (std::size_t i = 0; i < line.size();)
            {
                i = line.find_first_not_of(" \t\r\n\f\v", i);
                if (i == std::string::npos) { break; }

                auto & argument = arguments.emplace_back();
                bool quoted = false;
                for (; i < line.size(); ++i)
                {
                    char c = line[i];
                    if (!quoted && std::isspace(static_cast<unsigned char>(c))) { break; }
                    if (c == '"') { quoted = !quoted; }
                    else if (c == '\\' && line[i + 1] == '"') { argument += line[++i]; }
                    else { argument += c; }
                }
                if (quoted) { return {}; }
            }
            if (!arguments.empty()) { std::ranges::replace(arguments.front(), '\\', '/'); }
            return arguments;
        }

        std::vector<char *> pointers(std::span<std::string const> values)
        {
            std::vector<char *> result;
            result.reserve(values.size() + 1);
            // posix_spawn takes mutable pointers but does not modify these strings.
            for (auto const & value : values) { result.push_back(const_cast<char *>(value.c_str())); }
            result.push_back(nullptr);
            return result;
        }
    }

    // PID-backed handles do not own descriptors or the child's wait status.
    void close_process_handle::operator()(void *) const noexcept {}

    std::expected<process_handle, std::error_code> open_process(
        std::uint32_t, bool, std::uint32_t pid) noexcept
    {
        if (!pid || !std::in_range<pid_t>(pid))
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        return process_handle(pid_handle(static_cast<pid_t>(pid)));
    }

    std::expected<child_process, std::error_code> create_process(
        std::string const & command, std::string const & directory,
        std::span<char> environment, std::uint32_t)
    {
        auto arguments = split_command(command);
        std::vector<std::string> entries;
        while (!environment.empty() && environment.front())
        {
            auto end = std::ranges::find(environment, '\0');
            if (end == environment.end()) { return std::unexpected(std::make_error_code(std::errc::invalid_argument)); }
            entries.emplace_back(environment.begin(), end);
            environment = environment.subspan(entries.back().size() + 1);
        }
        auto child = spawn_process(arguments, entries, directory);
        if (!child) { return std::unexpected(child.error()); }
        return child_process{process_handle(pid_handle(*child)), {}, static_cast<std::uint32_t>(*child), 0};
    }

    bool requires_self_exit(void * handle) noexcept
    {
        return handle == pid_handle(::getpid());
    }

    std::error_code terminate_process(void * handle, std::uint32_t) noexcept
    {
        auto pid = reinterpret_cast<std::uintptr_t>(handle);
        if (!pid || !std::in_range<pid_t>(pid)) { return std::make_error_code(std::errc::bad_file_descriptor); }
        return terminate_process(static_cast<pid_t>(pid));
    }

    std::expected<std::int32_t, std::error_code> spawn_process(
        std::span<std::string const> argv, std::span<std::string const> environment,
        std::string const & working_directory)
    {
        auto embedded_null = [](auto const & value) { return value.contains('\0'); };
        if (argv.empty() || argv.front().empty() || embedded_null(working_directory) ||
            std::ranges::any_of(argv, embedded_null) || std::ranges::any_of(environment, embedded_null))
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));

        auto args = pointers(argv);
        auto env = pointers(environment);
        posix_spawn_file_actions_t actions;
        int error = ::posix_spawn_file_actions_init(&actions);
        if (error) { return std::unexpected(native_error_code(error)); }
        if (!working_directory.empty())
            error = ::posix_spawn_file_actions_addchdir_np(&actions, working_directory.c_str());
        pid_t pid{};
        if (!error) { error = ::posix_spawn(&pid, args.front(), &actions, nullptr, args.data(), env.data()); }
        ::posix_spawn_file_actions_destroy(&actions);
        if (error) { return std::unexpected(native_error_code(error)); }
        return pid;
    }

    std::error_code terminate_process(std::int32_t pid) noexcept
    {
        // Nonpositive kill targets select groups rather than an individual process.
        if (pid <= 0) { return std::make_error_code(std::errc::invalid_argument); }
        if (::kill(pid, SIGKILL) != 0) { return errno_code(); }
        return {};
    }
}
