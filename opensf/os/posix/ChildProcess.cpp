module;

#include <signal.h>
#include <spawn.h>
#include <stdio.h>

module opensf.os.child_process;
import std;
import opensf.os.error;

namespace opensf::os
{
    namespace
    {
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

    std::expected<shell_output, std::error_code> capture_shell_output(std::string const & command)
    {
        if (command.contains('\0')) { return std::unexpected(std::make_error_code(std::errc::invalid_argument)); }
        std::unique_ptr<FILE, decltype(&::pclose)> file(::popen(command.c_str(), "re"), &::pclose);
        if (!file) { return std::unexpected(errno_code()); }

        shell_output output{};
        char buffer[4096];
        std::string line;
        while (::fgets(buffer, sizeof(buffer), file.get()))
        {
            line += buffer;
            if (!line.ends_with('\n')) { continue; }
            line.pop_back();
            output.lines.push_back(std::move(line));
            line.clear();
        }
        if (!line.empty()) { output.lines.push_back(std::move(line)); }
        output.status = ::pclose(file.release());
        return output;
    }
}
