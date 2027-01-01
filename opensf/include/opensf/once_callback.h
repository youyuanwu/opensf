#pragma once

#include <atomic>
#include <memory>
#include <utility>

namespace opensf
{
    // Adapt a move-only completion to a copyable SF callback. Only the first
    // invocation owns the captures, even if another copy outlives the call.
    template<class F>
    auto once_callback(F callback)
    {
        struct state
        {
            F work;
            std::atomic_flag claimed{};
        };

        return [shared = std::make_shared<state>(std::move(callback))](auto &&... args)
        {
            if (shared->claimed.test_and_set(std::memory_order_relaxed)) { return; }
            auto work = std::move(shared->work);
            work(std::forward<decltype(args)>(args)...);
        };
    }
}
