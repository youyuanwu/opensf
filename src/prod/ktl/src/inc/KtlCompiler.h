#pragma once

// Expand at the call site: an out-of-line helper would record its own caller.
#if defined(_MSC_VER)
#include <intrin.h>
#define KTL_RETURN_ADDRESS() ::_ReturnAddress()
#define KTL_DEBUG_BREAK() ::__debugbreak()
#else
#define KTL_RETURN_ADDRESS() __builtin_return_address(0)
#if defined(__clang__)
#define KTL_DEBUG_BREAK() __builtin_debugtrap()
#else
#include <csignal>
#define KTL_DEBUG_BREAK() std::raise(SIGTRAP)
#endif
#endif

namespace ktl::detail
{
    inline void prefetch_read(void const* address) noexcept
    {
#if defined(__aarch64__)
        __builtin_prefetch(address);
#elif defined(__clang__) || defined(__GNUC__)
        __builtin_prefetch(address, 0, 2);
#elif defined(_M_X64)
        _mm_prefetch(static_cast<char const*>(address), _MM_HINT_T1);
#elif defined(_M_ARM64)
        __prefetch(address);
#else
        (void)address;
#endif
    }
}
