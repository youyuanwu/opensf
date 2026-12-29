

/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    kstringview.cpp

    Description:
      Kernel Tempate Library (KTL): KStringView - WCHAR types and Ansi types

      String manipulation & conversion utilities

    History:
      raymcc          27-Feb-2012         Initial version.

--*/

#include "KtlNumber.h"
#include "KtlTime.h"
#include <format>
#include <limits>
#include <opensf/detail/guid_text.h>
#include <ktl.h>
#include <ktrace.h>

namespace
{
    template<class Char>
    size_t format_timestamp(std::span<Char> output, std::int64_t time)
    {
        using namespace std::chrono;
        if (time < 0 || output.size() < KStringView::MaxIso8601DateTime) { return 0; }
        auto utc = ktl::time::epoch + ktl::time::ticks{time};
        auto day = floor<days>(utc);
        year_month_day date{day};
        hh_mm_ss clock{floor<seconds>(utc) - day};
        std::array<char, KStringView::MaxIso8601DateTime> text;
        auto end = std::format_to(text.begin(), "{}-{:02}-{:02}T{:02}:{:02}:{:02}Z",
            int(date.year()), unsigned(date.month()), unsigned(date.day()),
            clock.hours().count(), clock.minutes().count(), clock.seconds().count());
        std::copy(text.begin(), end, output.begin());
        return end - text.begin();
    }

    template<class Char>
    size_t format_duration(std::span<Char> output, std::int64_t time)
    {
        if (time < 0) { return 0; }
        std::chrono::hh_mm_ss clock{ktl::time::ticks{time}};
        std::array<char, KStringView::MaxIso8601Duration> text;
        auto end = std::format_to(text.begin(), "PT");
        if (auto hours = clock.hours().count()) { end = std::format_to(end, "{}H", hours); }
        if (auto minutes = clock.minutes().count()) { end = std::format_to(end, "{}M", minutes); }
        end = std::format_to(end, "{}", clock.seconds().count());
        if (auto fraction = clock.subseconds().count()) { end = std::format_to(end, ".{:07}", fraction); }
        *end++ = 'S';
        auto size = static_cast<size_t>(end - text.begin());
        if (size > output.size()) { return 0; }
        std::copy(text.begin(), end, output.begin());
        return size;
    }

    template<class Char>
    bool parse_duration(std::basic_string_view<Char> text, std::int64_t& result)
    {
        if (text.size() < 4 || text[0] != 'P' || text[1] != 'T') { return false; }
        text.remove_prefix(2);
        std::int64_t total = 0;
        constexpr std::int64_t second = ktl::time::ticks::period::den;
        auto number = [&](std::int64_t scale)
        {
            size_t n = 0;
            while (n < text.size() && text[n] >= '0' && text[n] <= '9') { ++n; }
            std::int64_t value;
            if (!n || !ktl::detail::parse_integer(text.substr(0, n), value) ||
                value > (std::numeric_limits<std::int64_t>::max() - total) / scale) { return false; }
            total += value * scale;
            text.remove_prefix(n);
            return true;
        };
        if (text.contains('H'))
        {
            if (!number(3600 * second) || !text.starts_with('H')) { return false; }
            text.remove_prefix(1);
        }
        if (text.contains('M'))
        {
            if (!number(60 * second) || !text.starts_with('M')) { return false; }
            text.remove_prefix(1);
        }
        if (!number(second)) { return false; }
        if (text.starts_with('.'))
        {
            text.remove_prefix(1);
            if (text.size() < 2) { return false; }
            std::int64_t factor = second / 10;
            while (text.size() > 1)
            {
                auto digit = text.front();
                if (digit < '0' || digit > '9') { return false; }
                auto ticks = (digit - '0') * factor;
                if (ticks > std::numeric_limits<std::int64_t>::max() - total) { return false; }
                total += ticks;
                factor /= 10;
                text.remove_prefix(1);
            }
        }
        if (text.size() != 1 || text.front() != 'S') { return false; }
        result = total;
        return true;
    }
}

// Generate Ansi source
#define K$AnsiStringTarget
#include "./kstringview.proto.cpp"
#undef K$AnsiStringTarget

// Generate WCHAR source
#include "./kstringview.proto.cpp"

