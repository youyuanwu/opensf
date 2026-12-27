module;

#include <windows.h>

module opensf.os.process;
import std;

namespace opensf::os
{
    std::uint32_t process_id() noexcept { return ::GetCurrentProcessId(); }
    std::uint64_t thread_id() noexcept { return ::GetCurrentThreadId(); }
}
