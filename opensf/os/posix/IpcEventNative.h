#pragma once

#include <asio/posix/stream_descriptor.hpp>
#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <sys/eventfd.h>
#include <unistd.h>

namespace opensf::os::ipc_event::native
{
    inline int create(wchar_t const *) { return ::eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK); }
    inline bool valid(int fd) { return fd >= 0; }
    inline bool close(int fd) { return ::close(fd) == 0; }

    inline bool signal(int fd)
    {
        while (::eventfd_write(fd, 1) != 0)
        {
            // A saturated counter already has a wakeup pending.
            if (errno != EINTR) return errno == EAGAIN;
        }
        return true;
    }

    inline int duplicate(int fd)
    {
        int copy;
        do { copy = ::fcntl(fd, F_DUPFD_CLOEXEC, 3); } while (copy < 0 && errno == EINTR);
        return copy;
    }

    struct waitable
    {
        explicit waitable(asio::thread_pool & pool) : object(pool) {}
        asio::posix::stream_descriptor object;
        eventfd_t value{};

        void wait(auto done)
        {
            object.async_read_some(asio::buffer(&value, sizeof(value)),
                [done = std::move(done)](std::error_code error, std::size_t bytes) {
                    if (!error && bytes != sizeof(eventfd_t)) error = std::make_error_code(std::errc::io_error);
                    done(error);
                });
        }
    };
}
