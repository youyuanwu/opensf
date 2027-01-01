module;

#include <exception>
#include <asio/thread_pool.hpp>
#include "IpcEventNative.h"

module opensf.os.ipc_event;
import std;
import opensf.os.error;

namespace opensf::os::ipc_event
{
    namespace
    {
        std::error_code event_error(std::error_code error) noexcept
        {
            if (error == asio::error::operation_aborted) return std::make_error_code(std::errc::operation_canceled);
            if (error.category() == asio::system_category()) return native_error_code(error.value());
            return normalize_system_error(error);
        }

        struct operation
        {
            struct cancel
            {
                operation & op;
                void operator()() const noexcept
                {
                    std::lock_guard guard(op.lock);
                    std::error_code ignored;
                    op.event.object.cancel(ignored);
                }
            };

            operation(asio::thread_pool & pool, std::stop_token stop, std::stop_token shutdown)
                : event(pool), on_stop(stop, cancel{*this}), on_shutdown(shutdown, cancel{*this}) {}

            std::mutex lock;
            native::waitable event;
            std::stop_callback<cancel> on_stop;
            std::stop_callback<cancel> on_shutdown;
        };

        struct owned_handle
        {
            handle value;
            ~owned_handle() { if (native::valid(value)) native::close(value); }
        };
    }

    std::expected<handle, std::error_code> create(wchar_t const * name) noexcept
    {
        auto event = native::create(name);
        if (!native::valid(event)) return std::unexpected(native_error_code(last_error()));
        return event;
    }

    std::error_code signal(handle event) noexcept
    {
        if (!native::signal(event)) return native_error_code(last_error());
        return {};
    }

    std::error_code close(handle event) noexcept
    {
        if (!native::close(event)) return native_error_code(last_error());
        return {};
    }

    struct service::impl
    {
        asio::thread_pool pool{1};
        std::stop_source shutdown;

        ~impl()
        {
            shutdown.request_stop();
            pool.join();
        }
    };

    service::service()
    try : impl_(std::make_unique<impl>()) {}
    catch (std::system_error const & error) { throw std::system_error(event_error(error.code())); }
    service::~service() = default;

    std::error_code service::async_wait(handle event, std::function<void(std::error_code)> done, std::stop_token stop)
    try
    {
        if (!native::valid(event)) return std::make_error_code(std::errc::bad_file_descriptor);
        if (!done) return std::make_error_code(std::errc::invalid_argument);
        auto op = std::make_shared<operation>(impl_->pool, stop, impl_->shutdown.get_token());
        // Serialize initiation with cancellation so a stop cannot fall between the check and the read.
        std::lock_guard guard(op->lock);
        if (stop.stop_requested() || impl_->shutdown.stop_requested())
            return std::make_error_code(std::errc::operation_canceled);
        owned_handle copy{native::duplicate(event)};
        if (!native::valid(copy.value)) return native_error_code(last_error());
        std::error_code error;
        op->event.object.assign(copy.value, error);
        if (error) return event_error(error);
        copy.value = invalid_handle;
        op->event.wait([op, done = std::move(done)](std::error_code result) {
            done(event_error(result));
        });
        return {};
    }
    catch (std::bad_alloc const &) { return std::make_error_code(std::errc::not_enough_memory); }
    catch (std::system_error const & error) { return event_error(error.code()); }
}
