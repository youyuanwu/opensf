#pragma once

#include <cstdint>
#include <type_traits>

namespace Common
{
    // Preserve type identity as well as width at Win32 and SDK boundaries.
    using Win32Long = std::conditional_t<sizeof(long) == sizeof(std::int32_t), long, std::int32_t>;
    using Win32ULong = std::make_unsigned_t<Win32Long>;

    // Same ABI, different error encodings. Convert through ErrorCode and NtStatusInterop.
    using SfStatus = Win32Long; // NTSTATUS
    using SfResult = Win32Long; // HRESULT
}
