module;

#include <windows.h>

module opensf.os.process;
import std;

namespace opensf::os
{
    // Windows releases process resources when reproc closes the process handle.
    void detail::reap_stopped_command(int) noexcept {}

    std::uint32_t process_id() noexcept { return ::GetCurrentProcessId(); }
    std::uint64_t thread_id() noexcept { return ::GetCurrentThreadId(); }
}
