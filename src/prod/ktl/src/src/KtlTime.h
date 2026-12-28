#pragma once

#include <chrono>
#include <cstdint>

namespace ktl::time
{
    using ticks = std::chrono::duration<std::int64_t, std::ratio<1, 10'000'000>>;
    inline constexpr std::chrono::sys_time<ticks> epoch =
        std::chrono::sys_days{std::chrono::year{1601}/1/1};
}
