#pragma once

#if defined(PLATFORM_UNIX)
struct _FILETIME;
struct _WIN32_FIND_DATAW;
using FILETIME = _FILETIME;
using WIN32_FIND_DATA = _WIN32_FIND_DATAW;
#else
#include <windows.h>
#endif
