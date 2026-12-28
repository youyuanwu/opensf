#pragma once

#include <bit>

namespace opensf::compat
{
    template<class UInt>
    constexpr bool first_set_bit(unsigned & index, UInt mask) noexcept
    {
        if (!mask) return false;
        index = std::countr_zero(mask);
        return true;
    }

    template<class UInt>
    constexpr bool last_set_bit(unsigned & index, UInt mask) noexcept
    {
        if (!mask) return false;
        index = std::bit_width(mask) - 1;
        return true;
    }
}
