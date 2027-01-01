module;

#include <windows.h>

module opensf.os.child_process;
import std;
import opensf.os.error;

namespace opensf::os
{
    void close_process_handle::operator()(void * handle) const noexcept
    {
        ::CloseHandle(handle);
    }

    std::expected<process_handle, std::error_code> open_process(
        std::uint32_t access, bool inherit, std::uint32_t pid) noexcept
    {
        process_handle handle(::OpenProcess(access, inherit, pid));
        if (!handle) { return std::unexpected(last_error_code()); }
        return handle;
    }

    std::expected<child_process, std::error_code> create_process(
        std::wstring const & command, std::wstring const & directory,
        std::span<wchar_t> environment, std::uint32_t flags)
    {
        // SF encodes an explicitly empty environment as one NUL. A null
        // pointer would instead tell CreateProcessW to inherit the parent.
        wchar_t empty[2]{};
        if (environment.size() == 1 && !environment.front()) { environment = empty; }
        if (!environment.empty() &&
            (environment.size() < 2 || environment.back() || environment[environment.size() - 2]))
            return std::unexpected(std::make_error_code(std::errc::invalid_argument));

        auto line = command;
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION info{};
        auto success = ::CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, flags,
            environment.empty() ? nullptr : environment.data(), directory.empty() ? nullptr : directory.c_str(),
            &startup, &info);
        auto error = success ? std::error_code{} : last_error_code();
        ::SecureZeroMemory(line.data(), line.size() * sizeof(wchar_t));
        if (!success) { return std::unexpected(error); }
        return child_process{process_handle(info.hProcess), process_handle(info.hThread),
            info.dwProcessId, info.dwThreadId};
    }

    // TerminateProcess must enforce the handle's access rights even for self.
    bool requires_self_exit(void *) noexcept { return false; }

    std::error_code terminate_process(void * handle, std::uint32_t exit_code) noexcept
    {
        if (!::TerminateProcess(handle, exit_code)) { return last_error_code(); }
        return {};
    }
}
