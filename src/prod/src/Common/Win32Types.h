#pragma once

#include <cstdint>
#include <type_traits>

namespace Common
{
    // Preserve type identity as well as width at Win32 and SDK boundaries.
    using Win32Long = std::conditional_t<sizeof(long) == sizeof(std::int32_t), long, std::int32_t>;
    using Win32ULong = std::make_unsigned_t<Win32Long>;

    // SDK longs share the 32-bit wire format, but need not be aliases of int32_t.
    template<class T>
    concept Int32Scalar = std::is_same_v<T, std::int32_t> || std::is_same_v<T, std::uint32_t> ||
        std::is_same_v<T, Win32Long> || std::is_same_v<T, Win32ULong>;

    // Same ABI, different error encodings. Convert through ErrorCode and NtStatusInterop.
    using SfStatus = Win32Long; // NTSTATUS
    using SfResult = Win32Long; // HRESULT
}
