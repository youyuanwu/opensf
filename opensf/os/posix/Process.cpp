module;

#include <cerrno>
#include <sys/wait.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <pthread.h>
#endif

module opensf.os.process;
import std;

namespace opensf::os
{
    void detail::reap_stopped_command(int pid) noexcept
    {
        // ECHILD means reproc already collected the status during its zero-time wait.
        while (::waitpid(pid, nullptr, 0) < 0 && errno == EINTR) {}
    }

    std::uint32_t process_id() noexcept
    {
        return ::getpid();
    }

    std::uint64_t thread_id() noexcept
    {
#if defined(__APPLE__)
        std::uint64_t id{};
        ::pthread_threadid_np(nullptr, &id);
        return id;
#else
        return ::gettid();
#endif
    }
}
