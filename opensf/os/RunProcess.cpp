module;

#include <reproc++/drain.hpp>
#include <reproc/reproc.h>

module opensf.os.process;
import std;

namespace opensf::os
{
    namespace
    {
        std::expected<int, std::error_code> execute(std::span<std::string const> argv,
            reproc::options const & options, process_output * capture = nullptr)
        {
            if (argv.empty() || argv.front().empty() ||
                std::ranges::any_of(argv, [](auto const & arg) { return arg.contains('\0'); }))
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));

            // A descendant can keep reproc's exit pipe open after the helper dies.
            // Destroy the reproc object first, then reap just the direct child if needed.
            struct cleanup
            {
                int pid = 0;
                ~cleanup() { if (pid > 0) { detail::reap_stopped_command(pid); } }
            } stopped;
            reproc::process child;
            if (auto error = child.start(argv, options)) { return std::unexpected(error); }
            if (options.deadline.count() > 0) { stopped.pid = child.pid().first; }
            if (capture)
            {
                std::error_code error;
                do
                {
                    error = reproc::drain(child, reproc::sink::string(capture->out), reproc::sink::string(capture->err));
                } while (error == std::errc::interrupted);
                if (error) { return std::unexpected(error); }
            }
            for (;;)
            {
                auto [status, error] = child.wait(reproc::deadline);
                if (!error)
                {
                    stopped.pid = 0;
                    return status;
                }
                // reproc++ exposes WAIT_TIMEOUT in the system category on Windows.
                if (error.value() == -REPROC_ETIMEDOUT)
                    return std::unexpected(std::make_error_code(std::errc::timed_out));
                if (error != std::errc::interrupted) { return std::unexpected(error); }
            }
        }

        std::expected<int, std::error_code> command(std::span<std::string const> argv,
            std::chrono::milliseconds timeout, enum reproc::redirect::type redirect, process_output * capture = nullptr)
        {
            if (timeout.count() <= 0 || !std::in_range<int>(timeout.count()))
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));
            reproc::options options;
            options.redirect.in.type = reproc::redirect::discard;
            options.redirect.out.type = options.redirect.err.type = redirect;
            options.deadline = reproc::milliseconds(static_cast<int>(timeout.count()));
            options.stop.first = {reproc::stop::kill, reproc::milliseconds::zero()};
            return execute(argv, options, capture);
        }
    }

    std::expected<int, std::error_code> run_process(
        std::span<std::string const> argv, environment_map const & env, std::string const & working_directory,
        std::string_view input)
    {
        if (input.size() > max_process_input)
            return std::unexpected(std::make_error_code(std::errc::message_size));
        if (working_directory.contains('\0'))
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));

        for (auto const & [name, value] : env)
        {
            if (name.empty() || name.contains('=') || name.contains('\0') || value.contains('\0'))
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));
        }

        reproc::options options;
        options.env.behavior = reproc::env::empty;
        options.env.extra = env;
        options.redirect.out.type = options.redirect.err.type = reproc::redirect::parent;
        if (input.empty())
            options.redirect.in.type = reproc::redirect::parent;
        else
            options.input = reproc::input(reinterpret_cast<std::uint8_t const *>(input.data()), input.size());
        if (!working_directory.empty()) options.working_directory = working_directory.c_str();

        return execute(argv, options);
    }

    std::expected<int, std::error_code> run_command(
        std::span<std::string const> argv, command_output output, std::chrono::milliseconds timeout)
    {
        auto redirect = output == command_output::discard ? reproc::redirect::discard : reproc::redirect::parent;
        return command(argv, timeout, redirect);
    }

    std::expected<process_output, std::error_code> capture_process(
        std::span<std::string const> argv, std::chrono::milliseconds timeout)
    {
        process_output result{};
        auto status = command(argv, timeout, reproc::redirect::pipe, &result);
        if (!status) { return std::unexpected(status.error()); }
        result.status = *status;
        return result;
    }
}
