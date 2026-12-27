module;

#include <reproc++/reproc.hpp>

module opensf.os.process;
import std;

namespace opensf::os
{
    std::expected<int, std::error_code> run_process(
        std::span<std::string const> argv, environment_map const & env, std::string const & working_directory)
    {
        if (argv.empty() || argv.front().empty() || working_directory.contains('\0') ||
            std::ranges::any_of(argv, [](auto const & arg) { return arg.contains('\0'); }))
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));

        for (auto const & [name, value] : env)
        {
            if (name.empty() || name.contains('=') || name.contains('\0') || value.contains('\0'))
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }

        reproc::options options;
        options.env.behavior = reproc::env::empty;
        options.env.extra = env;
        options.redirect.parent = true;
        if (!working_directory.empty()) options.working_directory = working_directory.c_str();

        reproc::process child;
        if (auto error = child.start(argv, options)) return std::unexpected(error);
        for (;;)
        {
            auto [status, error] = child.wait(reproc::infinite);
            if (!error) return status;
            if (error != std::errc::interrupted) return std::unexpected(error);
        }
    }
}
