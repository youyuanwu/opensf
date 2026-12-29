#pragma once

#include <cstdint>

namespace ktl
{
    // SF completions preserve the signed 32-bit status, including nonzero success codes.
    using StatusCode = std::int32_t;

    namespace status
    {
        constexpr bool succeeded(StatusCode value) noexcept { return value >= 0; }

        constexpr bool is_error(StatusCode value) noexcept
        {
            return (static_cast<std::uint32_t>(value) >> 30) == 3;
        }

#define KTL_STATUS(name, legacy, bits) inline constexpr StatusCode name = static_cast<StatusCode>(bits);
#include "KtlStatus.def"
#undef KTL_STATUS
    }
}
