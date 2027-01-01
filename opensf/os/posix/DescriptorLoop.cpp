#include "../../include/opensf/descriptor_loop.h"
#include <cerrno>
#include <pthread.h>
#include <sched.h>
#include <sys/epoll.h>
#include <unistd.h>

import std;
import opensf.os.error;
import opensf.os.ipc_event;

namespace opensf::os
{
    static_assert(descriptor_loop::readable == EPOLLIN && descriptor_loop::writable == EPOLLOUT);
    static_assert(descriptor_loop::error == EPOLLERR && descriptor_loop::hangup == EPOLLHUP);

    namespace
    {
        struct owned_fd
        {
            int value;
            ~owned_fd() { if (value >= 0) { ::close(value); } }
        };
    }

    struct descriptor_loop::impl
    {
        owned_fd poller{::epoll_create1(EPOLL_CLOEXEC)};
        owned_fd wake{-1};
        std::thread worker;

        explicit impl(callback dispatch)
        {
            if (poller.value < 0) { throw std::system_error(errno_code()); }
            auto event = ipc_event::create();
            if (!event) { throw std::system_error(event.error()); }
            wake.value = *event;
            epoll_event stop{};
            stop.events = EPOLLIN;
            if (::epoll_ctl(poller.value, EPOLL_CTL_ADD, wake.value, &stop) != 0)
                throw std::system_error(errno_code());

            worker = std::thread([this, dispatch = std::move(dispatch)] {
                std::array<epoll_event, 64> batch;
                for (;;)
                {
                    auto count = ::epoll_wait(poller.value, batch.data(), batch.size(), -1);
                    if (count < 0)
                    {
                        if (errno == EINTR) { continue; }
                        dispatch(errno_code(), 0, 0);
                        return;
                    }
                    for (int i = 0; i < count; ++i)
                    {
                        auto const & item = batch[i];
                        if (item.data.u64 == 0) { return; }
                        dispatch({}, item.data.u64, item.events);
                    }
                }
            });
        }

        ~impl()
        {
            if (ipc_event::signal(wake.value)) { std::terminate(); }
            worker.join();
        }

        std::error_code update(int op, int fd, std::uint64_t token, unsigned events) noexcept
        {
            if (!token) { return std::make_error_code(std::errc::invalid_argument); }
            epoll_event event{};
            event.events = events | EPOLLONESHOT;
            event.data.u64 = token;
            if (::epoll_ctl(poller.value, op, fd, &event) != 0) { return errno_code(); }
            return {};
        }
    };

    descriptor_loop::descriptor_loop(callback dispatch) : impl_(std::make_unique<impl>(std::move(dispatch))) {}
    descriptor_loop::~descriptor_loop() = default;

    std::error_code descriptor_loop::add(int fd, std::uint64_t token) noexcept
    {
        return impl_->update(EPOLL_CTL_ADD, fd, token, 0);
    }

    std::error_code descriptor_loop::arm(int fd, std::uint64_t token, unsigned events) noexcept
    {
        return impl_->update(EPOLL_CTL_MOD, fd, token, events);
    }

    std::error_code descriptor_loop::remove(int fd) noexcept
    {
        if (::epoll_ctl(impl_->poller.value, EPOLL_CTL_DEL, fd, nullptr) != 0) { return errno_code(); }
        return {};
    }

    std::error_code descriptor_loop::set_schedule(int policy, int priority) noexcept
    {
        sched_param params{priority};
        int result = ::pthread_setschedparam(impl_->worker.native_handle(), policy, &params);
        if (result) { return native_error_code(result); }
        return {};
    }
}
