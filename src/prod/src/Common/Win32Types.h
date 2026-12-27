#pragma once

#include <type_traits>
#include "Common/IntegerTypes.h"

namespace Common
{
    // Preserve type identity as well as width for LONG references and NTSTATUS returns.
    using Win32Long = std::conditional_t<sizeof(long) == sizeof(int32), long, int32>;
    using Win32ULong = std::make_unsigned_t<Win32Long>;
    using NtStatus = Win32Long;
}
