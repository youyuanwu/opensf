#pragma once

#include <cstdint>
#include "Common/DateTime.h"
import opensf.win32types;

namespace Common::DateTimeInterop
{
    inline DateTime FromFileTime(FILETIME value)
    {
        auto ticks = (static_cast<std::uint64_t>(value.dwHighDateTime) << 32) | value.dwLowDateTime;
        return DateTime(static_cast<std::int64_t>(ticks));
    }

    inline FILETIME ToFileTime(DateTime value)
    {
        auto ticks = static_cast<std::uint64_t>(value.Ticks);
        return {static_cast<std::uint32_t>(ticks), static_cast<std::uint32_t>(ticks >> 32)};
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
