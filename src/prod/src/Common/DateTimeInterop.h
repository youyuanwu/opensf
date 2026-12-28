#pragma once

#include "Common/DateTime.h"
#if defined(OPENSF_IMPORT_FABRIC_TYPES)
import opensf.win32types;
#else
#include <windows.h>
#endif

namespace Common::DateTimeInterop
{
    inline DateTime FromFileTime(FILETIME value)
    {
        auto ticks = (static_cast<uint64>(value.dwHighDateTime) << 32) | value.dwLowDateTime;
        return DateTime(static_cast<int64>(ticks));
    }

    inline FILETIME ToFileTime(DateTime value)
    {
        auto ticks = static_cast<uint64>(value.Ticks);
        return {static_cast<uint32>(ticks), static_cast<uint32>(ticks >> 32)};
    }

    inline DateTime FromLargeInteger(LARGE_INTEGER value)
    {
        return DateTime(value.QuadPart);
    }

    inline LARGE_INTEGER ToLargeInteger(DateTime value)
    {
        LARGE_INTEGER result;
        result.QuadPart = value.Ticks;
        return result;
    }

    inline SYSTEMTIME ToSystemTime(DateTime value)
    {
        std::tm time{};
        if (!value.TryGetCalendarTime(time)) return {};
        SYSTEMTIME result{};
        result.wYear = time.tm_year + 1900;
        result.wMonth = time.tm_mon + 1;
        result.wDayOfWeek = time.tm_wday;
        result.wDay = time.tm_mday;
        result.wHour = time.tm_hour;
        result.wMinute = time.tm_min;
        result.wSecond = time.tm_sec;
        result.wMilliseconds = (value.Ticks / TimeSpan::TicksPerMillisecond) % 1000;
        return result;
    }
}
