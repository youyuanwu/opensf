#include "TimerService.h"

import std;
import opensf.asio;

namespace opensf::timer_service
{
    namespace
    {
        using clock = std::chrono::steady_clock;

        struct service
        {
            asio::io_context context;
            decltype(asio::make_work_guard(context)) work = asio::make_work_guard(context);
            std::thread thread{[this] { context.run(); }};
        };

        asio::io_context & context()
        {
            // KTL and Common can both schedule work during process teardown.
            static auto * const instance = new service();
            return instance->context;
        }

        clock::time_point deadline(clock::time_point base, duration delay)
        {
            if (delay <= duration::zero()) { return base; }
            if (delay >= std::chrono::duration_cast<duration>(clock::time_point::max() - base))
            {
                return clock::time_point::max();
            }
            return base + std::chrono::ceil<clock::duration>(delay);
        }
    }

    struct timer : std::enable_shared_from_this<timer>
    {
        asio::steady_timer wait{context()};
        std::mutex lock;
        std::function<void()> expiry;
        clock::time_point due;
        duration period{};
        bool outstanding = false;
        bool changed = false;

        // There is only one Asio operation per timer. Asio releases its storage
        // before invoking the handler, so resets can reuse the same slot.
        alignas(std::max_align_t) std::byte storage[256];
        std::optional<std::pmr::monotonic_buffer_resource> slot;

        auto handler()
        {
            // The Windows STL's release() does not rewind the caller-provided buffer.
            auto & resource = slot.emplace(storage, sizeof(storage), std::pmr::null_memory_resource());
            return asio::bind_allocator(std::pmr::polymorphic_allocator<std::byte>(&resource),
                [self = shared_from_this()](std::error_code error = {}) { self->dispatch(error); });
        }

        void update()
        {
            if (changed) { return; }
            changed = true;
            if (outstanding)
            {
                wait.cancel();
            }
            else
            {
                outstanding = true;
                asio::post(context(), handler());
            }
        }

        void start_wait()
        {
            wait.expires_at(due);
            wait.async_wait(handler());
        }

        void dispatch(std::error_code error)
        {
            std::unique_lock guard(lock);
            // Even a successful wait can be stale if it was ready before cancel().
            if (changed && expiry)
            {
                changed = false;
                start_wait();
                return;
            }
            if (!error && expiry && period > duration::zero())
            {
                // Anchor every tick to the preceding deadline, not to when a
                // worker becomes available. A past deadline completes asynchronously.
                auto fire = expiry;
                due = deadline(due, period);
                start_wait();
                guard.unlock();
                fire();
                return;
            }
            outstanding = changed = false;
            auto fire = std::exchange(expiry, {});
            guard.unlock();
            if (error && fire) { throw std::system_error(error); }
            if (fire) { fire(); }
        }
    };

    std::shared_ptr<timer> create()
    {
        return std::make_shared<timer>();
    }

    void arm(timer & t, duration delay, std::function<void()> expiry, duration period)
    {
        std::lock_guard guard(t.lock);
        t.due = deadline(clock::now(), delay);
        t.period = period;
        t.expiry.swap(expiry);
        t.update();
    }

    bool reset(timer & t, duration delay)
    {
        std::lock_guard guard(t.lock);
        if (!t.expiry) { return false; }
        t.due = deadline(clock::now(), delay);
        t.update();
        return true;
    }

    bool cancel(timer & t)
    {
        std::function<void()> cancelled;
        std::lock_guard guard(t.lock);
        if (!t.expiry) { return false; }
        t.expiry.swap(cancelled);
        t.update();
        return true;
    }

    bool pending(timer & t)
    {
        std::lock_guard guard(t.lock);
        return bool(t.expiry);
    }
}
