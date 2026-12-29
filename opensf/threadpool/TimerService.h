#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>

namespace opensf::timer_service
{
    using duration = std::chrono::duration<std::int64_t, std::ratio<1, 10000000>>;
    struct timer;

    std::shared_ptr<timer> create();

    // Expiry runs on the service thread. Only dispatch work here.
    void arm(timer &, duration delay, std::function<void()> expiry, duration period = duration::zero());
    // Only one of cancellation and expiry can claim a pending callback.
    bool cancel(timer &);
    bool reset(timer &, duration delay);
    bool pending(timer &);
}
