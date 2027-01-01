module;

#include <asio/io_context.hpp>
#include <asio/posix/stream_descriptor.hpp>
#include <asio/signal_set.hpp>
#include <cerrno>
#include <pthread.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

module opensf.os.process_wait;
import std;
import opensf.os.error;

namespace opensf::os::process_wait
{
    std::expected<int, std::error_code> try_reap(std::int32_t pid) noexcept
    {
        if (pid <= 0) { return std::unexpected(std::make_error_code(std::errc::invalid_argument)); }
        int status{};
        pid_t result;
        do { result = ::waitpid(pid, &status, WNOHANG); } while (result < 0 && errno == EINTR);
        if (result < 0) { return std::unexpected(errno_code()); }
        if (!result) { return std::unexpected(std::make_error_code(std::errc::resource_unavailable_try_again)); }
        return status;
    }

    namespace
    {
        struct observation
        {
            struct cancel
            {
                observation & op;
                void operator()() const noexcept
                {
                    std::lock_guard guard(op.lock);
                    std::error_code ignored;
                    op.descriptor.close(ignored);
                }
            };

            observation(asio::io_context & context, std::stop_token stop, std::stop_token shutdown)
                : descriptor(context), on_stop(stop, cancel{*this}), on_shutdown(shutdown, cancel{*this}) {}

            std::mutex lock;
            asio::posix::stream_descriptor descriptor;
            std::stop_callback<cancel> on_stop;
            std::stop_callback<cancel> on_shutdown;
        };
    }

    struct service::impl
    {
        asio::io_context context;
        asio::signal_set signals{context};
        std::function<void()> children_changed;
        std::mutex signal_lock;
        std::stop_source shutdown;
        std::thread worker;

        explicit impl(std::function<void()> callback) : children_changed(std::move(callback))
        {
            if (!children_changed) { throw std::invalid_argument("Missing child exit callback"); }
            using flags = asio::signal_set::flags;
            signals.add(SIGCHLD, flags::no_child_stop | flags::restart);
            sigset_t mask{};
            ::sigemptyset(&mask);
            ::sigaddset(&mask, SIGCHLD);
            if (int error = ::pthread_sigmask(SIG_UNBLOCK, &mask, nullptr))
                throw std::system_error(native_error_code(error));
            arm();
            worker = std::thread([this] { context.run(); });
        }

        void arm()
        {
            std::lock_guard guard(signal_lock);
            if (shutdown.stop_requested()) { return; }
            signals.async_wait([this](std::error_code error, int) {
                if (error) { return; }
                children_changed();
                arm();
            });
        }

        ~impl()
        {
            shutdown.request_stop();
            {
                std::lock_guard guard(signal_lock);
                std::error_code ignored;
                signals.cancel(ignored);
            }
            worker.join();
        }
    };

    service::service(std::function<void()> children_changed)
        : impl_(std::make_unique<impl>(std::move(children_changed))) {}
    service::~service() = default;

    std::error_code service::async_wait(std::int32_t pid, std::function<void(std::error_code)> done, std::stop_token stop)
    try
    {
        if (pid <= 0 || !done) { return std::make_error_code(std::errc::invalid_argument); }
#ifdef SYS_pidfd_open
        auto op = std::make_shared<observation>(impl_->context, stop, impl_->shutdown.get_token());
        // Serialize setup with cancellation so a stop cannot miss a newly assigned pidfd.
        std::lock_guard guard(op->lock);
        if (stop.stop_requested() || impl_->shutdown.stop_requested())
            return std::make_error_code(std::errc::operation_canceled);
        struct pending_fd
        {
            int value;
            ~pending_fd() { if (value >= 0) { ::close(value); } }
        } fd{static_cast<int>(::syscall(SYS_pidfd_open, pid, 0))};
        if (fd.value < 0) { return errno_code(); }
        std::error_code error;
        op->descriptor.assign(fd.value, error);
        if (error) { return normalize_system_error(error); }
        fd.value = -1;
        op->descriptor.async_wait(asio::posix::stream_descriptor::wait_read,
            [op, done = std::move(done)](std::error_code result) {
                if (result == asio::error::operation_aborted) result = std::make_error_code(std::errc::operation_canceled);
                done(normalize_system_error(result));
            });
        return {};
#else
        return std::make_error_code(std::errc::operation_not_supported);
#endif
    }
    catch (std::bad_alloc const &) { return std::make_error_code(std::errc::not_enough_memory); }
    catch (std::system_error const & error) { return normalize_system_error(error.code()); }
}
