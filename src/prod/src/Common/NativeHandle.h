#pragma once

#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif

namespace Common
{
#if defined(PLATFORM_UNIX)
    using NativeHandle = void *;
#else
    using NativeHandle = ::HANDLE;
#endif
}
