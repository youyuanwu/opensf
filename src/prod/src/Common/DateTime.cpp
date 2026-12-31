// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTime.h"

#include "Common/Parse.h"
#include "Common/Throw.h"
#include "Common/TimeSpan.h"

import std;
import opensf.common.formatting;
import opensf.os.system;

namespace Common
{
    DateTime const DateTime::Zero = DateTime(0);
    DateTime const DateTime::MaxValue = DateTime(std::numeric_limits<std::int64_t>::max());
    namespace
    {
        constexpr std::int64_t UnixEpochSeconds = 11644473600LL;
    }

    DateTime DateTime::FromUnixTime(std::int64_t seconds, std::int64_t nanoseconds)
    {
        return DateTime((seconds + UnixEpochSeconds) * TimeSpan::TicksPerSecond + nanoseconds / 100);
    }

    bool DateTime::TryGetCalendarTime(std::tm & result, bool local) const
    {
        return opensf::os::calendar_time(ticks_ / TimeSpan::TicksPerSecond - UnixEpochSeconds, local, result);
    }

    DateTime DateTime::get_Now()
    {
        using namespace std::chrono;
        // Keep gettimeofday precision and apply the FILETIME epoch offset in seconds.
        auto const unixTime = floor<microseconds>(system_clock::now().time_since_epoch());
        auto const wholeSeconds = floor<seconds>(unixTime);
        return FromUnixTime(wholeSeconds.count(), duration_cast<nanoseconds>(unixTime - wholeSeconds).count());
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

    bool DateTime::TryParse (std::wstring const & str, /* [out] */ DateTime & result)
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

        using namespace std::chrono;
        auto part = [&](size_t start, size_t count = 2) { return static_cast<unsigned>(Int16_Parse(str.substr(start, count))); };
        year_month_day date{year{Int16_Parse(str.substr(0, 4))}, month{part(5)}, day{part(8)}};
        auto hour = part(11);
        auto minute = part(14);
        auto second = part(17);
        auto millis = part(20, 3);
        if (date.year() < year{1900} || !date.ok() || hour >= 24 || minute >= 60 ||
            second >= 60 || millis >= 1000)
        {
            return false;
        }
        auto instant = sys_days(date) + hours(hour) + minutes(minute) + seconds(second);
        result = FromUnixTime(instant.time_since_epoch().count(), millis * 1000000LL);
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

        std::tm st{};
        if (!TryGetCalendarTime(st, fmt.formatString == "local"))
        {
            w.Write("00-00-00 00:00:000.000");
            return;
        }

        w.Write("{0:04d}-{1:02d}-{2:02d} {3:02d}:{4:02d}:{5:02d}.{6:03d}",
            st.tm_year + 1900, st.tm_mon + 1, st.tm_mday,
            st.tm_hour, st.tm_min, st.tm_sec, (ticks_ / TimeSpan::TicksPerMillisecond) % 1000);
    }

    std::wstring DateTime::ToIsoString()
    {
        if (ticks_ == 0)
        {
            // DateTime - Min value
            return L"0001-01-01T00:00:00.000Z";
        }

        std::tm st{};
        if (!TryGetCalendarTime(st))
        {
            return L"0001-01-01T00:00:00.000Z";
        }

        return wformatString("{0:04d}-{1:02d}-{2:02d}T{3:02d}:{4:02d}:{5:02d}.{6:03d}Z",
            st.tm_year + 1900, st.tm_mon + 1, st.tm_mday,
            st.tm_hour, st.tm_min, st.tm_sec, (ticks_ / TimeSpan::TicksPerMillisecond) % 1000);
    }


    std::int64_t DateTime::SafeAdd (std::int64_t lhsTicks, std::int64_t rhsTicks) const
    {
        std::int64_t tempTicks = lhsTicks + rhsTicks;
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

} // end namespace Common
