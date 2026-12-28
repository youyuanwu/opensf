#pragma once

#include <algorithm>
#include <charconv>
#include <string_view>
#include <type_traits>

namespace ktl::detail
{
    template<class Char, class Integer>
    size_t format_integer(Char* output, size_t capacity, Integer value, int base, bool prefix = false)
    {
        char digits[64];
        auto result = std::to_chars(digits, digits + sizeof(digits), value, base);
        size_t length = result.ptr - digits + (prefix ? 2 : 0);
        if (result.ec != std::errc{} || length > capacity) { return 0; }

        if (prefix)
        {
            *output++ = '0';
            *output++ = 'x';
        }
        std::transform(digits, result.ptr, output, [](char c) -> Char
        {
            return c >= 'a' && c <= 'f' ? c - 'a' + 'A' : c;
        });
        return length;
    }

    template<class Char, class Integer>
    bool parse_integer(std::basic_string_view<Char> text, Integer& value)
    {
        value = 0;
        int base = 10;
        bool negative = false;
        if constexpr (std::is_unsigned_v<Integer>)
        {
            if (text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
            {
                text.remove_prefix(2);
                base = 16;
            }
        }
        else if (!text.empty() && text.front() == '-')
        {
            text.remove_prefix(1);
            negative = true;
        }

        // KTL accepts empty fields as zero and permits arbitrary leading zeroes.
        while (!text.empty() && text.front() == '0') { text.remove_prefix(1); }
        if (text.empty()) { return true; }
        char digits[20];
        if (text.size() + negative > sizeof(digits) || text.front() == '-') { return false; }
        auto end = digits;
        if (negative) { *end++ = '-'; }
        for (auto c : text)
        {
            if (static_cast<unsigned>(c) > 0x7f) { return false; }
            *end++ = static_cast<char>(c);
        }
        Integer parsed;
        auto result = std::from_chars(digits, end, parsed, base);
        if (result.ec != std::errc{} || result.ptr != end) { return false; }
        value = parsed;
        return true;
    }
}
