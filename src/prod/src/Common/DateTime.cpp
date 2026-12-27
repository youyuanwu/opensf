// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTime.h"

#include <time.h>
#include <winbase.h>
#include "Common/AssertWF.h"
#include "Common/IntegerTypes.h"
#include "Common/Parse.h"
#include "Common/Throw.h"
#include "Common/TimeSpan.h"

import std;
import opensf.common.formatting;

namespace Common
{
    DateTime const DateTime::Zero = DateTime(0);
    DateTime const DateTime::MaxValue = DateTime(std::numeric_limits<int64>::max());
#if defined(PLATFORM_UNIX)
    const int64 DateTime::SECS_BETWEEN_1601_AND_1970_EPOCHS = 11644473600LL;
    const __int64 DateTime::SECS_TO_100NS = 10000000;
#endif

    DateTime::DateTime(FILETIME filetime)
    {
        ULARGE_INTEGER ticks;
        ticks.LowPart = filetime.dwLowDateTime;
        ticks.HighPart = filetime.dwHighDateTime;
        ticks_ = ticks.QuadPart;
    }

    DateTime::DateTime(LARGE_INTEGER largeIntTime)
    {
        ticks_ = largeIntTime.QuadPart;
    }

    DateTime DateTime::get_Now()
    {
#if defined(PLATFORM_UNIX)
        using namespace std::chrono;
        // Keep gettimeofday precision and apply the FILETIME epoch offset in seconds.
        auto const unixTime = floor<microseconds>(system_clock::now().time_since_epoch());
        auto const wholeSeconds = floor<seconds>(unixTime);
        return DateTime(UnixTimeToFileTime(wholeSeconds.count(), duration_cast<nanoseconds>(unixTime - wholeSeconds).count()));
#else
        FILETIME filetime;
        ::GetSystemTimeAsFileTime(&filetime);
        return DateTime(filetime);
#endif
    }

    TimeSpan DateTime::operator- (DateTime const& rhs) const
    {
        return TimeSpan(this->ticks_ - rhs.ticks_);
    }

    std::wstring DateTime::ToString(bool utc) const
    {
        std::wstring result;
        if (utc)
        {
            Common::StringWriter(result).Write(*this);
        }
        else
        {
            Common::StringWriter(result).Write("{0:local}", *this);
        }

        return result;
    }

    bool DateTime::TryParse (std::wstring const & str, __out DateTime & result)
    {
        // assumes string in the forms
        // 2005/07/06-12:30:08.869, 2016-04-20T10:30:30.999Z
        // 01234567890123456789012  012345678901234567890123
        // 0         1         2    0         1         2

        //to support docker format 
        //2018-02-23T11:22:12.1630849Z
        if (str.size() >= 24)
        {
            if (str[10] != L'T' || str[str.size() - 1] != L'Z')
            {
                return false;
            }
        }
        else if (str.size() != 23)
        {
            return false;
        }

        SYSTEMTIME st;

        st.wYear    = Int16_Parse(str.substr(0,4));
        st.wMonth   = Int16_Parse(str.substr(5,2));
        st.wDay     = Int16_Parse(str.substr(8,2));
        st.wHour    = Int16_Parse(str.substr(11,2));
        st.wMinute  = Int16_Parse(str.substr(14,2));
        st.wSecond  = Int16_Parse(str.substr(17,2));
        st.wMilliseconds = Int16_Parse(str.substr(20,3));

#if defined(PLATFORM_UNIX)
        using namespace std::chrono;
        year_month_day day{year{st.wYear}, month{st.wMonth}, std::chrono::day{st.wDay}};
        if (st.wYear < 1900 || !day.ok() || st.wHour >= 24 || st.wMinute >= 60 ||
            st.wSecond >= 60 || st.wMilliseconds >= 1000)
        {
            return false;
        }
        auto instant = sys_days(day) + hours(st.wHour) + minutes(st.wMinute) + seconds(st.wSecond);
        result = DateTime(UnixTimeToFileTime(instant.time_since_epoch().count(), st.wMilliseconds * 1000000L));
#else
        FILETIME ft;
        if (!SystemTimeToFileTime(&st, &ft))
        {
            return false;
        }

        result = DateTime(ft);
#endif
        return true;
    }

    DateTime DateTime::Parse (std::wstring const & str)
    {
        DateTime result;

        if (TryParse(str, result))
        {
            return result;
        }

        throw std::invalid_argument("Invalid date time format");
    }

    void DateTime::WriteTo(TextWriter& w, FormatOptions const & fmt) const
    {
        if (ticks_ == 0)
        {
            w.Write("0");
            return;
        }

        if (*this == DateTime::MaxValue)
        {
            w.Write("Infinite");
            return;
        }

        ::SYSTEMTIME st;
#if defined(PLATFORM_UNIX)
        auto ft = AsFileTime;
        if (!FileTimeToSystemTime(&ft, &st, fmt.formatString == "local"))
#else
        ::FILETIME local;
        ::FILETIME localUtc = this->AsFileTime;

        if (fmt.formatString == "local")
        {
            BOOL success = ::FileTimeToLocalFileTime(&localUtc, &local);
            if (!success)
            {
                //
                // This might happned when someone converts a date, which is
                // close Zero time to a local time. Substracting timezone from
                // Zero time produces ironiose result.
                //
                w.Write("00-00-00 00:00:000.000");
                return;
            }
        }
        else
        {
            local = localUtc;
        }

        if (!FileTimeToSystemTime( &local, &st))
#endif
        {
            w.Write("00-00-00 00:00:000.000");
            return;
        }

        w.Write("{0:04d}-{1:02d}-{2:02d} {3:02d}:{4:02d}:{5:02d}.{6:03d}",
            st.wYear,st.wMonth,st.wDay,
            st.wHour,st.wMinute,st.wSecond, st.wMilliseconds);
    }

