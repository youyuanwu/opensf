module;

#if defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#if defined(__APPLE__)
#include <pthread.h>
#endif
#endif

module opensf.os.process;
import std;

namespace opensf::os
{
    std::uint32_t process_id() noexcept
    {
#if defined(_WIN32)
        return ::GetCurrentProcessId();
#else
        return ::getpid();
#endif
    }

    std::uint64_t thread_id() noexcept
    {
#if defined(_WIN32)
        return ::GetCurrentThreadId();
#elif defined(__APPLE__)
        std::uint64_t id{};
        ::pthread_threadid_np(nullptr, &id);
        return id;
#else
        return ::gettid();
#endif
    }
}
