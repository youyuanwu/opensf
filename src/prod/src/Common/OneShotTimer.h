#pragma once

#include <functional>

namespace Common
{
    class TimeSpan;

    // Dispatch once on the shared worker pool. The timer owns its lifetime.
    void StartOneShotTimer(TimeSpan delay, std::function<void()> const & callback);
}