    std::wstring DateTime::ToIsoString()
    {
        if (ticks_ == 0)
        {
            // DateTime - Min value
            return L"0001-01-01T00:00:00.000Z";
        }

        ::SYSTEMTIME st;
        ::FILETIME ft = this->AsFileTime;
        if (!FileTimeToSystemTime(&ft, &st))
        {
            return L"0001-01-01T00:00:00.000Z";
        }

        return wformatString("{0:04d}-{1:02d}-{2:02d}T{3:02d}:{4:02d}:{5:02d}.{6:03d}Z",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    }

    FILETIME DateTime::get_AsFileTime() const
    {
        ULARGE_INTEGER ticks;
        ticks.QuadPart = ticks_;

        FILETIME filetime;
        filetime.dwLowDateTime = ticks.LowPart;
        filetime.dwHighDateTime = ticks.HighPart;

        return filetime;
    }
    
    SYSTEMTIME DateTime::GetSystemTime() const
    {
        FILETIME fileTime = get_AsFileTime();
        SYSTEMTIME systemTime;
        BOOL result = FileTimeToSystemTime(&fileTime, &systemTime);
        if (!result)
        {
            ASSERT("FileTimeToSystemTime() failed");
        }
        
        return systemTime;
    }

    LARGE_INTEGER DateTime::get_AsLargeInteger() const
    {
        LARGE_INTEGER largeInteger;
        largeInteger.QuadPart = ticks_;

        return largeInteger;
    }


    int64 DateTime::SafeAdd (int64 lhsTicks, int64 rhsTicks) const
    {
        int64 tempTicks = lhsTicks + rhsTicks;
        if (tempTicks < 0) 
        {
            tempTicks = 1; // we don't want to kill cluster service if they adjust machine clock
            // exception will be used only in a debug builds
#ifdef DBG
            FAIL_CODING_ERROR_FMT("Result is negative: {0} {1}", lhsTicks, rhsTicks);
#endif
        }
        return tempTicks;
    }

    TimeSpan DateTime::RemainingDuration () const
    {
        TimeSpan result = *this - Now();
        if (result < TimeSpan::Zero)
        {
            return TimeSpan::Zero;
        }

        return result;
    }

    DateTime DateTime::AddWithMaxValueCheck (TimeSpan rhs) const
    {
        if (*this == DateTime::MaxValue || rhs == TimeSpan::MaxValue)
        {
            return DateTime::MaxValue;
        }

        return DateTime(SafeAdd(this->ticks_, rhs.ticks_));
    }

    DateTime DateTime::SubtractWithMaxValueCheck (TimeSpan rhs) const
    {
        if (*this == DateTime::MaxValue)
        {
            return DateTime::MaxValue;
        }
        else if(rhs == TimeSpan::MaxValue)
        {
            return DateTime::Zero;
        }

        return DateTime(SafeAdd(this->ticks_, -rhs.ticks_));
    }

    TimeSpan DateTime::SubtractWithMaxValueCheck (DateTime const& rhs) const
    {
        if (*this == DateTime::MaxValue)
        {
            return TimeSpan::MaxValue;
        }
        else if(rhs == DateTime::MaxValue)
        {
            return TimeSpan::MinValue;
        }

        //TimeSpan can be negative
        return TimeSpan(this->ticks_ - rhs.ticks_);
    }

#if defined(PLATFORM_UNIX)
    FILETIME DateTime::UnixTimeToFileTime (time_t sec, long nsec)
    {
        int64 result;
        FILETIME fileTime;
        
        result = ((int64)sec + SECS_BETWEEN_1601_AND_1970_EPOCHS) * SECS_TO_100NS + (nsec / 100);
        
        fileTime.dwLowDateTime = (DWORD)result;
        fileTime.dwHighDateTime = (DWORD)(result >> 32);
        
        return fileTime;
    }
    
    BOOL DateTime::FileTimeToSystemTime (CONST FILETIME * lpFileTime, LPSYSTEMTIME lpSystemTime, bool local)
    {
        auto ticks = DateTime(*lpFileTime).Ticks;
        time_t unixFileTime = ticks / SECS_TO_100NS - SECS_BETWEEN_1601_AND_1970_EPOCHS;
        struct tm timeBuf{};
        auto unixSystemTime = local ? localtime_r(&unixFileTime, &timeBuf) : gmtime_r(&unixFileTime, &timeBuf);
        if (!unixSystemTime) return FALSE;
        lpSystemTime->wDay = unixSystemTime->tm_mday;
        lpSystemTime->wMonth = unixSystemTime->tm_mon + 1;
        lpSystemTime->wYear = unixSystemTime->tm_year + 1900;
        lpSystemTime->wSecond = unixSystemTime->tm_sec;
        lpSystemTime->wMinute = unixSystemTime->tm_min;
        lpSystemTime->wHour = unixSystemTime->tm_hour;
        lpSystemTime->wMilliseconds = (ticks / 10000) % 1000;
        
        return TRUE;
    }
#endif
} // end namespace Common
